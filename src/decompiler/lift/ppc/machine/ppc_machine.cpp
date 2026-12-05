#include "decompiler/lift/ppc/machine/ppc_machine.h"
#include "decompiler/lift/ppc/callees/ppc_callees.h"
#include "decompiler/lift/ppc/effects/ppc_effects.h"
#include "decompiler/lift/ppc/vectors/ppc_vectors.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "ppc/printer/printer.h"
#include "base/strings/strings.h"

bool decompiler::ppc_printer_name ( void* context, uint64_t address, wchar_t* out, int32_t room ) {

	return static_cast < namer* > ( context )->name ( address, true, out, room );

}

uint64_t decompiler::ppc_rotate_mask ( uint32_t first, uint32_t last ) {

	uint64_t high = ~0ull >> ( first & 63 );
	uint64_t low = ~0ull << ( 63 - ( last & 63 ) );

	return first <= last ? high & low : high | low;

}

void decompiler::ppc_machine::start_block ( ) {

	reset ( );
	carry = -1;
	link_regs = 0;
	join_var = -1;
	join_bit = 32;

}

int32_t decompiler::ppc_field_writer ( const ppc::instruction& ins, uint32_t field ) {

	uint32_t code = ins.code;
	uint32_t primary = code >> 26;
	uint32_t xo = ( code >> 1 ) & 0x3FF;
	uint32_t target = ( code >> 23 ) & 7;
	bool linked = ( code & 1 ) != 0;

	if ( ins.control == ppc::flow::CALL || ( ( primary == 18 || primary == 16 ) && linked ) || ( primary == 19 && ( xo == 16 || xo == 528 || xo == 560 ) && linked ) )
		return field == 2 || field == 3 || field == 4 ? 0 : 2;

	if ( primary == 10 || primary == 11 )
		return target == field ? 1 : 0;

	if ( primary == 31 && ( xo == 0 || xo == 32 || xo == 192 || xo == 224 || xo == 128 ) )
		return target == field ? 1 : 0;

	if ( primary == 63 && ( xo == 0 || xo == 32 || xo == 64 || xo == 128 || xo == 160 ) )
		return target == field ? 1 : 0;

	if ( primary == 19 && xo != 16 && xo != 528 && xo != 560 && xo != 150 && xo != 18 && xo != 50 && xo != 82 && xo != 274 )
		return ( ( code >> 23 ) & 7 ) == field ? 2 : 0;

	if ( primary == 31 && ( xo == 144 || xo == 512 || xo == 576 ) )
		return 2;

	if ( primary == 4 )
		return field == 6 ? 2 : 0;

	if ( field == 0 && ( primary == 28 || primary == 29 || ( ( primary == 31 || primary == 30 || primary == 21 || primary == 20 || primary == 23 ) && ( code & 1 ) ) ) )
		return 1;

	if ( field == 1 && ( primary == 63 || primary == 59 ) && ( code & 1 ) )
		return 2;

	return 0;

}

uint8_t decompiler::ppc_machine::width ( ) const {

	return wide ? 8 : 4;

}

int32_t decompiler::ppc_machine::gpr ( uint32_t reg, uint8_t size ) {

	builder& k = *b;

	if ( reg == 1 )
		return k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( delta, unsized_addresses ? 0 : width ( ) ), POINTER );

	if ( reg == 31 && frame )
		return k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( frame_delta, unsized_addresses ? 0 : width ( ) ), POINTER );

	if ( reg == 2 && wide && toc )
		return k.make ( op::CONST, 8, -1, -1, static_cast < int64_t > ( toc ), POINTER );

	if ( reg >= 32 )
		return k.constant ( 0, size );

	int32_t value = family_value ( static_cast < int32_t > ( reg ) );

	if ( k.exprs [ static_cast < size_t > ( value ) ].size > size )
		return k.cast ( value, size, 0 );

	return value;

}

int32_t decompiler::ppc_machine::gpr0 ( uint32_t reg, uint8_t size ) {

	return reg ? gpr ( reg, size ) : b->constant ( 0, size );

}

void decompiler::ppc_machine::set_gpr ( uint32_t reg, int32_t value ) {

	builder& k = *b;

	if ( value < 0 || reg >= 32 || reg == 1 || ( reg == 2 && wide ) )
		return;

	link_regs &= ~( 1u << reg );

	if ( reg == 31 )
		frame = false;

	const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

	if ( held.size > width ( ) )
		value = k.cast ( value, width ( ), static_cast < uint8_t > ( held.bits & FLOATING ) );

	regs [ reg ] = value;
	reg_at [ reg ] = now;
	reads [ reg ] = 0;

	if ( k.exprs [ static_cast < size_t > ( value ) ].depth > 12 )
		materialize ( static_cast < int32_t > ( reg ), 0 );

}

int32_t decompiler::ppc_machine::fpr ( uint32_t reg, uint8_t size ) {

	builder& k = *b;
	int32_t value = family_value ( static_cast < int32_t > ( 32 + ( reg & 31 ) ) );
	const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

	if ( held.kind == op::CAST && held.bits == ( FLOATING | POINTER ) )
		return value;

	if ( held.size != size && size )
		return k.make ( op::CAST, size, value, -1, 0, FLOATING );

	return value;

}

void decompiler::ppc_machine::set_fpr ( uint32_t reg, int32_t value ) {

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

int32_t decompiler::ppc_machine::vector_var ( uint32_t reg ) {

	builder& k = *b;

	reg &= 31;

	if ( vector_vars [ reg ] < 0 ) {

		variable& item = k.vars.emplace ( );

		item.kind = var_kind::REGISTER;
		item.family = -1;
		item.size = 16;
		item.bits = FLOATING;
		vector_vars [ reg ] = k.vars.count ( ) - 1;

	}

	return vector_vars [ reg ];

}

int32_t decompiler::ppc_machine::vsr ( uint32_t reg ) {

	if ( reg < 32 )
		return fpr ( reg, 8 );

	return b->var_expr ( vector_var ( reg - 32 ), 16 );

}

void decompiler::ppc_machine::set_vsr ( uint32_t reg, int32_t value, uint64_t at ) {

	if ( value < 0 )
		return;

	if ( reg < 32 ) {

		set_fpr ( reg, value );

		return;

	}

	flush ( ~0ull );
	emit ( stmt::ASSIGN, b->var_expr ( vector_var ( reg - 32 ), 16 ), value, at );

}

bool decompiler::ppc_machine::stack_of ( uint32_t reg, int64_t& offset ) {

	builder& k = *b;

	if ( reg == 1 ) {

		offset = delta;

		return true;

	}

	if ( reg == 31 && frame ) {

		offset = frame_delta;

		return true;

	}

	if ( reg >= 32 || regs [ reg ] < 0 )
		return false;

	const expr& value = k.exprs [ static_cast < size_t > ( regs [ reg ] ) ];

	if ( value.kind == op::ADDRESS && value.a < 0 && value.value >= 0 && k.vars [ static_cast < size_t > ( value.value ) ].kind != var_kind::REGISTER ) {

		offset = k.vars [ static_cast < size_t > ( value.value ) ].offset;

		return true;

	}

	if ( value.kind == op::ADD && value.a >= 0 && value.b >= 0 && k.exprs [ static_cast < size_t > ( value.b ) ].kind == op::CONST ) {

		const expr& inner = k.exprs [ static_cast < size_t > ( value.a ) ];

		if ( inner.kind == op::ADDRESS && inner.a < 0 && inner.value >= 0 && k.vars [ static_cast < size_t > ( inner.value ) ].kind != var_kind::REGISTER ) {

			offset = k.vars [ static_cast < size_t > ( inner.value ) ].offset + k.exprs [ static_cast < size_t > ( value.b ) ].value;

			return true;

		}

	}

	return false;

}

decompiler::ppc_place decompiler::ppc_machine::place ( uint32_t base, int64_t displacement, int32_t index ) {

	builder& k = *b;
	ppc_place out;
	uint8_t w = width ( );
	int64_t offset = 0;

	if ( index >= 0 ) {

		int32_t left = base ? ( stack_of ( base, offset ) ? k.make ( op::ADDRESS, w, -1, -1, k.stack_var ( offset, unsized_addresses ? 0 : w ), POINTER ) : gpr ( base, w ) ) : -1;
		int32_t right = gpr ( static_cast < uint32_t > ( index ), w );
		const expr& rv = k.exprs [ static_cast < size_t > ( right ) ];

		if ( left < 0 && rv.kind == op::CONST ) {

			out.absolute = true;
			out.target = static_cast < uint64_t > ( rv.value );

			return out;

		}

		out.address = left < 0 ? right : k.binary ( op::ADD, left, right, w );

		return out;

	}

	if ( !base ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( displacement ) & ( wide ? ~0ull : 0xFFFFFFFFull );

		return out;

	}

	if ( stack_of ( base, offset ) ) {

		out.stack = true;
		out.slot = offset + displacement;

		return out;

	}

	int32_t value = gpr ( base, w );
	const expr& known = k.exprs [ static_cast < size_t > ( value ) ];

	if ( known.kind == op::CONST && ( ( known.bits & POINTER ) || ( k.file && k.file->section_at ( static_cast < uint64_t > ( known.value + displacement ) ) >= 0 ) ) ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( known.value + displacement ) & ( wide ? ~0ull : 0xFFFFFFFFull );

		return out;

	}

	out.address = displacement ? k.binary ( op::ADD, value, k.constant ( displacement, w ), w ) : value;

	return out;

}

int32_t decompiler::ppc_machine::place_address ( const ppc_place& where ) {

	builder& k = *b;

	if ( where.stack )
		return k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( where.slot, unsized_addresses ? 0 : width ( ) ), POINTER );

	if ( where.absolute )
		return k.make ( op::CONST, width ( ), -1, -1, static_cast < int64_t > ( where.target ), POINTER );

	return where.address;

}

int32_t decompiler::ppc_machine::fetch ( const ppc_place& where, uint8_t size, uint8_t bits ) {

	builder& k = *b;

	if ( where.stack ) {

		for ( int32_t i = 0; i < convert_slots.count ( ); i++ ) {

			int64_t slot = convert_slots [ static_cast < size_t > ( i ) ];

			if ( size == 4 && !( bits & FLOATING ) && where.slot == ( big ? slot + 4 : slot ) )
				return convert_values [ static_cast < size_t > ( i ) ];

		}

		for ( int32_t i = 0; i < k.saved_offsets.count ( ); i++ ) {

			if ( k.saved_offsets [ static_cast < size_t > ( i ) ] == where.slot )
				return k.var_expr ( k.register_var ( k.saved_families [ static_cast < size_t > ( i ) ] ), size );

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
		uint64_t value = 0;
		uint64_t offset = 0;

		if ( !( bits & FLOATING ) && size == width ( ) && k.db->got_high && where.target >= k.db->got_low && where.target < k.db->got_high && k.file->offset_of ( where.target, offset ) && offset + size <= k.file->size ) {

			for ( uint32_t i = 0; i < size; i++ )
				value |= static_cast < uint64_t > ( k.file->data [ offset + i ] ) << ( big ? ( size - 1 - i ) * 8 : i * 8 );

			if ( value && k.file->section_at ( value ) >= 0 )
				return k.make ( op::CONST, size, -1, -1, static_cast < int64_t > ( value ), POINTER );

		}

		if ( !( bits & FLOATING ) && read_only_value ( where.target, size, known ) )
			return k.constant ( known, size );

		if ( bits & FLOATING )
			k.float_globals.push ( where.target );

		return k.make ( op::GLOBAL, size, -1, -1, static_cast < int64_t > ( where.target ), bits & FLOATING );

	}

	note_field ( where.address, size, bits & FLOATING );

	return k.make ( op::LOAD, size, where.address, -1, 0, bits & FLOATING );

}

void decompiler::ppc_machine::deposit ( const ppc_place& where, uint8_t size, int32_t value, uint64_t at ) {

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

void decompiler::ppc_machine::set_field ( uint32_t field, int32_t kind, int32_t a, int32_t c, uint8_t size, uint8_t sign ) {

	field &= 7;
	fields.kind [ field ] = kind;
	fields.a [ field ] = a;
	fields.b [ field ] = c;
	fields.size [ field ] = size;
	fields.sign [ field ] = sign;

}

void decompiler::ppc_machine::record ( int32_t value, uint8_t size ) {

	set_field ( 0, 3, value, -1, size, SIGNED );

}

int32_t decompiler::ppc_machine::field_test ( uint32_t bit, bool sense ) {

	builder& k = *b;
	uint32_t field = ( bit >> 2 ) & 7;
	uint32_t which = bit & 3;
	int32_t kind = fields.kind [ field ];
	int32_t a = fields.a [ field ];
	int32_t c = fields.b [ field ];
	uint8_t size = fields.size [ field ];
	int32_t made = -1;

	if ( ( !kind || a < 0 ) && join_var >= 0 && bit == join_bit ) {

		made = k.var_expr ( join_var, 1 );

		return sense ? made : k.make ( op::LNOT, 1, made, -1 );

	}

	if ( !kind || a < 0 )
		made = k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );
	else if ( kind == 4 ) {

		if ( which == 3 )
			made = intrinsic ( I_UNORDERED, 1, a, c );
		else
			made = k.binary ( which == 0 ? op::LT : ( which == 1 ? op::GT : op::EQ ), a, c, size, FLOATING );

	} else if ( kind == 5 )
		made = which == 2 ? a : k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );
	else if ( which == 3 )
		made = k.make ( op::INTRINSIC, 1, -1, -1, I_OVERFLOW );
	else {

		bool unsigned_compare = fields.sign [ field ] == UNSIGNED;
		int32_t code = which == 2 ? ( sense ? 4 : 5 ) : ( which == 0 ? ( unsigned_compare ? ( sense ? 2 : 3 ) : ( sense ? 12 : 13 ) ) : ( unsigned_compare ? ( sense ? 7 : 6 ) : ( sense ? 15 : 14 ) ) );

		flag_kind = kind;
		flag_a = a;
		flag_b = c;
		flag_size = size;
		flag_c = -1;

		return condition ( code );

	}

	return sense ? made : k.negate ( made );

}

int32_t decompiler::ppc_machine::branch_test ( uint32_t bo, uint32_t bi ) {

	builder& k = *b;
	bool decrement = ( bo & 4 ) == 0;
	bool tested = ( bo & 16 ) == 0;
	int32_t made = -1;

	if ( decrement ) {

		uint8_t w = width ( );
		int32_t counter = family_value ( 1 );

		regs [ 1 ] = k.binary ( op::SUB, counter, k.constant ( 1, w ), w );
		reg_at [ 1 ] = now;
		materialize ( 1, now );

		int32_t current = family_value ( 1 );

		made = k.binary ( ( bo & 2 ) ? op::EQ : op::NE, current, k.constant ( 0, w ), w );

	}

	if ( tested ) {

		int32_t test = field_test ( bi, ( bo & 8 ) != 0 );

		made = made < 0 ? test : k.make ( op::LAND, 1, made, test );

	}

	return made < 0 ? k.constant ( 1, 1 ) : made;

}

void decompiler::ppc_machine::forget_calls ( ) {

	uint64_t clobbered = ppc_clobbered ( );

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( clobbered & ( 1ull << slot ) )
			regs [ slot ] = -1;

	}

	for ( int32_t f = 0; f < 8; f++ ) {

		if ( f < 2 || f > 4 )
			fields.kind [ f ] = 0;

	}

	for ( int32_t i = 0; i < 16; i++ ) {

		stack_args [ i ] = -1;
		stack_stmt [ i ] = -1;

	}

	carry = -1;
	link_regs = 0;

}

int32_t decompiler::ppc_machine::call ( const ppc::instruction& ins, uint64_t target_address ) {

	builder& k = *b;
	int32_t target = -1;
	uint64_t direct = target_address;

	call_void = false;
	call_float = false;

	if ( !direct ) {

		target = family_value ( 1 );

		const expr& held = k.exprs [ static_cast < size_t > ( target ) ];

		if ( held.kind == op::GLOBAL || ( held.kind == op::CONST && ( held.bits & POINTER ) ) ) {

			direct = static_cast < uint64_t > ( held.value );
			target = -1;

		}

	}

	direct = ppc_global_entry ( *k.db, direct );

	if ( direct && k.db->function_starting ( direct ) >= 0 ) {

		uint64_t slot = ppc_stub_slot ( *k.db, direct );

		if ( slot )
			direct = slot;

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

		if ( !parse_prototype ( declared, true, *shape, problem ) ) {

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
	int32_t floats = -1;
	uint32_t limit = wide ? 13 : 8;

	for ( int32_t p = 0; p < 8; p++ ) {

		if ( call_mask & ( 1ull << ( 3 + p ) ) )
			integers = p;

	}

	for ( int32_t p = 0; p < static_cast < int32_t > ( limit ); p++ ) {

		if ( call_mask & ppc_fpr_bit ( static_cast < uint32_t > ( 1 + p ) ) )
			floats = p;

	}

	if ( shape ) {

		int32_t next_integer = 0;
		int32_t next_float = 0;

		for ( int32_t p = 0; p < shape->count; p++ ) {

			bool real = ( shape->params [ p ].bits & FLOATING ) && !shape->params [ p ].pointer;

			if ( real && next_float < static_cast < int32_t > ( limit ) )
				list.push ( fpr ( static_cast < uint32_t > ( 1 + next_float++ ), 8 ) );
			else if ( !real && next_integer < 8 )
				list.push ( gpr ( static_cast < uint32_t > ( 3 + next_integer++ ), width ( ) ) );
			else
				list.push ( k.constant ( 0, width ( ) ) );

		}

		if ( shape->variadic ) {

			for ( int32_t p = next_integer; p <= integers; p++ )
				list.push ( gpr ( static_cast < uint32_t > ( 3 + p ), width ( ) ) );

			for ( int32_t p = next_float; p <= floats; p++ )
				list.push ( fpr ( static_cast < uint32_t > ( 1 + p ), 8 ) );

		}

	} else {

		if ( count >= 0 && count <= 8 )
			integers = count - 1;

		for ( int32_t p = 0; p <= integers; p++ )
			list.push ( gpr ( static_cast < uint32_t > ( 3 + p ), width ( ) ) );

		for ( int32_t p = 0; p <= floats; p++ )
			list.push ( fpr ( static_cast < uint32_t > ( 1 + p ), 8 ) );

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

void decompiler::ppc_machine::finish_call ( const ppc::instruction& ins, int32_t made ) {

	builder& k = *b;

	if ( call_void ) {

		emit ( stmt::EXPR, -1, made, ins.address );

		return;

	}

	bool integer = ( wide_live & ( 1ull << 3 ) ) != 0;
	bool real = ( wide_live & ppc_fpr_bit ( 1 ) ) != 0;

	if ( real && ( call_float || !integer ) ) {

		k.exprs [ static_cast < size_t > ( made ) ].bits |= FLOATING;
		k.exprs [ static_cast < size_t > ( made ) ].size = 8;
		regs [ 33 ] = made;
		reg_at [ 33 ] = now;
		materialize ( 33, ins.address );

	} else if ( integer ) {

		regs [ 3 ] = made;
		reg_at [ 3 ] = now;
		materialize ( 3, ins.address );

	} else
		emit ( stmt::EXPR, -1, made, ins.address );

}

void decompiler::ppc_machine::opaque ( const ppc::instruction& ins, uint64_t def ) {

	builder& k = *b;
	wchar_t text [ 200 ];

	flush ( ~0ull );

	for ( int32_t slot = 0; slot < machine_slots; slot++ )
		materialize ( slot, ins.address );

	ppc::format_text ( ins, text, 200, k.names ? ppc_printer_name : nullptr, k.names );
	k.asm_text.push ( base::text ( text ) );

	int32_t made = emit ( stmt::ASM, k.asm_text.count ( ) - 1, -1, ins.address );

	if ( !def )
		k.statements [ static_cast < size_t > ( made ) ].target = 1;

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( def & ( 1ull << slot ) ) {

			regs [ slot ] = -1;
			k.register_var ( slot );

		}

	}

	for ( int32_t i = 0; i < ins.count; i++ ) {

		if ( ins.operands [ i ].type == ppc::kind::CRF )
			fields.kind [ ins.operands [ i ].reg & 7 ] = 0;

	}

	if ( ins.code & 1 )
		fields.kind [ 0 ] = 0;

}

void decompiler::ppc_machine::vector_op ( const ppc::instruction& ins, uint64_t def ) {

	builder& k = *b;
	base::list < int32_t > list;
	bool defines = ppc_defines_first ( ins );
	int32_t from = defines ? 1 : 0;

	for ( int32_t i = from; i < ins.count; i++ ) {

		const ppc::operand& item = ins.operands [ i ];

		switch ( item.type ) {

			case ppc::kind::REG:
				list.push ( gpr ( item.reg, width ( ) ) );
				break;

			case ppc::kind::RA0:
				list.push ( gpr0 ( item.reg, width ( ) ) );
				break;

			case ppc::kind::FREG:
				list.push ( fpr ( item.reg, 8 ) );
				break;

			case ppc::kind::VREG:
				list.push ( vsr ( 32u + item.reg ) );
				break;

			case ppc::kind::VSREG:
				list.push ( vsr ( item.reg ) );
				break;

			case ppc::kind::MEM:
				list.push ( place_address ( place ( item.reg, item.value, -1 ) ) );
				break;

			case ppc::kind::IMM:
				list.push ( k.constant ( item.value, 4 ) );
				break;

			case ppc::kind::ACC:
			case ppc::kind::VSPAIR:
				list.push ( k.constant ( item.reg, 4 ) );
				break;

			default:
				break;

		}

	}

	const ppc::operand& first = ins.operands [ 0 ];
	uint8_t size = 16;

	if ( defines && first.type == ppc::kind::REG )
		size = width ( );

	int32_t made = k.make ( op::INTRINSIC, size, -1, -1, ppc_intrinsic ( ins.name ), size == 16 ? FLOATING : 0 );

	k.exprs [ static_cast < size_t > ( made ) ].first_arg = k.args.count ( );

	for ( int32_t value : list )
		k.args.push ( value );

	k.exprs [ static_cast < size_t > ( made ) ].arg_count = list.count ( );
	k.deepen ( made );

	if ( defines && first.type == ppc::kind::REG ) {

		set_gpr ( first.reg, made );
		materialize ( static_cast < int32_t > ( first.reg ), ins.address );

	} else if ( defines && first.type == ppc::kind::VREG )
		set_vsr ( 32u + first.reg, made, ins.address );
	else if ( defines && first.type == ppc::kind::VSREG && first.reg >= 32 )
		set_vsr ( first.reg, made, ins.address );
	else if ( defines && ( first.type == ppc::kind::VSREG || first.type == ppc::kind::FREG ) ) {

		set_fpr ( first.reg, made );
		materialize ( static_cast < int32_t > ( 32 + first.reg ), ins.address );

	} else {

		k.exprs [ static_cast < size_t > ( made ) ].size = 4;
		k.exprs [ static_cast < size_t > ( made ) ].bits = 0;
		flush ( ~0ull );

		for ( int32_t slot = 0; slot < machine_slots; slot++ )
			materialize ( slot, ins.address );

		emit ( stmt::EXPR, -1, made, ins.address );

		for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

			if ( def & ( 1ull << slot ) ) {

				regs [ slot ] = -1;
				k.register_var ( slot );

			}

		}

	}

	if ( ins.code & 1 )
		fields.kind [ 6 ] = 0;

}

bool decompiler::ppc_machine::memory_op ( const ppc::instruction& ins ) {

	builder& k = *b;
	char base_name [ 16 ];
	int32_t length = 0;
	const char* source = ins.name;

	if ( ins.length == 8 && source [ 0 ] == 'p' )
		source++;

	while ( source [ length ] && length < 15 ) {

		base_name [ length ] = source [ length ];
		length++;

	}

	base_name [ length ] = 0;

	bool indexed = false;
	bool update = false;

	if ( length > 2 && base_name [ length - 1 ] == 'x' && ins.count == 3 && ins.operands [ 2 ].type == ppc::kind::REG ) {

		indexed = true;
		base_name [ --length ] = 0;

		if ( length > 2 && base_name [ length - 1 ] == 'u' ) {

			update = true;
			base_name [ --length ] = 0;

		}

	} else if ( length > 2 && base_name [ length - 1 ] == 'u' && ins.count >= 2 && ins.operands [ 1 ].type == ppc::kind::MEM ) {

		update = true;
		base_name [ --length ] = 0;

	}

	uint8_t size = 0;
	uint8_t bits = 0;
	bool store = false;
	bool real = false;
	bool reversed = false;

	if ( ppc_same ( base_name, "lbz" ) ) size = 1;
	else if ( ppc_same ( base_name, "lhz" ) ) size = 2;
	else if ( ppc_same ( base_name, "lha" ) ) { size = 2; bits = SIGNED; }
	else if ( ppc_same ( base_name, "lwz" ) ) size = 4;
	else if ( ppc_same ( base_name, "lwa" ) ) { size = 4; bits = SIGNED; }
	else if ( ppc_same ( base_name, "ld" ) ) size = 8;
	else if ( ppc_same ( base_name, "lfs" ) ) { size = 4; real = true; }
	else if ( ppc_same ( base_name, "lfd" ) ) { size = 8; real = true; }
	else if ( ppc_same ( base_name, "lxsd" ) || ppc_same ( base_name, "lxsdx" ) ) { size = 8; real = true; }
	else if ( ppc_same ( base_name, "lxssp" ) || ppc_same ( base_name, "lxsspx" ) ) { size = 4; real = true; }
	else if ( ppc_same ( base_name, "stb" ) ) { size = 1; store = true; }
	else if ( ppc_same ( base_name, "sth" ) ) { size = 2; store = true; }
	else if ( ppc_same ( base_name, "stw" ) ) { size = 4; store = true; }
	else if ( ppc_same ( base_name, "std" ) ) { size = 8; store = true; }
	else if ( ppc_same ( base_name, "stfs" ) ) { size = 4; store = true; real = true; }
	else if ( ppc_same ( base_name, "stfd" ) ) { size = 8; store = true; real = true; }
	else if ( ppc_same ( base_name, "stxsd" ) || ppc_same ( base_name, "stxsdx" ) ) { size = 8; store = true; real = true; }
	else if ( ppc_same ( base_name, "stxssp" ) || ppc_same ( base_name, "stxsspx" ) ) { size = 4; store = true; real = true; }
	else if ( ppc_same ( base_name, "lhbr" ) ) { size = 2; reversed = true; }
	else if ( ppc_same ( base_name, "lwbr" ) ) { size = 4; reversed = true; }
	else if ( ppc_same ( base_name, "ldbr" ) ) { size = 8; reversed = true; }
	else if ( ppc_same ( base_name, "sthbr" ) ) { size = 2; store = true; reversed = true; }
	else if ( ppc_same ( base_name, "stwbr" ) ) { size = 4; store = true; reversed = true; }
	else if ( ppc_same ( base_name, "stdbr" ) ) { size = 8; store = true; reversed = true; }
	else
		return false;

	if ( ins.count < 2 )
		return false;

	uint32_t rt = ins.operands [ 0 ].reg;
	uint32_t ra = 0;
	int64_t displacement = 0;
	int32_t index = -1;
	uint32_t lane = ins.operands [ 0 ].type == ppc::kind::VREG ? 32u + rt : ( ins.operands [ 0 ].type == ppc::kind::VSREG ? rt : 0u );

	if ( real && lane >= 32 ) {

		ppc_place spot;

		if ( ins.operands [ 1 ].type == ppc::kind::MEM )
			spot = ins.relative ? place ( 0, static_cast < int64_t > ( ins.address ) + ins.operands [ 1 ].value, -1 ) : place ( ins.operands [ 1 ].reg, ins.operands [ 1 ].value, -1 );
		else if ( ins.count == 3 )
			spot = place ( ins.operands [ 1 ].reg, 0, ins.operands [ 2 ].reg );
		else
			return false;

		if ( store )
			deposit ( spot, size, k.make ( op::CAST, size, vsr ( lane ), -1, 0, FLOATING ), ins.address );
		else
			set_vsr ( lane, fetch ( spot, size, FLOATING ), ins.address );

		return true;

	}

	if ( real && ins.operands [ 0 ].type == ppc::kind::VSREG )
		rt &= 31;

	if ( indexed ) {

		ra = ins.operands [ 1 ].reg;
		index = ins.operands [ 2 ].reg;

	} else if ( ins.operands [ 1 ].type == ppc::kind::MEM ) {

		ra = ins.operands [ 1 ].reg;
		displacement = ins.operands [ 1 ].value;

	} else
		return false;

	uint64_t at = ins.address;
	ppc_place where;

	if ( ins.relative ) {

		where.absolute = true;
		where.target = ( ins.address + static_cast < uint64_t > ( displacement ) ) & ( wide ? ~0ull : 0xFFFFFFFFull );

	} else if ( ra == 1 && update && store && !indexed ) {

		delta += displacement;

		return true;

	} else
		where = place ( ra, displacement, index );

	if ( !store && !real && rt == 1 ) {

		delta = 0;

		return true;

	}

	if ( wide && rt == 2 && where.stack )
		return true;

	if ( store ) {

		if ( !real && ( link_regs >> rt ) & 1 ) {

			if ( where.stack )
				link_slots.push ( where.slot );

			return true;

		}

		int32_t value = -1;

		if ( real ) {

			value = fpr ( rt, size );

			const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

			if ( where.stack && held.kind == op::CAST && held.bits == ( FLOATING | POINTER ) && held.a >= 0 && !( k.exprs [ static_cast < size_t > ( held.a ) ].bits & FLOATING ) ) {

				convert_slots.push ( where.slot );
				convert_values.push ( held.a );

				return true;

			}

		} else
			value = gpr ( rt, size );

		if ( reversed )
			value = intrinsic ( size == 2 ? I_REV16 : ( size == 4 ? I_BSWAP32 : I_BSWAP64 ), size, value );

		deposit ( where, size, value, at );

		if ( update && ra )
			set_gpr ( ra, place_address ( where ) );

		return true;

	}

	if ( where.stack ) {

		for ( int64_t slot : link_slots ) {

			if ( slot == where.slot ) {

				link_regs |= 1u << rt;
				regs [ rt ] = -1;

				return true;

			}

		}

	}

	int32_t value = fetch ( where, size, real ? FLOATING : 0 );

	if ( reversed )
		value = intrinsic ( size == 2 ? I_REV16 : ( size == 4 ? I_BSWAP32 : I_BSWAP64 ), size, value );

	if ( real )
		set_fpr ( rt, value );
	else {

		if ( size < width ( ) )
			value = k.cast ( value, width ( ), bits ? SIGNED : UNSIGNED );

		set_gpr ( rt, value );

	}

	if ( update && ra && ra != rt )
		set_gpr ( ra, place_address ( where ) );

	return true;

}

bool decompiler::ppc_machine::rotate_op ( const ppc::instruction& ins ) {

	builder& k = *b;
	uint32_t code = ins.code;
	uint32_t opcode = code >> 26;
	uint32_t rs = ( code >> 21 ) & 31;
	uint32_t ra = ( code >> 16 ) & 31;
	bool dot = ( code & 1 ) != 0;
	int32_t value = -1;
	uint8_t w = width ( );

	if ( ins.length != 4 )
		return false;

	if ( opcode == 20 || opcode == 21 || opcode == 23 ) {

		uint32_t sh = ( code >> 11 ) & 31;
		uint32_t mb = ( code >> 6 ) & 31;
		uint32_t me = ( code >> 1 ) & 31;
		uint64_t mask = ppc_rotate_mask ( mb + 32, me + 32 ) & 0xFFFFFFFFull;
		int32_t source = gpr ( rs, 4 );
		int32_t rotated = -1;

		if ( opcode == 23 )
			rotated = intrinsic ( I_ROTL, 4, source, gpr ( ( code >> 11 ) & 31, 4 ) );
		else if ( !sh )
			rotated = source;
		else if ( mb <= me && me == 31 - sh && mb == 0 )
			rotated = k.binary ( op::SHL, source, k.constant ( sh, 1 ), 4 );
		else if ( mb <= me && me == 31 && mb >= 32 - sh )
			rotated = k.binary ( op::SHR, source, k.constant ( 32 - sh, 1 ), 4, UNSIGNED );
		else if ( mb <= me && me <= 31 - sh )
			rotated = k.binary ( op::SHL, source, k.constant ( sh, 1 ), 4 );
		else if ( mb <= me && mb >= 32 - sh )
			rotated = k.binary ( op::SHR, source, k.constant ( 32 - sh, 1 ), 4, UNSIGNED );
		else
			rotated = intrinsic ( I_ROTL, 4, source, k.constant ( sh, 1 ) );

		bool full = mask == 0xFFFFFFFFull;
		bool shifted_left = sh && mb == 0 && me == 31 - sh && opcode != 23;
		bool shifted_right = sh && me == 31 && mb == 32 - sh && opcode != 23;

		if ( opcode == 20 ) {

			int32_t old = gpr ( ra, 4 );

			value = k.binary ( op::OR, k.binary ( op::AND, rotated, k.constant ( static_cast < int64_t > ( mask ), 4 ), 4 ), k.binary ( op::AND, old, k.constant ( static_cast < int64_t > ( ~mask & 0xFFFFFFFFull ), 4 ), 4 ), 4 );

		} else if ( full || shifted_left || shifted_right )
			value = rotated;
		else if ( !sh && mb == 24 && me == 31 )
			value = k.cast ( k.cast ( source, 1, 0 ), 4, UNSIGNED );
		else if ( !sh && mb == 16 && me == 31 )
			value = k.cast ( k.cast ( source, 2, 0 ), 4, UNSIGNED );
		else
			value = k.binary ( op::AND, rotated, k.constant ( static_cast < int64_t > ( mask ), 4 ), 4 );

		if ( w == 8 )
			value = k.cast ( value, 8, UNSIGNED );

		set_gpr ( ra, value );

		if ( dot )
			record ( value, w );

		return true;

	}

	if ( opcode != 30 || !wide )
		return false;

	uint32_t form = ( code >> 2 ) & 7;
	uint32_t sh = ( ( code >> 11 ) & 31 ) | ( ( ( code >> 1 ) & 1 ) << 5 );
	uint32_t raw = ( code >> 5 ) & 63;
	uint32_t edge = ( ( raw & 1 ) << 5 ) | ( raw >> 1 );
	int32_t source = gpr ( rs, 8 );

	switch ( form ) {

		case 0:

			if ( !sh && edge == 32 )
				value = k.cast ( k.cast ( source, 4, 0 ), 8, UNSIGNED );
			else if ( !sh && edge == 48 )
				value = k.cast ( k.cast ( source, 2, 0 ), 8, UNSIGNED );
			else if ( !sh && edge == 56 )
				value = k.cast ( k.cast ( source, 1, 0 ), 8, UNSIGNED );
			else if ( !sh )
				value = k.binary ( op::AND, source, k.constant ( static_cast < int64_t > ( ~0ull >> edge ), 8 ), 8 );
			else if ( sh + edge == 64 )
				value = k.binary ( op::SHR, source, k.constant ( edge, 1 ), 8, UNSIGNED );
			else {

				int32_t rotated = intrinsic ( I_ROTL, 8, source, k.constant ( sh, 1 ) );

				value = edge ? k.binary ( op::AND, rotated, k.constant ( static_cast < int64_t > ( ~0ull >> edge ), 8 ), 8 ) : rotated;

			}

			break;

		case 1:

			if ( sh && edge == 63 - sh )
				value = k.binary ( op::SHL, source, k.constant ( sh, 1 ), 8 );
			else if ( !sh )
				value = k.binary ( op::AND, source, k.constant ( static_cast < int64_t > ( ~0ull << ( 63 - edge ) ), 8 ), 8 );
			else
				value = k.binary ( op::AND, intrinsic ( I_ROTL, 8, source, k.constant ( sh, 1 ) ), k.constant ( static_cast < int64_t > ( ~0ull << ( 63 - edge ) ), 8 ), 8 );

			break;

		case 2: {

			int32_t shifted = sh ? k.binary ( op::SHL, source, k.constant ( sh, 1 ), 8 ) : source;

			if ( edge == 32 - sh && sh < 32 && sh )
				value = k.binary ( op::SHL, k.cast ( k.cast ( source, 4, 0 ), 8, UNSIGNED ), k.constant ( sh, 1 ), 8 );
			else
				value = edge ? k.binary ( op::AND, shifted, k.constant ( static_cast < int64_t > ( ppc_rotate_mask ( edge, 63 - sh ) ), 8 ), 8 ) : shifted;

			break;

		}

		case 3: {

			uint64_t mask = ppc_rotate_mask ( edge, 63 - sh );
			int32_t rotated = sh ? intrinsic ( I_ROTL, 8, source, k.constant ( sh, 1 ) ) : source;
			int32_t old = gpr ( ra, 8 );

			value = k.binary ( op::OR, k.binary ( op::AND, rotated, k.constant ( static_cast < int64_t > ( mask ), 8 ), 8 ), k.binary ( op::AND, old, k.constant ( static_cast < int64_t > ( ~mask ), 8 ), 8 ), 8 );

			break;

		}

		case 4: {

			uint32_t which = ( code >> 1 ) & 15;

			if ( which != 8 && which != 9 )
				return false;

			int32_t rotated = intrinsic ( I_ROTL, 8, source, gpr ( ( code >> 11 ) & 31, 8 ) );
			uint64_t mask = which == 8 ? ~0ull >> edge : ~0ull << ( 63 - edge );

			value = mask == ~0ull ? rotated : k.binary ( op::AND, rotated, k.constant ( static_cast < int64_t > ( mask ), 8 ), 8 );

			break;

		}

		default:
			return false;

	}

	set_gpr ( ra, value );

	if ( dot )
		record ( value, 8 );

	return true;

}

bool decompiler::ppc_machine::float_op ( const ppc::instruction& ins ) {

	builder& k = *b;
	const char* n = ins.name;
	uint32_t code = ins.code;
	uint32_t opcode = code >> 26;

	for ( int32_t i = 0; i < ins.count; i++ ) {

		if ( ins.operands [ i ].type == ppc::kind::VREG || ins.operands [ i ].type == ppc::kind::ACC || ins.operands [ i ].type == ppc::kind::VSPAIR || ( ins.operands [ i ].type == ppc::kind::VSREG && ins.operands [ i ].reg >= 32 ) )
			return false;

	}

	if ( ins.length != 4 || !ins.count )
		return false;

	auto reg = [ & ] ( int32_t i ) {

		return static_cast < uint32_t > ( ins.operands [ i < ins.count ? i : 0 ].reg );

	};

	uint8_t size = 8;
	int32_t length = 0;

	while ( n [ length ] )
		length++;

	char plain [ 16 ];
	int32_t used = 0;

	for ( int32_t i = 0; i < length && used < 15; i++ ) {

		if ( n [ i ] != '.' )
			plain [ used++ ] = n [ i ];

	}

	plain [ used ] = 0;

	if ( opcode == 59 || opcode == 63 ) {

		if ( plain [ 0 ] != 'f' && plain [ 0 ] != 'm' )
			return false;

		if ( opcode == 59 )
			size = 4;

	} else if ( opcode == 60 && plain [ 0 ] == 'x' && ( plain [ 1 ] == 's' || plain [ 1 ] == 'x' ) ) {

		size = used > 2 && plain [ used - 2 ] == 's' && plain [ used - 1 ] == 'p' ? 4 : 8;

	} else if ( opcode == 31 && ( ppc_starts ( plain, "mtvsr" ) || ppc_starts ( plain, "mfvsr" ) || ppc_starts ( plain, "mtfpr" ) || ppc_starts ( plain, "mffpr" ) ) ) {

		if ( plain [ 1 ] == 't' ) {

			int32_t value = gpr ( reg ( 1 ), width ( ) );

			if ( ppc_same ( plain, "mtvsrwa" ) || ppc_same ( plain, "mtfprwa" ) )
				value = k.cast ( k.cast ( value, 4, 0 ), 8, SIGNED );
			else if ( ppc_same ( plain, "mtvsrwz" ) || ppc_same ( plain, "mtfprwz" ) )
				value = k.cast ( k.cast ( value, 4, 0 ), 8, UNSIGNED );

			set_fpr ( reg ( 0 ), k.make ( op::CAST, 8, value, -1, 0, FLOATING | POINTER ) );

			return true;

		}

		int32_t held = fpr ( reg ( 1 ), 8 );
		const expr& node = k.exprs [ static_cast < size_t > ( held ) ];
		int32_t value = node.kind == op::CAST && node.bits == ( FLOATING | POINTER ) && node.a >= 0 ? node.a : k.cast ( held, 8, 0 );

		if ( ppc_same ( plain, "mfvsrwz" ) || ppc_same ( plain, "mffprwz" ) )
			value = k.cast ( k.cast ( value, 4, 0 ), width ( ), UNSIGNED );

		set_gpr ( reg ( 0 ), value );

		return true;

	} else
		return false;

	auto source = [ & ] ( int32_t i ) {

		return fpr ( reg ( i ), size );

	};

	auto put = [ & ] ( int32_t value ) {

		set_fpr ( reg ( 0 ), value );

		if ( code & 1 && opcode != 60 )
			fields.kind [ 1 ] = 0;

	};

	auto ends = [ & ] ( const char* tail ) {

		int32_t t = 0;

		while ( tail [ t ] )
			t++;

		return used >= t && ppc_same ( plain + used - t, tail );

	};

	auto int_bits = [ & ] ( int32_t value, uint8_t bytes, bool sign ) {

		int32_t converted = k.make ( op::CAST, bytes, value, -1, 0, sign ? SIGNED : UNSIGNED );

		return k.make ( op::CAST, 8, converted, -1, 0, FLOATING | POINTER );

	};

	auto from_bits = [ & ] ( int32_t held, bool sign, uint8_t bytes ) {

		const expr& node = k.exprs [ static_cast < size_t > ( held ) ];
		int32_t inner = node.kind == op::CAST && node.bits == ( FLOATING | POINTER ) && node.a >= 0 ? node.a : k.cast ( held, 8, 0 );

		return k.make ( op::CAST, bytes, k.cast ( inner, 8, sign ? SIGNED : UNSIGNED ), -1, 0, FLOATING );

	};

	if ( ppc_starts ( plain, "fadd" ) || ppc_starts ( plain, "xsadd" ) ) { put ( k.binary ( op::ADD, source ( 1 ), source ( 2 ), size, FLOATING ) ); return true; }
	if ( ppc_starts ( plain, "fsub" ) || ppc_starts ( plain, "xssub" ) ) { put ( k.binary ( op::SUB, source ( 1 ), source ( 2 ), size, FLOATING ) ); return true; }
	if ( ppc_starts ( plain, "fmul" ) || ppc_starts ( plain, "xsmul" ) ) { put ( k.binary ( op::MUL, source ( 1 ), source ( 2 ), size, FLOATING ) ); return true; }
	if ( ppc_starts ( plain, "fdiv" ) || ppc_starts ( plain, "xsdiv" ) ) { put ( k.binary ( op::DIV, source ( 1 ), source ( 2 ), size, FLOATING ) ); return true; }

	if ( ppc_starts ( plain, "fmadd" ) || ppc_starts ( plain, "fmsub" ) || ppc_starts ( plain, "fnmadd" ) || ppc_starts ( plain, "fnmsub" ) ) {

		int32_t product = k.binary ( op::MUL, source ( 1 ), source ( 2 ), size, FLOATING );
		int32_t addend = source ( 3 );
		bool minus = plain [ 1 ] == 'm' ? plain [ 2 ] == 's' : plain [ 3 ] == 's';
		int32_t value = k.binary ( minus ? op::SUB : op::ADD, product, addend, size, FLOATING );

		if ( plain [ 1 ] == 'n' )
			value = k.make ( op::NEG, size, value, -1, 0, FLOATING );

		put ( value );

		return true;

	}

	if ( ppc_starts ( plain, "xsmadda" ) || ppc_starts ( plain, "xsmsuba" ) || ppc_starts ( plain, "xsnmadda" ) || ppc_starts ( plain, "xsnmsuba" ) || ppc_starts ( plain, "xsmaddm" ) || ppc_starts ( plain, "xsmsubm" ) || ppc_starts ( plain, "xsnmaddm" ) || ppc_starts ( plain, "xsnmsubm" ) ) {

		bool negated = plain [ 2 ] == 'n';
		const char* body = plain + ( negated ? 3 : 2 );
		bool minus = body [ 1 ] == 's';
		bool a_form = body [ 4 ] == 'a';
		int32_t t = source ( 0 );
		int32_t a = source ( 1 );
		int32_t c = source ( 2 );
		int32_t product = a_form ? k.binary ( op::MUL, a, c, size, FLOATING ) : k.binary ( op::MUL, a, t, size, FLOATING );
		int32_t addend = a_form ? t : c;
		int32_t value = k.binary ( minus ? op::SUB : op::ADD, product, addend, size, FLOATING );

		if ( negated )
			value = k.make ( op::NEG, size, value, -1, 0, FLOATING );

		put ( value );

		return true;

	}

	if ( ppc_same ( plain, "fneg" ) || ppc_starts ( plain, "xsneg" ) ) { put ( k.make ( op::NEG, size, source ( 1 ), -1, 0, FLOATING ) ); return true; }
	if ( ppc_same ( plain, "fmr" ) ) { put ( source ( 1 ) ); return true; }

	if ( ppc_same ( plain, "fabs" ) || ppc_starts ( plain, "xsabs" ) || ppc_same ( plain, "fnabs" ) || ppc_starts ( plain, "xsnabs" ) ) {

		int32_t made = intrinsic ( size == 4 ? I_FABSF : I_FABS, size, source ( 1 ) );

		k.exprs [ static_cast < size_t > ( made ) ].bits |= FLOATING;
		put ( plain [ 1 ] == 'n' || plain [ 2 ] == 'n' ? k.make ( op::NEG, size, made, -1, 0, FLOATING ) : made );

		return true;

	}

	if ( ppc_starts ( plain, "fsqrt" ) || ppc_starts ( plain, "xssqrt" ) ) {

		int32_t made = intrinsic ( size == 4 ? I_SQRTF : I_SQRT, size, source ( 1 ) );

		k.exprs [ static_cast < size_t > ( made ) ].bits |= FLOATING;
		put ( made );

		return true;

	}

	if ( ppc_same ( plain, "frin" ) || ppc_same ( plain, "friz" ) || ppc_same ( plain, "frip" ) || ppc_same ( plain, "frim" ) || ppc_starts ( plain, "xsrdpi" ) ) {

		char mode = plain [ 1 ] == 'r' ? plain [ 3 ] : ( plain [ 6 ] ? plain [ 6 ] : 'n' );
		int32_t id = mode == 'z' ? I_TRUNC : ( mode == 'p' ? I_CEIL : ( mode == 'm' ? I_FLOOR : I_ROUND ) );
		int32_t made = intrinsic ( id, 8, source ( 1 ) );

		k.exprs [ static_cast < size_t > ( made ) ].bits |= FLOATING;
		put ( made );

		return true;

	}

	if ( ppc_same ( plain, "frsp" ) || ppc_same ( plain, "xscvdpsp" ) || ppc_same ( plain, "xsrsp" ) ) {

		put ( k.make ( op::CAST, 4, fpr ( reg ( 1 ), 8 ), -1, 0, FLOATING ) );

		return true;

	}

	if ( ppc_same ( plain, "xscvspdp" ) ) {

		put ( k.make ( op::CAST, 8, fpr ( reg ( 1 ), 4 ), -1, 0, FLOATING ) );

		return true;

	}

	if ( ppc_starts ( plain, "fctiw" ) || ppc_starts ( plain, "fctid" ) || ppc_starts ( plain, "xscvdpsx" ) || ppc_starts ( plain, "xscvdpux" ) ) {

		bool word = plain [ 4 ] == 'w' || ends ( "ws" );
		bool sign = !( plain [ 5 ] == 'u' || plain [ 5 ] == 'U' || ppc_starts ( plain, "xscvdpux" ) );

		put ( int_bits ( fpr ( reg ( 1 ), 8 ), word ? 4 : 8, sign ) );

		return true;

	}

	if ( ppc_starts ( plain, "fcfid" ) || ppc_same ( plain, "xscvsxddp" ) || ppc_same ( plain, "xscvuxddp" ) || ppc_same ( plain, "xscvsxdsp" ) || ppc_same ( plain, "xscvuxdsp" ) ) {

		bool sign = !( plain [ 5 ] == 'u' || ppc_starts ( plain, "xscvux" ) );
		uint8_t bytes = ( opcode == 59 || ends ( "s" ) || ends ( "sp" ) || ends ( "us" ) ) ? 4 : 8;

		if ( ppc_same ( plain, "fcfid" ) || ppc_same ( plain, "fcfidu" ) || ppc_same ( plain, "xscvsxddp" ) || ppc_same ( plain, "xscvuxddp" ) )
			bytes = 8;

		put ( from_bits ( fpr ( reg ( 1 ), 8 ), sign, bytes ) );

		return true;

	}

	if ( ppc_same ( plain, "fsel" ) ) {

		int32_t test = k.binary ( op::GE, source ( 1 ), k.make ( op::REAL, size, -1, -1, 0, FLOATING ), size, FLOATING );
		int32_t chosen = k.make ( op::TERNARY, size, test, source ( 2 ), 0, FLOATING );

		k.exprs [ static_cast < size_t > ( chosen ) ].c = source ( 3 );
		k.deepen ( chosen );
		put ( chosen );

		return true;

	}

	if ( ppc_same ( plain, "fcmpu" ) || ppc_same ( plain, "fcmpo" ) || ppc_same ( plain, "xscmpudp" ) || ppc_same ( plain, "xscmpodp" ) ) {

		set_field ( reg ( 0 ), 4, fpr ( reg ( 1 ), 8 ), fpr ( reg ( 2 ), 8 ), 8, 0 );

		return true;

	}

	if ( ppc_starts ( plain, "xsmax" ) || ppc_starts ( plain, "xsmin" ) ) {

		int32_t made = intrinsic ( plain [ 3 ] == 'a' ? I_FMAX : I_FMIN, 8, source ( 1 ), source ( 2 ) );

		k.exprs [ static_cast < size_t > ( made ) ].bits |= FLOATING;
		put ( made );

		return true;

	}

	if ( ppc_same ( plain, "xxlxor" ) && ins.count == 3 && reg ( 1 ) == reg ( 2 ) ) {

		put ( k.make ( op::REAL, 8, -1, -1, 0, FLOATING ) );

		return true;

	}

	if ( ppc_same ( plain, "xxlor" ) && ins.count == 3 && reg ( 1 ) == reg ( 2 ) ) {

		put ( fpr ( reg ( 1 ), 0 ) );

		return true;

	}

	return false;

}

bool decompiler::ppc_machine::integer_op ( const ppc::instruction& ins ) {

	builder& k = *b;
	uint32_t code = ins.code;
	uint32_t opcode = code >> 26;
	uint32_t rt = ( code >> 21 ) & 31;
	uint32_t ra = ( code >> 16 ) & 31;
	uint32_t rb = ( code >> 11 ) & 31;
	int64_t immediate = static_cast < int64_t > ( static_cast < int16_t > ( code & 0xFFFF ) );
	uint64_t low = code & 0xFFFF;
	uint8_t w = width ( );
	bool dot = ( code & 1 ) != 0;
	int64_t offset = 0;

	if ( ins.length == 8 ) {

		if ( ( ins.prefix >> 24 ) == 6 && opcode == 14 && ins.count >= 3 ) {

			int64_t value = ins.operands [ ins.count >= 4 ? 2 : 1 ].value;

			if ( ins.relative )
				set_gpr ( rt, k.make ( op::CONST, w, -1, -1, static_cast < int64_t > ( ins.address + static_cast < uint64_t > ( value ) ), POINTER ) );
			else if ( ins.count >= 4 && ra )
				set_gpr ( rt, k.binary ( op::ADD, gpr ( ra, w ), k.constant ( value, w ), w ) );
			else
				set_gpr ( rt, k.constant ( value, w ) );

			return true;

		}

		if ( ( ins.prefix >> 24 ) == 6 && opcode == 14 && ins.count == 2 ) {

			set_gpr ( rt, k.constant ( ins.operands [ 1 ].value, w ) );

			return true;

		}

		return false;

	}

	auto finish = [ & ] ( uint32_t target, int32_t value ) {

		set_gpr ( target, value );

		if ( dot )
			record ( value, w );

		return true;

	};

	switch ( opcode ) {

		case 14:

			if ( rt == 1 ) {

				if ( ra == 1 )
					delta += immediate;
				else if ( ra == 31 && frame )
					delta = frame_delta + immediate;

				return true;

			}

			if ( !ra ) {

				set_gpr ( rt, k.constant ( immediate, w ) );

				return true;

			}

			if ( stack_of ( ra, offset ) ) {

				set_gpr ( rt, k.make ( op::ADDRESS, w, -1, -1, k.stack_var ( offset + immediate, unsized_addresses ? 0 : w ), POINTER ) );

				return true;

			} else {

				int32_t base = gpr ( ra, w );
				const expr& held = k.exprs [ static_cast < size_t > ( base ) ];

				if ( held.kind == op::CONST ) {

					uint64_t folded = static_cast < uint64_t > ( held.value + immediate ) & ( wide ? ~0ull : 0xFFFFFFFFull );
					int32_t made = k.constant ( static_cast < int64_t > ( folded ), w );

					if ( ( held.bits & POINTER ) || ( k.file && k.file->section_at ( folded ) >= 0 && folded >= 0x1000 ) )
						k.exprs [ static_cast < size_t > ( made ) ].bits |= POINTER;

					set_gpr ( rt, made );

				} else
					set_gpr ( rt, immediate ? k.binary ( op::ADD, base, k.constant ( immediate, w ), w ) : base );

			}

			return true;

		case 15: {

			int64_t high = static_cast < int64_t > ( static_cast < int32_t > ( static_cast < uint32_t > ( low ) << 16 ) );

			if ( rt == 2 && wide )
				return true;

			if ( !ra ) {

				set_gpr ( rt, k.constant ( wide ? high : static_cast < int64_t > ( static_cast < uint32_t > ( high ) ), w ) );

				return true;

			}

			int32_t base = gpr ( ra, w );
			const expr& held = k.exprs [ static_cast < size_t > ( base ) ];

			if ( held.kind == op::CONST ) {

				uint64_t folded = static_cast < uint64_t > ( held.value + high ) & ( wide ? ~0ull : 0xFFFFFFFFull );
				int32_t made = k.constant ( static_cast < int64_t > ( folded ), w );

				if ( held.bits & POINTER )
					k.exprs [ static_cast < size_t > ( made ) ].bits |= POINTER;

				set_gpr ( rt, made );

			} else
				set_gpr ( rt, k.binary ( op::ADD, base, k.constant ( high, w ), w ) );

			return true;

		}

		case 7:
			set_gpr ( rt, k.binary ( op::MUL, gpr ( ra, w ), k.constant ( immediate, w ), w, SIGNED ) );
			return true;

		case 8: {

			int32_t value = k.binary ( op::SUB, k.constant ( immediate, w ), gpr ( ra, w ), w );

			carry = k.binary ( op::LE, gpr ( ra, w ), k.constant ( immediate, w ), w, UNSIGNED );
			set_gpr ( rt, value );

			return true;

		}

		case 12:
		case 13: {

			int32_t left = gpr ( ra, w );
			int32_t value = k.binary ( op::ADD, left, k.constant ( immediate, w ), w );

			carry = k.binary ( op::LT, value, left, w, UNSIGNED );
			set_gpr ( rt, value );

			if ( opcode == 13 )
				record ( value, w );

			return true;

		}

		case 10:
		case 11: {

			bool doubleword = ( ( code >> 21 ) & 1 ) != 0 && wide;
			uint8_t size = doubleword ? 8 : 4;
			int32_t left = gpr ( ra, size );

			set_field ( ( code >> 23 ) & 7, 1, left, k.constant ( opcode == 10 ? static_cast < int64_t > ( low ) : immediate, size ), size, opcode == 10 ? UNSIGNED : SIGNED );

			return true;

		}

		case 24:
		case 25:
		case 26:
		case 27:
		case 28:
		case 29: {

			uint64_t bits = ( opcode & 1 ) ? low << 16 : low;
			int32_t source = gpr ( rt, w );
			op shape = opcode < 26 ? op::OR : ( opcode < 28 ? op::XOR : op::AND );

			if ( opcode == 24 && !rt && !ra && !low )
				return true;

			if ( !bits && opcode < 28 ) {

				set_gpr ( ra, source );

				return true;

			}

			int32_t value = -1;
			const expr& held = k.exprs [ static_cast < size_t > ( source ) ];

			if ( held.kind == op::CONST ) {

				uint64_t raw = static_cast < uint64_t > ( held.value );
				uint64_t folded = shape == op::OR ? raw | bits : ( shape == op::XOR ? raw ^ bits : raw & bits );

				value = k.constant ( static_cast < int64_t > ( folded & ( wide ? ~0ull : 0xFFFFFFFFull ) ), w );

				if ( held.bits & POINTER )
					k.exprs [ static_cast < size_t > ( value ) ].bits |= POINTER;

			} else if ( opcode == 28 && bits == 0xFF )
				value = k.cast ( k.cast ( source, 1, 0 ), w, UNSIGNED );
			else if ( opcode == 28 && bits == 0xFFFF )
				value = k.cast ( k.cast ( source, 2, 0 ), w, UNSIGNED );
			else
				value = k.binary ( shape, source, k.constant ( static_cast < int64_t > ( bits ), w ), w );

			set_gpr ( ra, value );

			if ( opcode >= 28 )
				record ( value, w );

			return true;

		}

		case 4: {

			uint32_t form = code & 63;

			if ( form != 48 && form != 49 && form != 51 )
				return false;

			int32_t left = gpr ( ra, 8 );
			int32_t right = gpr ( rb, 8 );
			int32_t addend = gpr ( ( code >> 6 ) & 31, 8 );

			if ( form != 51 )
				return false;

			set_gpr ( rt, k.binary ( op::ADD, k.binary ( op::MUL, left, right, 8, SIGNED ), addend, 8 ) );

			return true;

		}

		case 31:
			break;

		default:
			return false;

	}

	uint32_t xo = ppc_xo ( code );

	if ( xo == 316 && rt == rb )
		return finish ( ra, k.constant ( 0, w ) );
	uint32_t xo9 = xo & 0x1FF;

	if ( ( ( code >> 1 ) & 31 ) == 15 ) {

		uint32_t bit = ( code >> 6 ) & 31;
		int32_t test = field_test ( bit, true );
		int32_t chosen = k.make ( op::TERNARY, w, test, gpr0 ( ra, w ), 0, 0 );

		k.exprs [ static_cast < size_t > ( chosen ) ].c = gpr ( rb, w );
		k.deepen ( chosen );
		set_gpr ( rt, chosen );
		materialize ( static_cast < int32_t > ( rt ), ins.address );

		return true;

	}

	switch ( xo9 ) {

		case 266:
			return finish ( rt, k.binary ( op::ADD, gpr ( ra, w ), gpr ( rb, w ), w ) );

		case 40:
			return finish ( rt, k.binary ( op::SUB, gpr ( rb, w ), gpr ( ra, w ), w ) );

		case 104: {

			int32_t value = gpr ( ra, w );
			const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

			return finish ( rt, held.kind == op::CONST ? k.constant ( -held.value, w ) : k.make ( op::NEG, w, value ) );

		}

		case 235:
			return finish ( rt, w == 8 ? k.cast ( k.binary ( op::MUL, gpr ( ra, 4 ), gpr ( rb, 4 ), 4, SIGNED ), 8, SIGNED ) : k.binary ( op::MUL, gpr ( ra, 4 ), gpr ( rb, 4 ), 4, SIGNED ) );

		case 233:
			return finish ( rt, k.binary ( op::MUL, gpr ( ra, 8 ), gpr ( rb, 8 ), 8, SIGNED ) );

		case 75:
		case 11: {

			int32_t left = k.cast ( gpr ( ra, 4 ), 8, xo9 == 75 ? SIGNED : UNSIGNED );
			int32_t right = k.cast ( gpr ( rb, 4 ), 8, xo9 == 75 ? SIGNED : UNSIGNED );
			int32_t high = k.cast ( k.binary ( op::SHR, k.binary ( op::MUL, left, right, 8, xo9 == 75 ? SIGNED : UNSIGNED ), k.constant ( 32, 1 ), 8, xo9 == 75 ? SIGNED : UNSIGNED ), 4, 0 );

			return finish ( rt, w == 8 ? k.cast ( high, 8, xo9 == 75 ? SIGNED : UNSIGNED ) : high );

		}

		case 73:
		case 9:
			return finish ( rt, intrinsic ( xo9 == 73 ? I_MULH : I_UMULH, 8, gpr ( ra, 8 ), gpr ( rb, 8 ) ) );

		case 491:
		case 459:
			return finish ( rt, w == 8 ? k.cast ( k.binary ( op::DIV, gpr ( ra, 4 ), gpr ( rb, 4 ), 4, xo9 == 491 ? SIGNED : UNSIGNED ), 8, xo9 == 491 ? SIGNED : UNSIGNED ) : k.binary ( op::DIV, gpr ( ra, 4 ), gpr ( rb, 4 ), 4, xo9 == 491 ? SIGNED : UNSIGNED ) );

		case 489:
		case 457:
			return finish ( rt, k.binary ( op::DIV, gpr ( ra, 8 ), gpr ( rb, 8 ), 8, xo9 == 489 ? SIGNED : UNSIGNED ) );

		case 10:
		case 8: {

			int32_t left = gpr ( ra, w );
			int32_t right = gpr ( rb, w );
			int32_t value = xo9 == 10 ? k.binary ( op::ADD, left, right, w ) : k.binary ( op::SUB, right, left, w );

			carry = xo9 == 10 ? k.binary ( op::LT, value, left, w, UNSIGNED ) : k.binary ( op::LE, left, right, w, UNSIGNED );

			return finish ( rt, value );

		}

		case 138:
		case 136:
		case 202:
		case 200:
		case 234:
		case 232: {

			int32_t in = carry >= 0 ? k.cast ( k.cast ( carry, 1, UNSIGNED ), w, UNSIGNED ) : k.make ( op::INTRINSIC, w, -1, -1, I_FLAGS );
			int32_t left = gpr ( ra, w );
			int32_t right = xo9 == 138 || xo9 == 136 ? gpr ( rb, w ) : ( xo9 == 234 || xo9 == 232 ? k.constant ( -1, w ) : k.constant ( 0, w ) );
			int32_t value = -1;

			if ( xo9 == 138 || xo9 == 202 || xo9 == 234 )
				value = k.binary ( op::ADD, k.binary ( op::ADD, left, right, w ), in, w );
			else
				value = k.binary ( op::ADD, k.binary ( op::ADD, k.make ( op::NOT, w, left ), right, w ), in, w );

			carry = -1;

			return finish ( rt, value );

		}

		default:
			break;

	}

	switch ( xo ) {

		case 444:
		case 28:
		case 316:
		case 476:
		case 124:
		case 60:
		case 412:
		case 284: {

			int32_t left = gpr ( rt, w );
			int32_t right = gpr ( rb, w );

			if ( xo == 444 && rt == rb ) {

				if ( ra == 31 && rt == 1 ) {

					frame = true;
					frame_delta = delta;
					note_frame ( );

					return true;

				}

				if ( ra == 1 && rt == 31 && frame ) {

					delta = frame_delta;

					return true;

				}

				if ( ra == 1 )
					return true;

				if ( ( link_regs >> rt ) & 1 ) {

					link_regs |= 1u << ra;

					return true;

				}

				return finish ( ra, left );

			}

			int32_t value = -1;

			switch ( xo ) {

				case 444: value = k.binary ( op::OR, left, right, w ); break;
				case 28: value = k.binary ( op::AND, left, right, w ); break;
				case 316: value = k.binary ( op::XOR, left, right, w ); break;
				case 476: value = k.make ( op::NOT, w, k.binary ( op::AND, left, right, w ) ); break;
				case 124: value = rt == rb ? k.make ( op::NOT, w, left ) : k.make ( op::NOT, w, k.binary ( op::OR, left, right, w ) ); break;
				case 60: value = k.binary ( op::AND, left, k.make ( op::NOT, w, right ), w ); break;
				case 412: value = k.binary ( op::OR, left, k.make ( op::NOT, w, right ), w ); break;
				default: value = k.make ( op::NOT, w, k.binary ( op::XOR, left, right, w ) ); break;

			}

			return finish ( ra, value );

		}

		case 24:
		case 536:
		case 792:
		case 27:
		case 539:
		case 794: {

			bool doubleword = xo == 27 || xo == 539 || xo == 794;
			uint8_t size = doubleword ? 8 : 4;
			int32_t value = gpr ( rt, size );
			int32_t amount = k.binary ( op::AND, gpr ( rb, 4 ), k.constant ( doubleword ? 127 : 63, 4 ), 4 );
			op shape = xo == 24 || xo == 27 ? op::SHL : op::SHR;
			int32_t made = k.binary ( shape, value, amount, size, xo == 792 || xo == 794 ? SIGNED : ( shape == op::SHR ? UNSIGNED : 0 ) );

			if ( w == 8 && size == 4 )
				made = k.cast ( made, 8, xo == 792 ? SIGNED : UNSIGNED );

			if ( xo == 792 || xo == 794 )
				carry = -1;

			return finish ( ra, made );

		}

		case 824: {

			int32_t made = k.binary ( op::SHR, gpr ( rt, 4 ), k.constant ( rb, 1 ), 4, SIGNED );

			carry = -1;

			return finish ( ra, w == 8 ? k.cast ( made, 8, SIGNED ) : made );

		}

		case 954:
		case 922:
		case 986: {

			uint8_t narrow = xo == 954 ? 1 : ( xo == 922 ? 2 : 4 );
			int32_t value = gpr ( rt, w );

			return finish ( ra, k.cast ( k.cast ( value, narrow, 0 ), w, SIGNED ) );

		}

		case 26:
		case 58:
			return finish ( ra, intrinsic ( I_CLZ, xo == 58 ? 8 : 4, gpr ( rt, xo == 58 ? 8 : 4 ) ) );

		case 538:
		case 570:
			return finish ( ra, intrinsic ( I_TZCNT, xo == 570 ? 8 : 4, gpr ( rt, xo == 570 ? 8 : 4 ) ) );

		case 378:
		case 506:
			return finish ( ra, intrinsic ( I_POPCNT, xo == 506 ? 8 : 4, gpr ( rt, xo == 506 ? 8 : 4 ) ) );

		case 0:
		case 32: {

			bool doubleword = ( ( code >> 21 ) & 1 ) != 0 && wide;
			uint8_t size = doubleword ? 8 : 4;

			set_field ( ( code >> 23 ) & 7, 1, gpr ( ra, size ), gpr ( rb, size ), size, xo == 32 ? UNSIGNED : SIGNED );

			return true;

		}

		case 339: {

			uint32_t spr = ( ( code >> 16 ) & 31 ) | ( ( ( code >> 11 ) & 31 ) << 5 );

			if ( spr == 8 ) {

				link_regs |= 1u << rt;
				regs [ rt ] = -1;

				return true;

			}

			if ( spr == 9 ) {

				set_gpr ( rt, family_value ( 1 ) );

				return true;

			}

			return false;

		}

		case 467: {

			uint32_t spr = ( ( code >> 16 ) & 31 ) | ( ( ( code >> 11 ) & 31 ) << 5 );

			if ( spr == 8 )
				return true;

			if ( spr == 9 ) {

				regs [ 1 ] = gpr ( rt, w );
				reg_at [ 1 ] = now;

				return true;

			}

			return false;

		}

		case 598:
		case 854:
		case 278:
		case 246:
		case 54:
		case 86:
			return false;

		default:
			break;

	}

	if ( ( ( code >> 2 ) & 0x1FF ) == 413 ) {

		uint32_t sh = rb | ( ( ( code >> 1 ) & 1 ) << 5 );

		carry = -1;

		return finish ( ra, k.binary ( op::SHR, gpr ( rt, 8 ), k.constant ( sh, 1 ), 8, SIGNED ) );

	}

	if ( ( ( code >> 2 ) & 0x1FF ) == 445 ) {

		uint32_t sh = rb | ( ( ( code >> 1 ) & 1 ) << 5 );

		return finish ( ra, k.binary ( op::SHL, k.cast ( k.cast ( gpr ( rt, 8 ), 4, 0 ), 8, SIGNED ), k.constant ( sh, 1 ), 8 ) );

	}

	return false;

}

void decompiler::ppc_machine::step ( const ppc::instruction& ins, uint64_t live_after, uint64_t def ) {

	uint32_t opcode = ins.code >> 26;

	wide_live = live_after;
	now = ins.address;

	if ( ins.control == ppc::flow::CALL ) {

		uint64_t direct = ins.direct ( ) ? ins.target ( ) : 0;

		flush ( ~ppc_clobbered ( ) );

		int32_t made = call ( ins, direct );

		forget_calls ( );
		finish_call ( ins, made );

		return;

	}

	if ( ins.control != ppc::flow::NONE ) {

		if ( ins.control == ppc::flow::STOP )
			emit ( stmt::EXPR, -1, intrinsic ( I_DEBUGBREAK, 4, -1 ), ins.address );

		return;

	}

	if ( ppc_same ( ins.name, "nop" ) || ppc_same ( ins.name, "pnop" ) || ppc_same ( ins.name, "xnop" ) )
		return;

	if ( memory_op ( ins ) )
		return;

	if ( integer_op ( ins ) )
		return;

	if ( rotate_op ( ins ) )
		return;

	if ( float_op ( ins ) )
		return;

	bool lanes = false;

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const ppc::operand& item = ins.operands [ i ];

		lanes = lanes || item.type == ppc::kind::VREG || item.type == ppc::kind::VSREG || item.type == ppc::kind::ACC || item.type == ppc::kind::VSPAIR;

	}

	if ( lanes || ( ppc_starts ( ins.name, "d" ) && ( opcode == 59 || opcode == 63 ) ) ) {

		vector_op ( ins, def );

		return;

	}

	opaque ( ins, def );

}