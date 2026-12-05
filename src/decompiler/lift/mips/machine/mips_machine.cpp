#include "decompiler/lift/mips/machine/mips_machine.h"
#include "decompiler/lift/mips/callees/mips_callees.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/lift/syscalls/syscalls.h"
#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "mips/printer/printer.h"
#include "base/strings/strings.h"

bool decompiler::mips_printer_name ( void* context, uint64_t address, wchar_t* out, int32_t room ) {

	return static_cast < namer* > ( context )->name ( address, true, out, room );

}

void decompiler::mips_machine::start_block ( ) {

	reset ( );
	hi = -1;
	lo = -1;
	fp_condition = -1;

}

uint8_t decompiler::mips_machine::width ( ) const {

	return wide ? 8 : 4;

}

int32_t decompiler::mips_machine::gpr ( uint32_t reg ) {

	builder& k = *b;

	if ( !reg || reg >= 32 )
		return k.constant ( 0, width ( ) );

	if ( reg == 28 && pointer )
		return k.make ( op::CONST, width ( ), -1, -1, static_cast < int64_t > ( pointer ), POINTER );

	if ( k.pinned [ reg ] )
		return k.make ( op::CONST, width ( ), -1, -1, static_cast < int64_t > ( k.pinned [ reg ] ), POINTER );

	if ( reg == 29 )
		return k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( delta, unsized_addresses ? 0 : width ( ) ), POINTER );

	if ( reg == 30 && frame )
		return k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( frame_delta, unsized_addresses ? 0 : width ( ) ), POINTER );

	int32_t value = family_value ( static_cast < int32_t > ( reg ) );

	if ( k.exprs [ static_cast < size_t > ( value ) ].size > width ( ) )
		return k.cast ( value, width ( ), 0 );

	return value;

}

void decompiler::mips_machine::set_gpr ( uint32_t reg, int32_t value ) {

	builder& k = *b;

	if ( value < 0 || !reg || reg >= 32 || ( reg == 28 && pointer ) || k.pinned [ reg ] )
		return;

	if ( reg == 29 ) {

		const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

		if ( held.kind == op::ADDRESS && held.a < 0 && held.value >= 0 && k.vars [ static_cast < size_t > ( held.value ) ].kind != var_kind::REGISTER )
			delta = k.vars [ static_cast < size_t > ( held.value ) ].offset;

		return;

	}

	if ( reg == 30 )
		frame = false;

	if ( k.exprs [ static_cast < size_t > ( value ) ].size > width ( ) )
		value = k.cast ( value, width ( ), static_cast < uint8_t > ( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ) );

	regs [ reg ] = value;
	reg_at [ reg ] = now;
	reads [ reg ] = 0;

	if ( k.exprs [ static_cast < size_t > ( value ) ].depth > 12 )
		materialize ( static_cast < int32_t > ( reg ), 0 );

}

int32_t decompiler::mips_machine::fpr ( uint32_t reg, uint8_t size ) {

	builder& k = *b;
	int32_t value = family_value ( static_cast < int32_t > ( 32 + ( reg & 31 ) ) );
	const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

	if ( held.kind == op::CAST && held.bits == ( FLOATING | POINTER ) )
		return value;

	if ( ( held.size != size || !( held.bits & FLOATING ) ) && size )
		return k.make ( op::CAST, size, value, -1, 0, FLOATING );

	return value;

}

void decompiler::mips_machine::set_fpr ( uint32_t reg, int32_t value ) {

	builder& k = *b;

	if ( value < 0 )
		return;

	if ( !( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ) && k.exprs [ static_cast < size_t > ( value ) ].kind != op::CONST )
		k.exprs [ static_cast < size_t > ( value ) ].bits |= FLOATING;

	int32_t slot = static_cast < int32_t > ( 32 + ( reg & 31 ) );

	regs [ slot ] = value;
	reg_at [ slot ] = now;
	reads [ slot ] = 0;

	if ( k.exprs [ static_cast < size_t > ( value ) ].depth > 12 )
		materialize ( slot, 0 );

}

bool decompiler::mips_machine::stack_of ( uint32_t reg, int64_t& offset ) {

	builder& k = *b;

	if ( reg == 29 ) {

		offset = delta;

		return true;

	}

	if ( reg == 30 && frame ) {

		offset = frame_delta;

		return true;

	}

	if ( !reg || reg >= 32 || regs [ reg ] < 0 )
		return false;

	const expr& value = k.exprs [ static_cast < size_t > ( regs [ reg ] ) ];

	if ( value.kind == op::ADDRESS && value.a < 0 && value.value >= 0 && k.vars [ static_cast < size_t > ( value.value ) ].kind != var_kind::REGISTER ) {

		offset = k.vars [ static_cast < size_t > ( value.value ) ].offset;

		return true;

	}

	return false;

}

decompiler::mips_place decompiler::mips_machine::place ( uint32_t base, int64_t displacement ) {

	builder& k = *b;
	mips_place out;
	int64_t offset = 0;
	uint64_t mask = wide ? ~0ull : 0xFFFFFFFFull;

	if ( !base ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( displacement ) & mask;

		return out;

	}

	if ( stack_of ( base, offset ) ) {

		out.stack = true;
		out.slot = offset + displacement;

		return out;

	}

	int32_t value = gpr ( base );
	const expr& known = k.exprs [ static_cast < size_t > ( value ) ];

	if ( known.kind == op::CONST && ( ( known.bits & POINTER ) || ( k.file && k.file->section_at ( static_cast < uint64_t > ( known.value + displacement ) & mask ) >= 0 ) ) ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( known.value + displacement ) & mask;

		return out;

	}

	out.address = displacement ? k.binary ( op::ADD, value, k.constant ( displacement, width ( ) ), width ( ) ) : value;

	return out;

}

int32_t decompiler::mips_machine::place_address ( const mips_place& where ) {

	builder& k = *b;

	if ( where.stack )
		return k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( where.slot, unsized_addresses ? 0 : width ( ) ), POINTER );

	if ( where.absolute )
		return k.make ( op::CONST, width ( ), -1, -1, static_cast < int64_t > ( where.target ), POINTER );

	return where.address;

}

int32_t decompiler::mips_machine::fetch ( const mips_place& where, uint8_t size, uint8_t bits ) {

	builder& k = *b;

	if ( where.stack ) {

		for ( int32_t i = 0; i < k.saved_offsets.count ( ); i++ ) {

			if ( k.saved_offsets [ static_cast < size_t > ( i ) ] == where.slot )
				return k.var_expr ( k.register_var ( k.saved_families [ static_cast < size_t > ( i ) ] ), size );

		}

		for ( int32_t i = 0; i < constant_slots.count ( ); i++ ) {

			if ( constant_slots [ static_cast < size_t > ( i ) ] == where.slot && size == width ( ) )
				return k.make ( op::CONST, size, -1, -1, constant_values [ static_cast < size_t > ( i ) ], POINTER );

		}

		int32_t index = k.stack_var ( where.slot, size );

		if ( k.vars [ static_cast < size_t > ( index ) ].kind == var_kind::PARAMETER )
			k.vars [ static_cast < size_t > ( index ) ].bits |= bits & FLOATING;

		int32_t made = k.var_expr ( index, size );

		if ( ( bits & FLOATING ) && !( k.exprs [ static_cast < size_t > ( made ) ].bits & FLOATING ) )
			made = k.make ( op::CAST, size, made, -1, 0, FLOATING | POINTER );

		return made;

	}

	if ( where.absolute ) {

		int64_t known = 0;
		uint64_t offset = 0;

		if ( !( bits & FLOATING ) && size == width ( ) && k.db->got_high && where.target >= k.db->got_low && where.target < k.db->got_high && k.file->offset_of ( where.target, offset ) && offset + size <= k.file->size ) {

			uint64_t value = 0;

			for ( uint32_t i = 0; i < size; i++ )
				value |= static_cast < uint64_t > ( k.file->data [ offset + i ] ) << ( big ? ( size - 1 - i ) * 8 : i * 8 );

			if ( value >= 0x1000 && k.file->section_at ( value ) >= 0 )
				return k.make ( op::CONST, size, -1, -1, static_cast < int64_t > ( value ), POINTER );

			return k.make ( op::CONST, size, -1, -1, static_cast < int64_t > ( where.target ), POINTER );

		}

		if ( ( bits & FLOATING ) && read_only_value ( where.target, size, known ) )
			return k.make ( op::REAL, size, -1, -1, known, FLOATING );

		if ( !( bits & FLOATING ) && read_only_value ( where.target, size, known ) )
			return k.constant ( known, size );

		if ( bits & FLOATING )
			k.float_globals.push ( where.target );

		return k.make ( op::GLOBAL, size, -1, -1, static_cast < int64_t > ( where.target ), bits & FLOATING );

	}

	note_field ( where.address, size, bits & FLOATING );

	return k.make ( op::LOAD, size, where.address, -1, 0, bits & FLOATING );

}

void decompiler::mips_machine::deposit ( const mips_place& where, uint8_t size, int32_t value, uint64_t at ) {

	builder& k = *b;

	if ( where.absolute )
		flush ( wide_live, 1, static_cast < int64_t > ( where.target ), size );
	else if ( where.stack )
		flush ( wide_live, 2, where.slot, size );
	else
		flush ( wide_live );

	if ( where.stack ) {

		const expr incoming = k.exprs [ static_cast < size_t > ( value ) ];

		if ( incoming.kind == op::VAR ) {

			const variable& origin = k.vars [ static_cast < size_t > ( incoming.value ) ];

			if ( origin.kind == var_kind::REGISTER && origin.family >= 0 && !origin.assigned && k.saved_family ( origin.family ) ) {

				k.saved_offsets.push ( where.slot );
				k.saved_families.push ( origin.family );

				return;

			}

		}

		if ( incoming.kind == op::CONST && ( incoming.bits & POINTER ) && static_cast < uint64_t > ( incoming.value ) == pointer )
			return;

		for ( int32_t i = 0; i < constant_slots.count ( ); i++ ) {

			if ( constant_slots [ static_cast < size_t > ( i ) ] == where.slot ) {

				constant_slots.remove_at ( static_cast < size_t > ( i ) );
				constant_values.remove_at ( static_cast < size_t > ( i ) );

				break;

			}

		}

		if ( incoming.kind == op::CONST && ( incoming.bits & POINTER ) && size == width ( ) && where.slot < 0 ) {

			constant_slots.push ( where.slot );
			constant_values.push ( incoming.value );

			return;

		}

		for ( int32_t i = 0; i < k.saved_offsets.count ( ); i++ ) {

			if ( k.saved_offsets [ static_cast < size_t > ( i ) ] == where.slot ) {

				k.saved_offsets.remove_at ( static_cast < size_t > ( i ) );
				k.saved_families.remove_at ( static_cast < size_t > ( i ) );

				break;

			}

		}

		int32_t index = k.stack_var ( where.slot, size );

		protect ( index, -1, at );

		variable& item = k.vars [ static_cast < size_t > ( index ) ];

		if ( incoming.bits & FLOATING )
			item.bits |= FLOATING;

		emit ( stmt::ASSIGN, k.make ( op::VAR, item.size, -1, -1, index ), value, at );

		return;

	}

	if ( where.absolute ) {

		if ( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING )
			k.float_globals.push ( where.target );

		emit ( stmt::ASSIGN, k.make ( op::GLOBAL, size, -1, -1, static_cast < int64_t > ( where.target ), k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ), value, at );

		return;

	}

	note_field ( where.address, size, k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING );
	emit ( stmt::STORE, k.make ( op::LOAD, size, where.address, -1, 0, k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ), value, at );

}

int32_t decompiler::mips_machine::branch_test ( const mips::instruction& ins ) {

	builder& k = *b;
	mips_fields f = mips_split ( ins );
	int32_t left = gpr ( f.rs );
	int32_t zero = k.constant ( 0, width ( ) );
	uint8_t w = width ( );

	if ( ( f.opcode == 4 || f.opcode == 5 || f.opcode == 20 || f.opcode == 21 ) && !f.rt ) {

		const expr& held = k.exprs [ static_cast < size_t > ( left ) ];

		if ( held.kind == op::CAST && held.a >= 0 ) {

			op inner = k.exprs [ static_cast < size_t > ( held.a ) ].kind;

			if ( inner == op::EQ || inner == op::NE || inner == op::LT || inner == op::LE || inner == op::GT || inner == op::GE )
				return f.opcode == 5 || f.opcode == 21 ? held.a : k.negate ( held.a );

		}

	}

	switch ( f.opcode ) {

		case 4:
		case 20:
			return k.binary ( op::EQ, left, gpr ( f.rt ), w );

		case 5:
		case 21:
			return k.binary ( op::NE, left, gpr ( f.rt ), w );

		case 6:
		case 22:
			return k.binary ( op::LE, left, zero, w, SIGNED );

		case 7:
		case 23:
			return k.binary ( op::GT, left, zero, w, SIGNED );

		case 1:
			return ( f.rt & 1 ) ? k.binary ( op::GE, left, zero, w, SIGNED ) : k.binary ( op::LT, left, zero, w, SIGNED );

		case 17: {

			int32_t condition = fp_condition >= 0 ? fp_condition : k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );

			return ( f.rt & 1 ) ? condition : k.negate ( condition );

		}

		default:
			return k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );

	}

}

void decompiler::mips_machine::forget_calls ( ) {

	uint64_t clobbered = mips_clobbered ( );

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( clobbered & ( 1ull << slot ) )
			regs [ slot ] = -1;

	}

	hi = -1;
	lo = -1;
	fp_condition = -1;

}

int32_t decompiler::mips_machine::call ( const mips::instruction& ins, uint64_t target_address ) {

	builder& k = *b;
	int32_t target = -1;
	uint64_t direct = target_address;
	mips_fields f = mips_split ( ins );

	call_void = false;
	call_float = false;

	if ( !direct && f.opcode == 0 ) {

		target = gpr ( f.rs );

		const expr& held = k.exprs [ static_cast < size_t > ( target ) ];

		if ( held.kind == op::GLOBAL || held.kind == op::CONST ) {

			direct = static_cast < uint64_t > ( held.value ) & ( wide ? ~0ull : 0xFFFFFFFFull );
			target = -1;

		}

	}

	wchar_t name [ 200 ];
	const wchar_t* declared = direct ? k.names->prototype ( direct ) : nullptr;
	int32_t count = -1;

	if ( !declared && direct && k.names->name ( direct, true, name, 200 ) ) {

		declared = api_prototype ( name );
		count = import_arguments ( name );

	}

	c_prototype* shape = nullptr;

	if ( declared ) {

		shape = new c_prototype ( );

		base::writer problem;

		if ( !parse_prototype ( declared, wide, *shape, problem ) ) {

			delete shape;
			shape = nullptr;

		}

	}

	uint8_t result_size = width ( );
	uint8_t result_bits = 0;

	if ( shape ) {

		call_void = shape->result_type.empty && !shape->result_type.pointer;

		if ( shape->result_type.bits & FLOATING )
			call_float = true;
		else if ( !shape->result_type.pointer && !shape->result_type.empty && shape->result_type.size > 0 && shape->result_type.size < result_size ) {

			result_size = shape->result_type.size;
			result_bits = shape->result_type.bits & ( SIGNED | UNSIGNED );

		}

	}

	int32_t made = k.make ( op::CALL, result_size, target, -1, static_cast < int64_t > ( direct ), result_bits );
	int32_t first = k.args.count ( );
	base::list < int32_t > list;
	int32_t integers = -1;
	int32_t limit = wide_abi ? 8 : 4;

	for ( int32_t p = 0; p < limit; p++ ) {

		if ( call_mask & ( 1ull << ( 4 + p ) ) )
			integers = p;

	}

	auto stack_argument = [ & ] ( int32_t position ) {

		mips_place where;

		where.stack = true;
		where.slot = delta + ( wide_abi ? position * 8 : 16 + position * 4 );

		return fetch ( where, width ( ), 0 );

	};

	if ( shape ) {

		int32_t next = 0;
		int32_t stacked = 0;

		for ( int32_t p = 0; p < shape->count; p++ ) {

			bool real = ( shape->params [ p ].bits & FLOATING ) && !shape->params [ p ].pointer;

			if ( real && next < ( wide_abi ? 8 : 2 ) )
				list.push ( fpr ( static_cast < uint32_t > ( 12 + ( wide_abi ? next : next * 2 ) ), shape->params [ p ].size == 4 ? 4 : 8 ) );
			else if ( next < limit )
				list.push ( gpr ( static_cast < uint32_t > ( 4 + next ) ) );
			else
				list.push ( stack_argument ( stacked++ ) );

			next++;

		}

		if ( shape->variadic ) {

			for ( int32_t p = next; p <= integers; p++ )
				list.push ( gpr ( static_cast < uint32_t > ( 4 + p ) ) );

		}

	} else {

		if ( count >= 0 && count <= limit )
			integers = count - 1;

		for ( int32_t p = 0; p <= integers; p++ )
			list.push ( gpr ( static_cast < uint32_t > ( 4 + p ) ) );

	}

	delete shape;

	for ( int32_t value : list )
		k.args.push ( value );

	k.exprs [ static_cast < size_t > ( made ) ].first_arg = first;
	k.exprs [ static_cast < size_t > ( made ) ].arg_count = list.count ( );

	for ( int32_t value : list )
		k.exprs [ static_cast < size_t > ( made ) ].depth = base::max ( k.exprs [ static_cast < size_t > ( made ) ].depth, k.exprs [ static_cast < size_t > ( value ) ].depth + 1 );

	if ( target >= 0 )
		k.exprs [ static_cast < size_t > ( made ) ].depth = base::max ( k.exprs [ static_cast < size_t > ( made ) ].depth, k.exprs [ static_cast < size_t > ( target ) ].depth + 1 );

	return made;

}

void decompiler::mips_machine::finish_call ( const mips::instruction& ins, int32_t made ) {

	builder& k = *b;

	if ( call_void ) {

		emit ( stmt::EXPR, -1, made, ins.address );

		return;

	}

	bool integer = ( wide_live & ( 1ull << 2 ) ) != 0;
	bool real = ( wide_live & ( 1ull << 32 ) ) != 0;

	if ( real && ( call_float || !integer ) ) {

		k.exprs [ static_cast < size_t > ( made ) ].bits |= FLOATING;

		if ( !call_float )
			k.exprs [ static_cast < size_t > ( made ) ].size = 8;

		regs [ 32 ] = made;
		reg_at [ 32 ] = now;
		materialize ( 32, ins.address );

	} else if ( integer ) {

		regs [ 2 ] = made;
		reg_at [ 2 ] = now;
		materialize ( 2, ins.address );

	} else
		emit ( stmt::EXPR, -1, made, ins.address );

}

void decompiler::mips_machine::opaque ( const mips::instruction& ins, uint64_t def ) {

	builder& k = *b;
	wchar_t text [ 200 ];

	flush ( ~0ull );

	for ( int32_t slot = 0; slot < machine_slots; slot++ )
		materialize ( slot, ins.address );

	mips::format_text ( ins, text, 200, k.names ? mips_printer_name : nullptr, k.names );
	k.asm_text.push ( base::text ( text ) );

	int32_t made = emit ( stmt::ASM, k.asm_text.count ( ) - 1, -1, ins.address );

	if ( !def )
		k.statements [ static_cast < size_t > ( made ) ].target = 1;

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( def & ( 1ull << slot ) )
			regs [ slot ] = -1;

	}

}

bool decompiler::mips_machine::special_op ( const mips::instruction& ins ) {

	builder& k = *b;
	mips_fields f = mips_split ( ins );
	uint8_t w = width ( );
	int32_t value = -1;

	auto word = [ & ] ( int32_t v ) {

		return wide ? k.cast ( k.cast ( v, 4, 0 ), 8, SIGNED ) : v;

	};

	auto low = [ & ] ( int32_t v ) {

		return wide ? k.cast ( v, 4, 0 ) : v;

	};

	if ( f.opcode == 28 ) {

		if ( f.funct == 2 ) {

			set_gpr ( f.rd, word ( k.binary ( op::MUL, low ( gpr ( f.rs ) ), low ( gpr ( f.rt ) ), 4 ) ) );

			return true;

		}

		if ( f.funct == 32 || f.funct == 36 ) {

			set_gpr ( f.rd, intrinsic ( I_CLZ, f.funct == 36 ? 8 : 4, gpr ( f.rs ) ) );

			return true;

		}

		return false;

	}

	if ( f.opcode == 31 ) {

		if ( f.funct == 0 ) {

			uint32_t size = f.rd + 1;
			int32_t source = k.binary ( op::SHR, gpr ( f.rs ), k.constant ( f.shamt, w ), w, UNSIGNED );

			value = size < 32 ? k.binary ( op::AND, source, k.constant ( static_cast < int64_t > ( ( 1ull << size ) - 1 ), w ), w ) : source;
			set_gpr ( f.rt, value );

			return true;

		}

		if ( f.funct == 32 && ( f.shamt == 16 || f.shamt == 24 ) ) {

			set_gpr ( f.rd, k.cast ( k.cast ( gpr ( f.rt ), f.shamt == 16 ? 1 : 2, 0 ), w, SIGNED ) );

			return true;

		}

		if ( f.funct == 4 ) {

			uint32_t size = f.rd - f.shamt + 1;
			uint64_t field = ( size >= 32 ? 0xFFFFFFFFull : ( 1ull << size ) - 1 ) << f.shamt;
			int32_t kept = k.binary ( op::AND, gpr ( f.rt ), k.constant ( static_cast < int64_t > ( ~field & 0xFFFFFFFFull ), w ), w );
			int32_t inserted = k.binary ( op::AND, k.binary ( op::SHL, gpr ( f.rs ), k.constant ( f.shamt, w ), w ), k.constant ( static_cast < int64_t > ( field ), w ), w );

			set_gpr ( f.rt, k.binary ( op::OR, kept, inserted, w ) );

			return true;

		}

		return false;

	}

	if ( f.opcode != 0 )
		return false;

	int32_t left = gpr ( f.rs );
	int32_t right = gpr ( f.rt );

	switch ( f.funct ) {

		case 0:
		case 2:
		case 3:

			if ( f.funct == 0 && !f.rd && !f.rt && !f.shamt )
				return true;

			value = word ( k.binary ( f.funct == 0 ? op::SHL : op::SHR, low ( right ), k.constant ( f.shamt, 4 ), 4, f.funct == 3 ? SIGNED : ( f.funct == 2 ? UNSIGNED : 0 ) ) );
			break;

		case 4:
		case 6:
		case 7:
			value = word ( k.binary ( f.funct == 4 ? op::SHL : op::SHR, low ( right ), k.binary ( op::AND, left, k.constant ( 31, w ), w ), 4, f.funct == 7 ? SIGNED : ( f.funct == 6 ? UNSIGNED : 0 ) ) );
			break;

		case 10:
		case 11: {

			int32_t test = k.binary ( f.funct == 10 ? op::EQ : op::NE, right, k.constant ( 0, w ), w );
			int32_t chosen = k.make ( op::TERNARY, w, test, left );

			k.exprs [ static_cast < size_t > ( chosen ) ].c = gpr ( f.rd );
			k.deepen ( chosen );
			value = chosen;

			break;

		}

		case 15:
			return true;

		case 16:
			value = hi >= 0 ? hi : k.make ( op::INTRINSIC, w, -1, -1, I_FLAGS );
			break;

		case 18:
			value = lo >= 0 ? lo : k.make ( op::INTRINSIC, w, -1, -1, I_FLAGS );
			break;

		case 17:
			hi = left;
			return true;

		case 19:
			lo = left;
			return true;

		case 24:
		case 25:
		case 28:
		case 29: {

			bool double_word = f.funct >= 28;
			uint8_t sign = ( f.funct & 1 ) ? UNSIGNED : SIGNED;

			lo = double_word ? k.binary ( op::MUL, left, right, 8 ) : word ( k.binary ( op::MUL, low ( left ), low ( right ), 4 ) );
			hi = intrinsic ( sign == SIGNED ? I_MULH : I_UMULH, double_word ? 8 : 4, double_word ? left : low ( left ), double_word ? right : low ( right ) );

			return true;

		}

		case 26:
		case 27:
		case 30:
		case 31: {

			bool double_word = f.funct >= 30;
			uint8_t sign = ( f.funct & 1 ) ? UNSIGNED : SIGNED;
			uint8_t size = double_word ? 8 : 4;

			lo = k.binary ( op::DIV, double_word ? left : low ( left ), double_word ? right : low ( right ), size, sign );
			hi = k.binary ( op::MOD, double_word ? left : low ( left ), double_word ? right : low ( right ), size, sign );

			if ( !double_word ) {

				lo = word ( lo );
				hi = word ( hi );

			}

			return true;

		}

		case 32:
		case 33:
			value = word ( k.binary ( op::ADD, low ( left ), low ( right ), 4 ) );

			if ( !f.rt )
				value = word ( low ( left ) );

			break;

		case 34:
		case 35:
			value = f.rs ? word ( k.binary ( op::SUB, low ( left ), low ( right ), 4 ) ) : word ( k.make ( op::NEG, 4, low ( right ) ) );
			break;

		case 36:
			value = k.binary ( op::AND, left, right, w );
			break;

		case 37:
			value = !f.rt ? left : ( !f.rs ? right : k.binary ( op::OR, left, right, w ) );
			break;

		case 38:
			value = k.binary ( op::XOR, left, right, w );
			break;

		case 39:
			value = k.make ( op::NOT, w, !f.rt ? left : k.binary ( op::OR, left, right, w ) );
			break;

		case 42:
		case 43:
			value = k.cast ( f.funct == 43 && !f.rs ? k.binary ( op::NE, right, k.constant ( 0, w ), w ) : k.binary ( op::LT, left, right, w, f.funct == 42 ? SIGNED : UNSIGNED ), w, UNSIGNED );
			break;

		case 44:
		case 45:
			value = !f.rt ? left : k.binary ( op::ADD, left, right, 8 );
			break;

		case 46:
		case 47:
			value = k.binary ( op::SUB, left, right, 8 );
			break;

		case 20:
		case 22:
		case 23:
			value = k.binary ( f.funct == 20 ? op::SHL : op::SHR, right, k.binary ( op::AND, left, k.constant ( 63, 8 ), 8 ), 8, f.funct == 23 ? SIGNED : ( f.funct == 22 ? UNSIGNED : 0 ) );
			break;

		case 56:
		case 58:
		case 59:
		case 60:
		case 62:
		case 63: {

			uint32_t amount = f.shamt + ( f.funct >= 60 ? 32 : 0 );
			uint32_t kind = f.funct & 3;

			value = k.binary ( kind == 0 ? op::SHL : op::SHR, right, k.constant ( amount, 8 ), 8, kind == 3 ? SIGNED : ( kind == 2 ? UNSIGNED : 0 ) );

			break;

		}

		default:
			return false;

	}

	if ( value < 0 )
		return false;

	set_gpr ( f.rd, value );

	return true;

}

bool decompiler::mips_machine::immediate_op ( const mips::instruction& ins ) {

	builder& k = *b;
	mips_fields f = mips_split ( ins );
	uint8_t w = width ( );
	int64_t offset = 0;
	int32_t value = -1;

	auto word = [ & ] ( int32_t v ) {

		return wide ? k.cast ( k.cast ( v, 4, 0 ), 8, SIGNED ) : v;

	};

	switch ( f.opcode ) {

		case 8:
		case 9:
		case 24:
		case 25: {

			if ( f.rt == 29 && f.rs == 29 ) {

				delta += f.imm;

				return true;

			}

			if ( f.rt == 30 && f.rs == 29 ) {

				frame = true;
				frame_delta = delta + f.imm;

				return true;

			}

			if ( f.rs && stack_of ( f.rs, offset ) ) {

				set_gpr ( f.rt, k.make ( op::ADDRESS, w, -1, -1, k.stack_var ( offset + f.imm, unsized_addresses ? 0 : w ), POINTER ) );

				return true;

			}

			int32_t source = gpr ( f.rs );

			value = f.imm ? k.binary ( op::ADD, source, k.constant ( f.imm, w ), w ) : source;

			const expr& folded = k.exprs [ static_cast < size_t > ( value ) ];

			if ( folded.kind == op::CONST && k.file && static_cast < uint64_t > ( folded.value ) >= 0x1000 && k.file->section_at ( static_cast < uint64_t > ( folded.value ) & ( wide ? ~0ull : 0xFFFFFFFFull ) ) >= 0 )
				k.exprs [ static_cast < size_t > ( value ) ].bits |= POINTER;

			if ( wide && f.opcode < 24 )
				value = word ( value );

			break;

		}

		case 10:
		case 11:
			value = k.cast ( k.binary ( op::LT, gpr ( f.rs ), k.constant ( f.imm, w ), w, f.opcode == 10 ? SIGNED : UNSIGNED ), w, UNSIGNED );

			if ( f.opcode == 11 && f.imm == 1 )
				value = k.cast ( k.binary ( op::EQ, gpr ( f.rs ), k.constant ( 0, w ), w ), w, UNSIGNED );

			break;

		case 12:

			if ( f.uimm == 0xFF || f.uimm == 0xFFFF )
				value = k.cast ( k.cast ( gpr ( f.rs ), f.uimm == 0xFF ? 1 : 2, 0 ), w, UNSIGNED );
			else
				value = k.binary ( op::AND, gpr ( f.rs ), k.constant ( f.uimm, w ), w );

			break;

		case 13:
			value = f.rs ? k.binary ( op::OR, gpr ( f.rs ), k.constant ( f.uimm, w ), w ) : k.constant ( f.uimm, w );
			break;

		case 14:
			value = k.binary ( op::XOR, gpr ( f.rs ), k.constant ( f.uimm, w ), w );
			break;

		case 15:
			value = k.constant ( wide ? static_cast < int64_t > ( static_cast < int32_t > ( f.uimm << 16 ) ) : static_cast < int64_t > ( f.uimm << 16 ), w );
			break;

		default:
			return false;

	}

	if ( value < 0 )
		return false;

	set_gpr ( f.rt, value );

	return true;

}

bool decompiler::mips_machine::memory_op ( const mips::instruction& ins ) {

	builder& k = *b;
	mips_fields f = mips_split ( ins );
	uint8_t w = width ( );

	switch ( f.opcode ) {

		case 32:
		case 33:
		case 35:
		case 36:
		case 37:
		case 39:
		case 55: {

			uint8_t size = f.opcode == 32 || f.opcode == 36 ? 1 : ( f.opcode == 33 || f.opcode == 37 ? 2 : ( f.opcode == 55 ? 8 : 4 ) );
			bool sign = f.opcode == 32 || f.opcode == 33 || ( f.opcode == 35 && wide );
			int32_t value = fetch ( place ( f.rs, f.imm ), size, 0 );

			if ( size < w )
				value = k.cast ( value, w, sign ? SIGNED : UNSIGNED );

			set_gpr ( f.rt, value );

			return true;

		}

		case 40:
		case 41:
		case 43:
		case 63: {

			uint8_t size = f.opcode == 40 ? 1 : ( f.opcode == 41 ? 2 : ( f.opcode == 63 ? 8 : 4 ) );
			int32_t value = gpr ( f.rt );

			if ( size < w )
				value = k.cast ( value, size, 0 );

			deposit ( place ( f.rs, f.imm ), size, value, ins.address );

			return true;

		}

		case 49:
		case 53:
			set_fpr ( f.rt, fetch ( place ( f.rs, f.imm ), f.opcode == 53 ? 8 : 4, FLOATING ) );
			return true;

		case 57:
		case 61:
			deposit ( place ( f.rs, f.imm ), f.opcode == 61 ? 8 : 4, fpr ( f.rt, f.opcode == 61 ? 8 : 4 ), ins.address );
			return true;

		default:
			return false;

	}

}

bool decompiler::mips_machine::float_op ( const mips::instruction& ins ) {

	builder& k = *b;
	mips_fields f = mips_split ( ins );

	if ( f.opcode != 17 )
		return false;

	uint32_t fs = f.rd;
	uint32_t ft = f.rt;
	uint32_t fd = f.shamt;

	if ( f.rs == 0 || f.rs == 1 ) {

		int32_t value = fpr ( fs, f.rs == 1 ? 8 : 4 );
		const expr& wrapped = k.exprs [ static_cast < size_t > ( value ) ];

		if ( wrapped.kind == op::CAST && wrapped.bits == ( FLOATING | POINTER ) && wrapped.a >= 0 )
			set_gpr ( ft, wrapped.a );
		else
			set_gpr ( ft, k.make ( op::CAST, f.rs == 1 ? 8 : 4, value, -1, 0, POINTER ) );

		return true;

	}

	if ( f.rs == 4 || f.rs == 5 ) {

		int32_t source = gpr ( ft );
		const expr& held = k.exprs [ static_cast < size_t > ( source ) ];
		uint8_t size = f.rs == 5 ? 8 : 4;

		if ( held.kind == op::CONST )
			set_fpr ( fs, k.make ( op::REAL, size, -1, -1, size == 4 ? static_cast < int64_t > ( static_cast < uint32_t > ( held.value ) ) : held.value, FLOATING ) );
		else
			set_fpr ( fs, k.make ( op::CAST, size, size < width ( ) ? k.cast ( source, size, 0 ) : source, -1, 0, FLOATING | POINTER ) );

		return true;

	}

	if ( f.rs != 16 && f.rs != 17 && f.rs != 20 && f.rs != 21 )
		return false;

	uint8_t size = f.rs == 17 || f.rs == 21 ? 8 : 4;
	bool integer_format = f.rs == 20 || f.rs == 21;
	int32_t value = -1;

	switch ( f.funct ) {

		case 0:
		case 1:
		case 2:
		case 3:
			value = k.binary ( f.funct == 0 ? op::ADD : ( f.funct == 1 ? op::SUB : ( f.funct == 2 ? op::MUL : op::DIV ) ), fpr ( fs, size ), fpr ( ft, size ), size, FLOATING );
			break;

		case 4:
			value = intrinsic ( size == 8 ? I_SQRT : I_SQRTF, size, fpr ( fs, size ) );
			k.exprs [ static_cast < size_t > ( value ) ].bits |= FLOATING;
			break;

		case 5:
			value = intrinsic ( size == 8 ? I_FABS : I_FABSF, size, fpr ( fs, size ) );
			k.exprs [ static_cast < size_t > ( value ) ].bits |= FLOATING;
			break;

		case 6:
			value = fpr ( fs, size );
			break;

		case 7:
			value = k.make ( op::NEG, size, fpr ( fs, size ), -1, 0, FLOATING );
			break;

		case 32:
		case 33: {

			uint8_t to = f.funct == 32 ? 4 : 8;
			int32_t source = fpr ( fs, size );

			if ( integer_format ) {

				const expr& wrapped = k.exprs [ static_cast < size_t > ( source ) ];

				source = wrapped.kind == op::CAST && wrapped.bits == ( FLOATING | POINTER ) && wrapped.a >= 0 ? k.cast ( wrapped.a, size, SIGNED ) : k.make ( op::CAST, size, source, -1, 0, SIGNED | POINTER );

			}

			value = k.make ( op::CAST, to, source, -1, 0, FLOATING );

			break;

		}

		case 13:
		case 36:
		case 37:
		case 9: {

			uint8_t to = f.funct == 37 || f.funct == 9 ? 8 : 4;

			value = k.make ( op::CAST, to, k.make ( op::CAST, to, fpr ( fs, size ), -1, 0, SIGNED ), -1, 0, FLOATING | POINTER );

			break;

		}

		default:

			if ( f.funct >= 48 ) {

				uint32_t condition = f.funct & 15;
				int32_t left = fpr ( fs, size );
				int32_t right = fpr ( ft, size );

				switch ( condition & 7 ) {

					case 2:
						fp_condition = k.binary ( op::EQ, left, right, size, FLOATING );
						return true;

					case 4:
						fp_condition = k.binary ( op::LT, left, right, size, FLOATING );
						return true;

					case 6:
						fp_condition = k.binary ( op::LE, left, right, size, FLOATING );
						return true;

					case 1:
						fp_condition = intrinsic ( I_UNORDERED, 1, left, right );
						return true;

					default:
						return false;

				}

			}

			return false;

	}

	if ( value < 0 )
		return false;

	set_fpr ( fd, value );

	return true;

}

void decompiler::mips_machine::system_call ( const mips::instruction& ins, uint64_t live_after, uint64_t def ) {

	builder& k = *b;

	flush ( ~0ull );

	int32_t number = family_value ( 2 );
	const expr& held = k.exprs [ static_cast < size_t > ( number ) ];
	int32_t args = 0;
	int32_t which = wide ? 2 : ( wide_abi ? 3 : 1 );
	int32_t id = held.kind == op::CONST && k.file && ( k.file->type == loader::format::ELF64 || k.file->type == loader::format::ELF32 ) ? table_syscall_id ( which, held.value, args ) : -1;

	if ( id < 0 ) {

		opaque ( ins, def );

		return;

	}

	int32_t made = k.make ( op::INTRINSIC, width ( ), -1, -1, id, 0 );
	int32_t first_arg = k.args.count ( );
	int32_t taken = args < 4 || wide_abi ? ( args < 6 ? args : 6 ) : 4;

	for ( int32_t i = 0; i < taken; i++ )
		k.args.push ( gpr ( static_cast < uint32_t > ( 4 + i ) ) );

	k.exprs [ static_cast < size_t > ( made ) ].first_arg = first_arg;
	k.exprs [ static_cast < size_t > ( made ) ].arg_count = taken;
	k.deepen ( made );

	if ( live_after & ( 1ull << 2 ) ) {

		regs [ 2 ] = made;
		reg_at [ 2 ] = now;
		materialize ( 2, ins.address );

	} else {

		emit ( stmt::EXPR, -1, made, ins.address );
		regs [ 2 ] = -1;

	}

	regs [ 7 ] = -1;

}

void decompiler::mips_machine::step ( const mips::instruction& ins, uint64_t live_after, uint64_t def ) {

	mips_fields f = mips_split ( ins );

	now = ins.address;
	wide_live = live_after;

	if ( mips_is_call ( ins ) ) {

		flush ( ~0ull );

		int32_t made = call ( ins, ins.direct ( ) ? ins.target ( ) : 0 );

		forget_calls ( );
		finish_call ( ins, made );

		return;

	}

	if ( ins.control != mips::flow::NONE )
		return;

	if ( f.opcode == 0 && f.funct == 12 ) {

		system_call ( ins, live_after, def );

		return;

	}

	if ( f.opcode == 0 && f.funct == 13 ) {

		emit ( stmt::EXPR, -1, intrinsic ( I_DEBUGBREAK, 4, -1 ), ins.address );

		return;

	}

	if ( f.opcode == 31 && f.funct == 59 && f.rd == 29 ) {

		set_gpr ( f.rt, intrinsic ( I_THREAD_POINTER, width ( ), -1 ) );

		return;

	}

	if ( special_op ( ins ) || immediate_op ( ins ) || memory_op ( ins ) || float_op ( ins ) )
		return;

	opaque ( ins, def );

}