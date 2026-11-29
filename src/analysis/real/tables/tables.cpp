#include "analysis/real/tables/tables.h"
#include "analysis/real/walk/walk.h"
#include "x86/registers/registers.h"

bool analysis::real_writes ( const x86::instruction& ins, uint8_t reg ) {

	if ( ins.count && ins.operands [ 0 ].type == x86::kind::REG && ( ins.operands [ 0 ].access & x86::WRITE ) && x86::same_family ( ins.operands [ 0 ].reg, reg ) )
		return true;

	if ( ins.name == x86::mnemonic::xchg && ins.count == 2 && ins.operands [ 1 ].type == x86::kind::REG && x86::same_family ( ins.operands [ 1 ].reg, reg ) )
		return true;

	bool accumulator = x86::same_family ( reg, x86::AX );

	switch ( ins.name ) {

		case x86::mnemonic::cbw:
		case x86::mnemonic::lahf:
		case x86::mnemonic::lodsb:
		case x86::mnemonic::lodsw:
		case x86::mnemonic::xlatb:
		case x86::mnemonic::in:
			return accumulator;

		case x86::mnemonic::cwd:
			return x86::same_family ( reg, x86::DX );

		case x86::mnemonic::mul:
		case x86::mnemonic::div:
		case x86::mnemonic::idiv:
			return accumulator || x86::same_family ( reg, x86::DX );

		case x86::mnemonic::call:
		case x86::mnemonic::callf:
		case x86::mnemonic::int_:
		case x86::mnemonic::popa:
			return true;

		default:
			return false;

	}

}

bool analysis::real_bound ( const x86::instruction* ring, int32_t compare_at, int32_t before, uint64_t taken, uint32_t& bound ) {

	const x86::instruction& compare = ring [ compare_at ];
	uint32_t mask = compare.operands [ 0 ].size == 1 ? 0xFFu : 0xFFFFu;
	uint32_t limit = static_cast < uint32_t > ( compare.operands [ 1 ].value ) & mask;

	for ( int32_t k = compare_at + 1; k < before; k++ ) {

		const x86::instruction& branch = ring [ k ];

		if ( branch.control != x86::flow::BRANCH || branch.condition == 0xFF )
			continue;

		bool on_taken = branch.address == taken;
		uint8_t condition = branch.condition;

		if ( !on_taken && ( condition == 7 || condition == 15 ) ) {

			bound = limit + 1;

			return true;

		}

		if ( !on_taken && ( condition == 3 || condition == 13 ) ) {

			bound = limit;

			return true;

		}

		if ( on_taken && ( condition == 6 || condition == 14 ) ) {

			bound = limit + 1;

			return true;

		}

		if ( on_taken && ( condition == 2 || condition == 12 ) ) {

			bound = limit;

			return true;

		}

		return false;

	}

	return false;

}

void analysis::real_trace_index ( const x86::instruction* ring, int32_t before, uint8_t reg, uint64_t taken, real_index_trace& out ) {

	out = real_index_trace ( );
	out.reg = reg;

	for ( int32_t i = before - 1; i >= 0; i-- ) {

		const x86::instruction& ins = ring [ i ];
		const x86::operand& a = ins.operands [ 0 ];
		const x86::operand& b = ins.operands [ 1 ];

		if ( ins.name == x86::mnemonic::cmp && ins.count == 2 && a.type == x86::kind::REG && b.type == x86::kind::IMM && x86::same_family ( a.reg, out.reg ) ) {

			out.bounded = real_bound ( ring, i, before, taken, out.bound );

			return;

		}

		if ( !real_writes ( ins, out.reg ) )
			continue;

		bool high_only = a.type == x86::kind::REG && a.reg >= x86::AH && a.reg <= x86::BH && !( out.reg >= x86::AH && out.reg <= x86::BH );

		if ( ins.name == x86::mnemonic::shl && ins.count == 2 && a.type == x86::kind::REG && b.type == x86::kind::IMM && !high_only ) {

			out.shift += static_cast < int32_t > ( b.value );

			continue;

		}

		if ( ins.name == x86::mnemonic::add && ins.count == 2 && a.type == x86::kind::REG && b.type == x86::kind::REG && a.reg == b.reg && !high_only ) {

			out.shift++;

			continue;

		}

		if ( high_only && ( ( ( ins.name == x86::mnemonic::xor_ || ins.name == x86::mnemonic::sub ) && b.type == x86::kind::REG && b.reg == a.reg ) || ( ins.name == x86::mnemonic::mov && b.type == x86::kind::IMM && b.value == 0 ) ) )
			continue;

		if ( ins.name == x86::mnemonic::mov && ins.count == 2 && a.type == x86::kind::REG && b.type == x86::kind::REG && !high_only ) {

			out.reg = b.reg;

			continue;

		}

		if ( ins.name == x86::mnemonic::cbw && x86::same_family ( out.reg, x86::AX ) ) {

			out.reg = x86::AL;

			continue;

		}

		if ( ins.name == x86::mnemonic::and_ && ins.count == 2 && a.type == x86::kind::REG && b.type == x86::kind::IMM && !high_only ) {

			out.bound = ( static_cast < uint32_t > ( b.value ) & 0xFFFF ) + 1;
			out.bounded = true;

			return;

		}

		return;

	}

}

uint32_t analysis::real_entries ( uint32_t bound, int32_t shift, uint8_t entry_size ) {

	int32_t scale = entry_size == 4 ? 2 : 1;

	if ( shift >= scale )
		return bound;

	int32_t missing = scale - shift;

	return ( bound + ( 1u << missing ) - 1 ) >> missing;

}

bool analysis::real_table_valid ( const database& db, uint64_t target ) {

	int32_t index = db.map_of ( target );

	return index >= 0 && target - db.maps [ static_cast < size_t > ( index ) ].start < db.maps [ static_cast < size_t > ( index ) ].decodable;

}

bool analysis::real_table ( worker& w, const x86::instruction& jump, const real_regs& regs, uint64_t cs_base ) {

	engine& e = *w.owner;
	const loader::binary& file = *e.file;
	const x86::operand& memory = jump.operands [ 0 ];

	if ( !jump.count || memory.type != x86::kind::MEM || ( jump.prefixes & x86::ADDRSIZE ) )
		return false;

	bool far = jump.name == x86::mnemonic::jmpf || memory.size >= 4;
	uint16_t segment = 0;

	if ( !real_segment_value ( regs, real_segment_of ( jump, memory ), segment ) )
		return false;

	uint32_t constant = static_cast < uint32_t > ( memory.value );
	uint8_t unknown = x86::NONE;
	int32_t missing = 0;
	uint8_t parts [ 2 ] = { memory.base, memory.index };

	for ( uint8_t reg : parts ) {

		if ( reg == x86::NONE )
			continue;

		uint32_t value = 0;

		if ( real_get ( regs, reg, value ) )
			constant += value;
		else {

			unknown = reg;
			missing++;

		}

	}

	if ( missing != 1 )
		return false;

	jump_table table;

	table.jump = jump.address;
	table.table = static_cast < uint64_t > ( segment ) * 16 + ( constant & 0xFFFF );
	table.entry_size = static_cast < uint8_t > ( far ? 4 : 2 );
	table.type = far ? table_kind::SEGMENT_RELATIVE : table_kind::SCALED;
	table.anchor = far ? 0 : cs_base;
	table.value_bits = static_cast < uint8_t > ( far ? 0 : 16 );

	real_index_trace trace;

	real_trace_index ( w.ring, w.ring_count - 1, unknown, w.real_taken, trace );

	uint32_t wanted = trace.bounded ? real_entries ( trace.bound, trace.shift, table.entry_size ) : 256;

	if ( trace.bounded && ( !wanted || wanted > 4096 ) )
		return false;

	uint64_t lowest = ~0ull;
	uint32_t valid = 0;

	for ( uint32_t k = 0; k < wanted; k++ ) {

		uint64_t place = table.table + static_cast < uint64_t > ( k ) * table.entry_size;
		uint64_t target = 0;

		if ( !trace.bounded && place >= lowest )
			break;

		if ( !table_entry ( file, table, k, target ) || !real_table_valid ( *e.db, target ) )
			break;

		if ( target >= table.table && target < place + table.entry_size )
			break;

		if ( !trace.bounded && jump.address >= place && jump.address < place + table.entry_size )
			break;

		lowest = target > table.table && target < lowest ? target : lowest;
		valid++;

	}

	if ( !valid || ( trace.bounded && valid < wanted ) )
		return false;

	table.count = valid;

	for ( uint32_t k = 0; k < table.count; k++ ) {

		uint64_t target = 0;

		table_entry ( file, table, k, target );

		real_regs next = regs;

		if ( far ) {

			uint32_t raw = 0;

			real_read ( file, table.table + static_cast < uint64_t > ( k ) * 4 + 2, 2, raw );
			real_put ( next, x86::CS, true, raw );

		}

		mark_label ( e, target );
		note_ref ( w, target, jump.address, ref::TABLE );
		real_queue ( w, target, next, ~0ull );

	}

	w.found.push ( table );

	return true;

}
