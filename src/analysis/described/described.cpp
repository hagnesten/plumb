#include "analysis/described/described.h"
#include "cpus/registry/registry.h"
#include "isa/matcher/matcher.h"
#include "isa/flow/flow.h"

bool analysis::described_machine ( loader::machine arch ) {

	return cpus::described ( arch ) != nullptr;

}

const ::isa::description* analysis::described_cpu ( const database& db ) {

	return db.file ? cpus::described_for ( *db.file ) : nullptr;

}

const ::isa::description* analysis::described_variant ( const database& db, uint8_t state ) {

	const ::isa::description* cpu = described_cpu ( db );

	if ( cpu && cpu->variant ) {

		const ::isa::description* chosen = cpu->variant ( *cpu, state );

		if ( chosen )
			return chosen;

	}

	return cpu;

}

bool analysis::described_read ( const database& db, const uint8_t* bytes, size_t size, uint64_t address, uint8_t state, machine_ins& out ) {

	const ::isa::description* cpu = described_variant ( db, state );
	::isa::instruction& item = out.body.as_table;

	if ( !cpu || !::isa::decode ( *cpu, bytes, size, address, item ) )
		return false;

	out.length = item.length;
	out.control = machine_converted ( item.control );
	out.direct = item.direct;
	out.target = item.direct ? machine_mask ( db, item.target ) : 0;
	out.conditional = item.conditional;
	out.delay = item.delay != 0;
	out.it = cpu->advance ? cpu->advance ( *cpu, item, state ) : 0;

	return out.length != 0;

}

void analysis::described_load ( const machine_regs& regs, ::isa::tracked& state ) {

	state = ::isa::tracked ( );

	for ( int32_t r = 0; r < 32; r++ ) {

		state.value [ r ] = regs.value [ r ];
		state.cell [ r ] = regs.anchor [ r ];

		if ( ( regs.known >> r ) & 1 )
			state.form [ r ] = ::isa::held::KNOWN;
		else if ( regs.form [ r ] == reg_shape::ELEMENT ) {

			state.form [ r ] = ::isa::held::BASED;
			state.where [ r ] = regs.table [ r ];
			state.size [ r ] = static_cast < uint8_t > ( regs.width [ r ] / 8 );

		} else if ( regs.form [ r ] == reg_shape::ENTRY ) {

			state.form [ r ] = ::isa::held::ENTRY;
			state.where [ r ] = regs.table [ r ];
			state.size [ r ] = static_cast < uint8_t > ( regs.width [ r ] / 8 );

		}

	}

	state.cells = regs.holds;
	state.pointer = regs.pointer;

}

void analysis::described_store ( machine_regs& regs, const ::isa::tracked& state ) {

	uint32_t known = 0;

	for ( int32_t r = 0; r < 32; r++ ) {

		regs.value [ r ] = state.value [ r ];
		regs.anchor [ r ] = state.cell [ r ];
		regs.table [ r ] = state.where [ r ];
		regs.width [ r ] = static_cast < uint8_t > ( state.size [ r ] * 8 );
		regs.form [ r ] = reg_shape::NONE;
		regs.limit [ r ] = 0;

		switch ( state.form [ r ] ) {

			case ::isa::held::KNOWN:
				known |= 1u << r;
				break;

			case ::isa::held::BASED:
				regs.form [ r ] = reg_shape::ELEMENT;
				break;

			case ::isa::held::ENTRY:
				regs.form [ r ] = reg_shape::ENTRY;
				break;

			default:
				break;

		}

	}

	regs.known = known;
	regs.exact = known;
	regs.holds = state.cells;
	regs.signs = 0;
	regs.pointer = state.pointer & known;

}

uint32_t analysis::described_count ( const database& db, const jump_table& table, uint64_t jump ) {

	const loader::binary& file = *db.file;
	uint64_t ceiling = ~0ull;
	uint32_t count = 0;

	for ( uint32_t k = 0; k < 256; k++ ) {

		uint64_t place = table.table + static_cast < uint64_t > ( k ) * table.entry_size;
		uint64_t destination = 0;

		if ( place >= ceiling || ( place > jump && place <= jump + 8 && table.table < jump ) )
			break;

		if ( table.type == table_kind::SPLIT && table.index_table > table.table && table.table + k >= table.index_table )
			break;

		if ( !table_entry ( file, table, k, destination ) )
			break;

		destination = machine_mask ( db, destination );

		if ( !machine_code ( db, destination, false ) )
			break;

		if ( table.type == table_kind::STUBS ) {

			machine_ins stub;

			if ( !machine_decode ( db, destination, stub ) || stub.length != table.entry_size || stub.control != x86::flow::JUMP || stub.conditional )
				break;

		} else if ( destination > table.table && destination < ceiling )
			ceiling = destination;

		count++;

	}

	return count;

}

void analysis::described_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	const ::isa::instruction& item = ins.body.as_table;
	const ::isa::description* cpu = item.cpu ? item.cpu : described_cpu ( db );
	uint64_t address = 0;
	uint64_t value = 0;
	::isa::insight seen;

	if ( cpu && cpu->track ) {

		::isa::tracked state;

		described_load ( regs, state );
		cpu->track ( *cpu, item, state, seen );
		described_store ( regs, state );

		if ( seen.load_size && seen.load_reg >= 0 && seen.load_reg < 32 ) {

			uint64_t loaded = 0;

			if ( machine_word ( db, seen.data, seen.load_size, loaded ) ) {

				if ( seen.load_sign && seen.load_size < 8 )
					loaded = static_cast < uint64_t > ( ::isa::sign_extend ( static_cast < int64_t > ( loaded ), seen.load_size * 8 ) );

				machine_set ( regs, static_cast < uint32_t > ( seen.load_reg ), machine_mask ( db, loaded ), true );

				if ( !seen.valued && loaded ) {

					seen.valued = true;
					seen.value = loaded;

				}

			} else
				machine_clear ( regs, static_cast < uint32_t > ( seen.load_reg ) );

		}

	}

	if ( seen.referenced ) {

		out.target = machine_mask ( db, seen.data );
		out.type = seen.writes ? ref::WRITE : ref::READ;
		out.referenced = true;

	} else if ( ::isa::data_reference ( item, address ) ) {

		out.target = machine_mask ( db, address );
		out.type = item.writes ? ref::WRITE : ref::READ;
		out.referenced = true;

	}

	if ( seen.valued ) {

		out.valued = true;
		out.value = machine_mask ( db, seen.value );

	} else if ( ::isa::wide_value ( item, value ) && value ) {

		out.valued = true;
		out.value = machine_mask ( db, value );

	}

	if ( seen.landed ) {

		out.landed = true;
		out.landing = machine_mask ( db, seen.landing );

	}

	if ( seen.tabled && db.file ) {

		jump_table& table = out.table;

		table.table = machine_mask ( db, seen.table );
		table.index_table = machine_mask ( db, seen.second );
		table.entry_size = seen.entry ? seen.entry : 2;
		table.value_bits = static_cast < uint8_t > ( table.entry_size * 8 );
		table.shift = seen.shift;
		table.anchor = seen.anchor;
		table.signed_entries = seen.sign;
		table.big_endian = db.big;
		table.type = seen.shape == ::isa::STUB_TABLE ? table_kind::STUBS : ( seen.shape == ::isa::SPLIT_TABLE ? table_kind::SPLIT : table_kind::SCALED );

		if ( table.type == table_kind::SPLIT )
			table.entry_size = 1;

		uint32_t count = described_count ( db, table, ins.address );

		if ( count ) {

			out.tabled = true;
			out.table_bound = count;

		}

	}

}

analysis::word_kind analysis::described_classify ( const database& db, const uint8_t* bytes, size_t room ) {

	const ::isa::description* cpu = described_cpu ( db );
	::isa::instruction item;

	if ( !cpu || !::isa::decode ( *cpu, bytes, room, 0, item ) || item.length > room )
		return word_kind::OTHER;

	if ( item.delay && ::isa::ends_flow ( item ) && static_cast < size_t > ( item.length ) * 2 == room )
		return word_kind::END_DELAYED;

	return ::isa::ends_flow ( item ) && !item.delay && item.length == room ? word_kind::END : word_kind::OTHER;

}

analysis::word_kind analysis::described_scan ( const database& db, const uint8_t* bytes, size_t room ) {

	const ::isa::description* cpu = described_cpu ( db );
	::isa::instruction item;

	if ( !cpu || !room )
		return word_kind::OTHER;

	size_t unit = cpu->align ? cpu->align : 1;
	bool erased = room >= unit;

	for ( size_t i = 0; i < unit && i < room; i++ )
		erased = erased && bytes [ i ] == 0xFF;

	if ( erased )
		return word_kind::PAD;

	if ( cpu->opens && cpu->opens ( *cpu, bytes, room ) )
		return word_kind::OPEN;

	if ( !::isa::decode ( *cpu, bytes, room, 0, item ) || item.length > room )
		return word_kind::OTHER;

	if ( ::isa::ends_flow ( item ) )
		return item.delay ? word_kind::END_DELAYED : word_kind::END;

	return word_kind::OTHER;

}

uint64_t analysis::described_unit ( const database& db ) {

	const ::isa::description* cpu = described_cpu ( db );

	return cpu && cpu->align ? cpu->align : 1;

}

bool analysis::described_modal ( const database& db ) {

	const ::isa::description* cpu = described_cpu ( db );

	return cpu && cpu->variant && cpu->advance;

}

bool analysis::described_delayed ( const database& db ) {

	const ::isa::description* cpu = described_cpu ( db );

	return cpu && cpu->delayed;

}

uint32_t analysis::described_clobbered ( const database& db ) {

	const ::isa::description* cpu = described_cpu ( db );

	return cpu ? cpu->clobbered : 0;

}

uint8_t analysis::described_mode ( const code_map& map, uint64_t offset ) {

	uint8_t state = 0;

	if ( map.modes [ 0 ] && offset < map.size && bit ( map.modes [ 0 ], offset ) )
		state |= 1;

	if ( map.modes [ 1 ] && offset < map.size && bit ( map.modes [ 1 ], offset ) )
		state |= 2;

	return state;

}

void analysis::described_mark ( code_map& map, uint64_t offset, uint8_t state ) {

	if ( offset >= map.size )
		return;

	if ( map.modes [ 0 ] && ( state & 1 ) )
		atomic_set ( map.modes [ 0 ], offset );

	if ( map.modes [ 1 ] && ( state & 2 ) )
		atomic_set ( map.modes [ 1 ], offset );

}

bool analysis::described_fork ( const machine_ins& ins, uint64_t& to ) {

	if ( ins.cpu != isa::DESCRIBED || !ins.body.as_table.forked )
		return false;

	to = ins.body.as_table.fallback;

	return true;

}

bool analysis::described_message ( const database& db, wchar_t* out, int32_t room ) {

	const ::isa::description* cpu = described_cpu ( db );
	const char* title = cpu && cpu->title ? cpu->title : "this processor";
	const wchar_t* head = L"// The decompiler doesn't handle ";
	const wchar_t* tail = L" yet.";
	int32_t at = 0;

	if ( room <= 0 )
		return false;

	for ( int32_t i = 0; head [ i ] && at < room - 1; i++ )
		out [ at++ ] = head [ i ];

	for ( int32_t i = 0; title [ i ] && at < room - 1; i++ )
		out [ at++ ] = static_cast < wchar_t > ( title [ i ] );

	for ( int32_t i = 0; tail [ i ] && at < room - 1; i++ )
		out [ at++ ] = tail [ i ];

	out [ at ] = 0;

	return cpu != nullptr;

}