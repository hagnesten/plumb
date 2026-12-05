#include "decompiler/wasm/lifter/wasm_lifter.h"
#include "decompiler/wasm/intrinsics/wasm_intrinsics.h"
#include "decompiler/wasm/frame/wasm_frame.h"
#include "decompiler/lift/constants/constants.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "analysis/machine/machine.h"
#include "loader/wasm/wasm.h"
#include "wasm/decoder/decoder.h"
#include "wasm/printer/printer.h"

decompiler::wasm_value decompiler::wasm_class_value ( int32_t kind ) {

	wasm_value made;

	switch ( kind ) {

		case 1:
			made.size = 8;
			break;

		case 2:
			made.bits = FLOATING;
			break;

		case 3:
			made.size = 8;
			made.bits = FLOATING;
			break;

		case 4:
			made.size = 16;
			made.bits = FLOATING;
			break;

		case 5:
			made.bits = POINTER;
			break;

		default:
			break;

	}

	return made;

}

int32_t decompiler::wasm_lift::emit ( stmt kind, int32_t left, int32_t right ) {

	statement& item = b->statements.emplace ( );

	item.kind = kind;
	item.left = left;
	item.right = right;
	item.address = now;

	return b->statements.count ( ) - 1;

}

int32_t decompiler::wasm_lift::fresh ( uint8_t size, uint8_t bits ) {

	variable& item = b->vars.emplace ( );

	item.kind = var_kind::REGISTER;
	item.family = -1;
	item.size = size;
	item.bits = bits;

	return b->vars.count ( ) - 1;

}

int32_t decompiler::wasm_lift::slot_var ( int32_t slot, int32_t kind ) {

	int32_t key = slot * 6 + kind;

	while ( slots.count ( ) <= key )
		slots.push ( -1 );

	if ( slots [ static_cast < size_t > ( key ) ] < 0 ) {

		wasm_value shape = wasm_class_value ( kind );

		slots [ static_cast < size_t > ( key ) ] = fresh ( shape.size, shape.bits );

	}

	return slots [ static_cast < size_t > ( key ) ];

}

int32_t decompiler::wasm_lift::class_of ( int32_t e ) const {

	if ( e < 0 ) {

		int32_t slot = -e - 2;

		return slot < entry.count ( ) ? entry [ static_cast < size_t > ( slot ) ] : 0;

	}

	const expr& item = b->exprs [ static_cast < size_t > ( e ) ];
	wasm_value shape;

	shape.size = item.size <= 4 ? 4 : ( item.size <= 8 ? 8 : 16 );
	shape.bits = item.bits & ( FLOATING | POINTER );

	if ( shape.size == 16 )
		shape.bits = FLOATING;

	return wasm_class_index ( shape );

}

int32_t decompiler::wasm_lift::read ( int32_t position ) {

	int32_t e = stack [ static_cast < size_t > ( position ) ];

	if ( e >= 0 )
		return e;

	int32_t slot = -e - 2;
	int32_t made = b->var_expr ( slot_var ( slot, class_of ( e ) ), 0 );

	stack [ static_cast < size_t > ( position ) ] = made;

	return made;

}

int32_t decompiler::wasm_lift::pop ( ) {

	if ( stack.empty ( ) ) {

		rough = true;

		return b->constant ( 0, 4 );

	}

	int32_t value = read ( stack.count ( ) - 1 );

	stack.pop ( );

	return value;

}

void decompiler::wasm_lift::push ( int32_t e ) {

	if ( e >= 0 && b->exprs [ static_cast < size_t > ( e ) ].depth > 24 )
		e = temp ( e );

	stack.push ( e );

}

bool decompiler::wasm_lift::impure ( int32_t e, int32_t depth ) const {

	if ( e < 0 || depth > 48 )
		return false;

	const expr& item = b->exprs [ static_cast < size_t > ( e ) ];

	if ( item.kind == op::LOAD || item.kind == op::CALL || item.kind == op::INTRINSIC || ( item.kind == op::GLOBAL && !( item.bits & POINTER ) ) )
		return true;

	if ( impure ( item.a, depth + 1 ) || impure ( item.b, depth + 1 ) || impure ( item.c, depth + 1 ) )
		return true;

	for ( int32_t i = 0; i < item.arg_count; i++ ) {

		if ( impure ( b->args [ static_cast < size_t > ( item.first_arg + i ) ], depth + 1 ) )
			return true;

	}

	return false;

}

int32_t decompiler::wasm_lift::temp ( int32_t e ) {

	wasm_value shape = wasm_class_value ( class_of ( e ) );
	int32_t var = fresh ( shape.size, shape.bits );
	int32_t value = b->exprs [ static_cast < size_t > ( e ) ].size < shape.size && !( shape.bits & FLOATING ) ? b->cast ( e, shape.size, 0 ) : e;

	while ( temporary.count ( ) <= var )
		temporary.push ( 0 );

	temporary [ static_cast < size_t > ( var ) ] = 1;

	emit ( stmt::ASSIGN, b->var_expr ( var, 0 ), value );

	return b->var_expr ( var, 0 );

}

void decompiler::wasm_lift::store_slot ( int32_t position ) {

	int32_t e = read ( position );
	int32_t kind = class_of ( e );
	int32_t var = slot_var ( position, kind );
	const expr& item = b->exprs [ static_cast < size_t > ( e ) ];

	if ( item.kind == op::VAR && item.value == var )
		return;

	wasm_value shape = wasm_class_value ( kind );
	int32_t value = item.size < shape.size && !( shape.bits & FLOATING ) ? b->cast ( e, shape.size, 0 ) : e;

	emit ( stmt::ASSIGN, b->var_expr ( var, 0 ), value );
	stack [ static_cast < size_t > ( position ) ] = b->var_expr ( var, 0 );

}

void decompiler::wasm_lift::flush ( ) {

	for ( int32_t i = 0; i < stack.count ( ); i++ )
		store_slot ( i );

}

void decompiler::wasm_lift::settle ( ) {

	for ( int32_t i = 0; i < stack.count ( ); i++ ) {

		int32_t e = stack [ static_cast < size_t > ( i ) ];

		if ( e >= 0 && impure ( e, 0 ) )
			stack [ static_cast < size_t > ( i ) ] = temp ( e );

	}

}

void decompiler::wasm_lift::spill ( int32_t var ) {

	for ( int32_t i = 0; i < stack.count ( ); i++ ) {

		int32_t e = stack [ static_cast < size_t > ( i ) ];

		if ( e >= 0 && b->references ( e, var, -1 ) )
			stack [ static_cast < size_t > ( i ) ] = temp ( e );

	}

}

int32_t decompiler::wasm_lift::truth ( int32_t e ) {

	const expr& item = b->exprs [ static_cast < size_t > ( e ) ];

	if ( ( item.kind >= op::EQ && item.kind <= op::LOR ) || item.kind == op::LNOT )
		return e;

	if ( item.kind == op::CAST && !( item.bits & FLOATING ) && wasm_boolean ( *b, item.a ) )
		return truth ( item.a );

	return b->binary ( op::NE, e, b->constant ( 0, item.size ), item.size );

}

int32_t decompiler::wasm_lift::intrinsic ( int32_t id, uint8_t size, uint8_t bits, const int32_t* list, int32_t count ) {

	int32_t made = b->make ( op::INTRINSIC, size, -1, -1, id, bits );
	int32_t first = b->args.count ( );

	for ( int32_t i = 0; i < count; i++ )
		b->args.push ( list [ i ] );

	b->exprs [ static_cast < size_t > ( made ) ].first_arg = first;
	b->exprs [ static_cast < size_t > ( made ) ].arg_count = count;
	b->deepen ( made );

	return made;

}

int32_t decompiler::wasm_lift::address ( int32_t base, const wasm::operand& memarg ) {

	uint8_t width = b->exprs [ static_cast < size_t > ( base ) ].size == 8 ? 8 : 4;

	if ( !memarg.value )
		return base;

	return b->binary ( op::ADD, base, b->constant ( memarg.value, width ), width );

}

int32_t decompiler::wasm_lift::call ( const wasm::instruction& ins, int32_t results, int32_t pops ) {

	bool direct = ins.operands [ 0 ].type == wasm::kind::FUNCTION;
	int32_t target = -1;
	int32_t list [ 64 ];
	int32_t count = 0;
	uint32_t type = direct ? loader::wasm_function_type ( *image, ins.operands [ 0 ].index ) : ins.operands [ 0 ].index;
	wasm_shape shape;

	if ( !direct && pops > 0 ) {

		target = pop ( );
		pops--;

		if ( ( ins.opcode == 0x11 || ins.opcode == 0x13 ) && ins.operands [ 1 ].index ) {

			int32_t pair [ 2 ] = { b->constant ( ins.operands [ 1 ].index, 4 ), target };

			target = intrinsic ( wasm_intrinsic_id ( 0x25 ), 4, POINTER, pair, 2 );

		}

	}

	if ( pops > 64 ) {

		rough = true;

		for ( ; pops > 64; pops-- )
			pop ( );

	}

	for ( int32_t i = pops - 1; i >= 0; i-- )
		list [ i ] = pop ( );

	count = pops;
	settle ( );
	wasm_type_shape ( *image, type, shape );

	wasm_value result = shape.results ? wasm_class ( shape.single ) : wasm_value ( );
	uint64_t callee = direct ? loader::wasm_function_address ( *image, ins.operands [ 0 ].index ) : 0;
	int32_t made = b->make ( op::CALL, result.size, target, -1, static_cast < int64_t > ( callee ), result.bits );
	int32_t first = b->args.count ( );

	for ( int32_t i = 0; i < count; i++ )
		b->args.push ( list [ i ] );

	b->exprs [ static_cast < size_t > ( made ) ].first_arg = first;
	b->exprs [ static_cast < size_t > ( made ) ].arg_count = count;
	b->deepen ( made );

	if ( results < 0 )
		return made;

	if ( !results ) {

		emit ( stmt::EXPR, -1, made );

		return -1;

	}

	push ( temp ( made ) );

	for ( int32_t i = 1; i < results; i++ ) {

		rough = true;
		push ( intrinsic ( wasm_result_id ( ), 4, 0, nullptr, 0 ) );

	}

	return made;

}

void decompiler::wasm_lift::copy ( int32_t base, int32_t arity ) {

	int32_t height = stack.count ( );

	if ( base < 0 || arity <= 0 || base + arity > height || base == height - arity )
		return;

	for ( int32_t i = 0; i < arity; i++ ) {

		int32_t source = read ( height - arity + i );
		int32_t var = slot_var ( base + i, class_of ( source ) );

		emit ( stmt::ASSIGN, b->var_expr ( var, 0 ), source );

	}

}

bool decompiler::wasm_float_constant ( uint32_t code, const wasm::operand& item, builder& b, int32_t& out ) {

	if ( code != 0x43 && code != 0x44 )
		return false;

	out = b.make ( op::REAL, code == 0x43 ? 4 : 8, -1, -1, static_cast < int64_t > ( item.extra ), FLOATING );

	return true;

}

bool decompiler::wasm_lift::numeric ( const wasm::instruction& ins ) {

	uint32_t code = ins.opcode;

	if ( ( code >= 0x6A && code <= 0x78 ) || ( code >= 0x7C && code <= 0x8A ) ) {

		const op kinds [ 15 ] = { op::ADD, op::SUB, op::MUL, op::DIV, op::DIV, op::MOD, op::MOD, op::AND, op::OR, op::XOR, op::SHL, op::SHR, op::SHR, op::ADD, op::ADD };
		const uint8_t signs [ 15 ] = { 0, 0, 0, SIGNED, UNSIGNED, SIGNED, UNSIGNED, 0, 0, 0, 0, SIGNED, UNSIGNED, 0, 0 };
		uint8_t size = code >= 0x7C ? 8 : 4;
		uint32_t index = code - ( code >= 0x7C ? 0x7C : 0x6A );
		int32_t right = pop ( );
		int32_t left = pop ( );

		if ( index >= 13 ) {

			int32_t list [ 2 ] = { left, right };

			push ( intrinsic ( index == 13 ? I_ROTL : I_ROTR, size, 0, list, 2 ) );

			return true;

		}

		const expr& mask = b->exprs [ static_cast < size_t > ( right ) ];

		if ( index == 7 && mask.kind == op::CONST && mask.value == 1 && wasm_boolean ( *b, left ) ) {

			push ( left );

			return true;

		}

		push ( b->binary ( kinds [ index ], left, right, size, signs [ index ] ) );

		return true;

	}

	if ( ( code >= 0x46 && code <= 0x4F ) || ( code >= 0x51 && code <= 0x5A ) ) {

		const op kinds [ 10 ] = { op::EQ, op::NE, op::LT, op::LT, op::GT, op::GT, op::LE, op::LE, op::GE, op::GE };
		const uint8_t signs [ 10 ] = { 0, 0, SIGNED, UNSIGNED, SIGNED, UNSIGNED, SIGNED, UNSIGNED, SIGNED, UNSIGNED };
		uint8_t size = code >= 0x51 ? 8 : 4;
		uint32_t index = code - ( code >= 0x51 ? 0x51 : 0x46 );
		int32_t right = pop ( );
		int32_t left = pop ( );

		push ( b->binary ( kinds [ index ], left, right, size, signs [ index ] ) );

		return true;

	}

	if ( code >= 0x5B && code <= 0x66 ) {

		const op kinds [ 6 ] = { op::EQ, op::NE, op::LT, op::GT, op::LE, op::GE };
		uint8_t size = code >= 0x61 ? 8 : 4;
		uint32_t index = code - ( code >= 0x61 ? 0x61 : 0x5B );
		int32_t right = pop ( );
		int32_t left = pop ( );

		push ( b->binary ( kinds [ index ], left, right, size, FLOATING ) );

		return true;

	}

	if ( code == 0x45 || code == 0x50 ) {

		uint8_t size = code == 0x50 ? 8 : 4;
		int32_t value = pop ( );

		if ( wasm_boolean ( *b, value ) ) {

			push ( b->negate ( truth ( value ) ) );

			return true;

		}

		push ( b->binary ( op::EQ, value, b->constant ( 0, size ), size ) );

		return true;

	}

	if ( ( code >= 0x67 && code <= 0x69 ) || ( code >= 0x79 && code <= 0x7B ) ) {

		const int32_t ids [ 3 ] = { I_CLZ, I_TZCNT, I_POPCNT };
		uint8_t size = code >= 0x79 ? 8 : 4;
		int32_t value = pop ( );

		push ( intrinsic ( ids [ code - ( code >= 0x79 ? 0x79 : 0x67 ) ], size, 0, &value, 1 ) );

		return true;

	}

	if ( ( code >= 0x8B && code <= 0x91 ) || ( code >= 0x99 && code <= 0x9F ) ) {

		bool wide = code >= 0x99;
		uint32_t index = code - ( wide ? 0x99 : 0x8B );
		uint8_t size = wide ? 8 : 4;
		int32_t value = pop ( );
		const int32_t singles [ 7 ] = { I_FABSF, -1, I_CEILF, I_FLOORF, I_TRUNCF, I_NEARBYINTF, I_SQRTF };
		const int32_t doubles [ 7 ] = { I_FABS, -1, I_CEIL, I_FLOOR, I_TRUNC, I_NEARBYINT, I_SQRT };

		if ( index == 1 ) {

			push ( b->make ( op::NEG, size, value, -1, 0, FLOATING ) );

			return true;

		}

		push ( intrinsic ( wide ? doubles [ index ] : singles [ index ], size, FLOATING, &value, 1 ) );

		return true;

	}

	if ( ( code >= 0x92 && code <= 0x98 ) || ( code >= 0xA0 && code <= 0xA6 ) ) {

		bool wide = code >= 0xA0;
		uint32_t index = code - ( wide ? 0xA0 : 0x92 );
		uint8_t size = wide ? 8 : 4;
		int32_t right = pop ( );
		int32_t left = pop ( );
		int32_t list [ 2 ] = { left, right };

		if ( index < 4 ) {

			const op kinds [ 4 ] = { op::ADD, op::SUB, op::MUL, op::DIV };

			push ( b->binary ( kinds [ index ], left, right, size, FLOATING ) );

			return true;

		}

		int32_t id = index == 4 ? ( wide ? I_FMIN : I_FMINF ) : ( index == 5 ? ( wide ? I_FMAX : I_FMAXF ) : wasm_intrinsic_id ( code ) );

		push ( intrinsic ( id, size, FLOATING, list, 2 ) );

		return true;

	}

	if ( ( code >= 0xA7 && code <= 0xC4 ) || ( code >= 0xFC0000 && code <= 0xFC0007 ) ) {

		int32_t value = pop ( );

		if ( code >= 0xFC0000 ) {

			uint32_t index = code - 0xFC0000;

			push ( b->make ( op::CAST, index >= 4 ? 8 : 4, value, -1, 0, ( index & 1 ) ? UNSIGNED : SIGNED ) );

			return true;

		}

		switch ( code ) {

			case 0xA7:
				push ( b->cast ( value, 4, 0 ) );
				return true;

			case 0xA8:
			case 0xA9:
			case 0xAA:
			case 0xAB:
				push ( b->make ( op::CAST, 4, value, -1, 0, ( code & 1 ) ? SIGNED : UNSIGNED ) );
				return true;

			case 0xAC:
			case 0xAD:
				push ( b->cast ( value, 8, code == 0xAC ? SIGNED : UNSIGNED ) );
				return true;

			case 0xAE:
			case 0xAF:
			case 0xB0:
			case 0xB1:
				push ( b->make ( op::CAST, 8, value, -1, 0, ( code & 1 ) ? UNSIGNED : SIGNED ) );
				return true;

			case 0xB2:
			case 0xB3:
			case 0xB4:
			case 0xB5:
			case 0xB6:
				push ( b->make ( op::CAST, 4, value, -1, 0, FLOATING | ( code == 0xB3 || code == 0xB5 ? UNSIGNED : 0 ) ) );
				return true;

			case 0xB7:
			case 0xB8:
			case 0xB9:
			case 0xBA:
			case 0xBB:
				push ( b->make ( op::CAST, 8, value, -1, 0, FLOATING | ( code == 0xB8 || code == 0xBA ? UNSIGNED : 0 ) ) );
				return true;

			case 0xBC:
			case 0xBD:
			case 0xBE:
			case 0xBF: {

				uint8_t size = code == 0xBC || code == 0xBE ? 4 : 8;

				push ( intrinsic ( wasm_intrinsic_id ( code ), size, code >= 0xBE ? FLOATING : 0, &value, 1 ) );

				return true;

			}

			default: {

				const uint8_t narrow [ 5 ] = { 1, 2, 1, 2, 4 };
				uint8_t size = code >= 0xC2 ? 8 : 4;

				push ( b->cast ( b->cast ( value, narrow [ code - 0xC0 ], SIGNED ), size, SIGNED ) );

				return true;

			}

		}

	}

	return false;

}

bool decompiler::wasm_lift::generic ( const wasm::instruction& ins ) {

	int32_t pops = 0;
	int32_t pushes = 0;

	if ( !wasm_arity ( *image, ins, pops, pushes ) )
		return false;

	int32_t list [ 16 ];
	int32_t count = 0;
	int32_t taken = pops > 12 ? 12 : pops;

	for ( int32_t i = pops; i > taken; i-- ) {

		pop ( );
		rough = true;

	}

	for ( int32_t i = taken - 1; i >= 0; i-- )
		list [ i ] = pop ( );

	count = taken;

	for ( int32_t i = 0; i < ins.count && count < 16; i++ ) {

		const wasm::operand& item = ins.operands [ i ];

		if ( item.type == wasm::kind::TYPEDEF || item.type == wasm::kind::FIELD || item.type == wasm::kind::NUMBER || item.type == wasm::kind::DATA || item.type == wasm::kind::ELEM || item.type == wasm::kind::TABLE || item.type == wasm::kind::STRING || ( item.type == wasm::kind::MEMORY && item.index ) )
			list [ count++ ] = b->constant ( item.index, 4 );
		else if ( item.type == wasm::kind::LANE || item.type == wasm::kind::REFTYPE )
			list [ count++ ] = b->constant ( item.value, 4 );
		else if ( item.type == wasm::kind::MEMARG ) {

			list [ count++ ] = b->constant ( item.value, item.value > 0x7FFFFFFF ? 8 : 4 );

			if ( item.index && count < 16 )
				list [ count++ ] = b->constant ( item.index, 4 );

		}

	}

	const char* name = ins.name;
	bool vector = ( ins.opcode >> 16 ) == 0xFD;
	bool memory = wasm_name_has ( name, "load" ) || wasm_name_has ( name, "store" );
	wasm_value result;

	if ( vector && !wasm_name_has ( name, "extract_lane" ) && !wasm_name_has ( name, "bitmask" ) && !wasm_name_has ( name, "_true" ) ) {

		result.size = 16;
		result.bits = FLOATING;

	} else if ( name [ 0 ] == 'i' && name [ 1 ] == '6' )
		result.size = 8;
	else if ( name [ 0 ] == 'f' && name [ 1 ] == '3' )
		result.bits = FLOATING;
	else if ( name [ 0 ] == 'f' && name [ 1 ] == '6' ) {

		result.size = 8;
		result.bits = FLOATING;

	} else if ( wasm_name_has ( name, "extract_lane" ) && ( wasm_name_has ( name, "i64x2" ) || wasm_name_has ( name, "f64x2" ) ) )
		result.size = 8;
	else if ( wasm_name_has ( name, ".new" ) || wasm_name_has ( name, "ref." ) || wasm_name_has ( name, "convert_" ) || wasm_name_has ( name, ".as_" ) || wasm_name_has ( name, "concat" ) || wasm_name_has ( name, "slice" ) || wasm_name_has ( name, "string.const" ) || wasm_name_has ( name, "from_code_point" ) )
		result.bits = POINTER;

	if ( wasm_name_has ( name, "ref.test" ) || wasm_name_has ( name, "ref.is_null" ) )
		result.bits = 0;

	if ( !vector || memory )
		settle ( );

	int32_t made = intrinsic ( wasm_intrinsic_id ( ins.opcode ), result.size, result.bits, list, count );

	if ( !pushes ) {

		emit ( stmt::EXPR, -1, made );

		return true;

	}

	push ( vector && !memory ? made : temp ( made ) );

	for ( int32_t i = 1; i < pushes; i++ ) {

		rough = true;
		push ( intrinsic ( wasm_result_id ( ), 4, 0, nullptr, 0 ) );

	}

	return true;

}

bool decompiler::wasm_lift::step ( const wasm::instruction& ins ) {

	uint32_t code = ins.opcode;

	now = ins.address;

	switch ( ins.kind ) {

		case wasm::role::LOCALS:
		case wasm::role::BLOCK:
		case wasm::role::LOOP:
		case wasm::role::END:
		case wasm::role::DELEGATE:
			return true;

		case wasm::role::TRY:
		case wasm::role::TRY_TABLE: {

			wchar_t text [ 400 ];

			wasm::format_text ( ins, text, 400, loader::wasm_name, image );
			b->asm_text.push ( base::text ( text ) );
			emit ( stmt::ASM, b->asm_text.count ( ) - 1, -1 );

			return true;

		}

		case wasm::role::CALL: {

			int32_t pops = 0;
			int32_t pushes = 0;

			if ( !wasm_arity ( *image, ins, pops, pushes ) )
				return false;

			call ( ins, pushes, pops );

			return true;

		}

		default:
			break;

	}

	switch ( code ) {

		case 0x01:
			return true;

		case 0x1A: {

			int32_t value = pop ( );
			const expr& item = b->exprs [ static_cast < size_t > ( value ) ];

			if ( item.kind == op::VAR ) {

				if ( b->statements.count ( ) <= block_first || item.value >= temporary.count ( ) || !temporary [ static_cast < size_t > ( item.value ) ] )
					return true;

				statement& recent = b->statements.back ( );

				if ( recent.kind == stmt::ASSIGN && recent.left >= 0 && b->exprs [ static_cast < size_t > ( recent.left ) ].kind == op::VAR && b->exprs [ static_cast < size_t > ( recent.left ) ].value == item.value ) {

					recent.kind = stmt::EXPR;
					recent.left = -1;

				}

				return true;

			}

			if ( impure ( value, 0 ) )
				emit ( stmt::EXPR, -1, value );

			return true;

		}

		case 0x1B:
		case 0x1C: {

			int32_t condition = pop ( );
			int32_t no = pop ( );
			int32_t yes = pop ( );
			const expr& shape = b->exprs [ static_cast < size_t > ( yes ) ];
			int32_t chosen = b->make ( op::TERNARY, shape.size, truth ( condition ), yes, 0, shape.bits );

			b->exprs [ static_cast < size_t > ( chosen ) ].c = no;
			b->deepen ( chosen );
			push ( chosen );

			return true;

		}

		case 0x20:
		case 0x21:
		case 0x22: {

			uint32_t index = ins.operands [ 0 ].index;

			if ( index >= locals.size ( ) )
				return false;

			int32_t var = locals [ index ];

			if ( code == 0x20 ) {

				push ( b->var_expr ( var, 0 ) );

				return true;

			}

			int32_t value = pop ( );
			const variable& shape = b->vars [ static_cast < size_t > ( var ) ];

			spill ( var );

			if ( b->exprs [ static_cast < size_t > ( value ) ].size < shape.size && !( shape.bits & FLOATING ) )
				value = b->cast ( value, shape.size, 0 );

			emit ( stmt::ASSIGN, b->var_expr ( var, 0 ), value );

			if ( code == 0x22 )
				push ( b->var_expr ( var, 0 ) );

			return true;

		}

		case 0x23:
		case 0x24: {

			uint32_t index = ins.operands [ 0 ].index;
			wasm_value shape;

			if ( index >= image->global_addresses.size ( ) || !wasm_global_class ( *image, index, shape ) )
				return false;

			int32_t place = b->make ( op::GLOBAL, shape.size, -1, -1, static_cast < int64_t > ( image->global_addresses [ index ] ), shape.bits & FLOATING );

			if ( code == 0x23 ) {

				push ( place );

				return true;

			}

			int32_t value = pop ( );

			settle ( );
			emit ( stmt::ASSIGN, place, value );

			return true;

		}

		case 0x41:
			push ( b->constant ( ins.operands [ 0 ].value, 4 ) );
			return true;

		case 0x42:
			push ( b->constant ( ins.operands [ 0 ].value, 8 ) );
			return true;

		case 0x43:
		case 0x44: {

			int32_t made = -1;

			wasm_float_constant ( code, ins.operands [ 0 ], *b, made );
			push ( made );

			return true;

		}

		case 0xD0:
			push ( b->constant ( 0, 4 ) );
			return true;

		case 0xD1: {

			int32_t value = pop ( );

			push ( b->binary ( op::EQ, value, b->constant ( 0, 4 ), 4 ) );

			return true;

		}

		case 0xD2: {

			uint64_t target = loader::wasm_function_address ( *image, ins.operands [ 0 ].index );

			push ( b->make ( op::GLOBAL, 4, -1, -1, static_cast < int64_t > ( target ), POINTER ) );

			return true;

		}

		case 0xD3: {

			int32_t right = pop ( );
			int32_t left = pop ( );

			push ( b->binary ( op::EQ, left, right, 4 ) );

			return true;

		}

		case 0xD4:
			return true;

		default:
			break;

	}

	if ( code >= 0x28 && code <= 0x3E && ins.operands [ 0 ].index )
		return generic ( ins );

	if ( code >= 0x28 && code <= 0x35 ) {

		const uint8_t sizes [ 14 ] = { 4, 8, 4, 8, 1, 1, 2, 2, 1, 1, 2, 2, 4, 4 };
		const uint8_t bits [ 14 ] = { 0, 0, FLOATING, FLOATING, SIGNED, UNSIGNED, SIGNED, UNSIGNED, SIGNED, UNSIGNED, SIGNED, UNSIGNED, SIGNED, UNSIGNED };
		const uint8_t widths [ 14 ] = { 4, 8, 4, 8, 4, 4, 4, 4, 8, 8, 8, 8, 8, 8 };
		uint32_t index = code - 0x28;
		int32_t where = address ( pop ( ), ins.operands [ 0 ] );
		int32_t loaded = b->make ( op::LOAD, sizes [ index ], where, -1, 0, bits [ index ] );

		if ( sizes [ index ] < widths [ index ] )
			loaded = b->cast ( loaded, widths [ index ], bits [ index ] );

		push ( loaded );

		return true;

	}

	if ( code >= 0x36 && code <= 0x3E ) {

		const uint8_t sizes [ 9 ] = { 4, 8, 4, 8, 1, 2, 1, 2, 4 };
		const uint8_t bits [ 9 ] = { 0, 0, FLOATING, FLOATING, 0, 0, 0, 0, 0 };
		uint32_t index = code - 0x36;
		int32_t value = pop ( );
		int32_t where = address ( pop ( ), ins.operands [ 0 ] );

		settle ( );

		if ( b->exprs [ static_cast < size_t > ( value ) ].size > sizes [ index ] && !bits [ index ] )
			value = b->cast ( value, sizes [ index ], 0 );

		emit ( stmt::STORE, b->make ( op::LOAD, sizes [ index ], where, -1, 0, bits [ index ] ), value );

		return true;

	}

	if ( numeric ( ins ) )
		return true;

	return generic ( ins );

}

bool decompiler::wasm_boolean ( const builder& b, int32_t e ) {

	if ( e < 0 )
		return false;

	const expr& item = b.exprs [ static_cast < size_t > ( e ) ];

	if ( ( item.kind >= op::EQ && item.kind <= op::LOR ) || item.kind == op::LNOT )
		return true;

	return item.kind == op::CAST && !( item.bits & FLOATING ) && wasm_boolean ( b, item.a );

}

void decompiler::wasm_tidy_conditions ( builder& b ) {

	for ( int32_t i = 0; i < b.code.count ( ) && i < b.graph.blocks.count ( ); i++ ) {

		block_code& item = b.code [ static_cast < size_t > ( i ) ];

		if ( item.end != term::SWITCH || item.selector < 0 )
			continue;

		const expr node = b.exprs [ static_cast < size_t > ( item.selector ) ];

		if ( node.kind != op::ADD || node.a < 0 || node.b < 0 || ( node.bits & FLOATING ) || b.exprs [ static_cast < size_t > ( node.b ) ].kind != op::CONST )
			continue;

		int64_t bias = truncate ( b.exprs [ static_cast < size_t > ( node.b ) ].value, node.size );
		const analysis::block& shape = b.graph.blocks [ static_cast < size_t > ( i ) ];

		if ( bias < -0x10000 || bias > 0x10000 )
			continue;

		for ( int32_t e = 0; e < shape.out_count; e++ ) {

			analysis::edge& link = b.graph.edges [ static_cast < size_t > ( shape.first_out + e ) ];

			if ( link.kind == analysis::edge_kind::CASE )
				link.value = static_cast < int32_t > ( link.value - bias );

		}

		item.selector = node.a;

	}

	for ( block_code& item : b.code ) {

		if ( item.condition < 0 )
			continue;

		const expr node = b.exprs [ static_cast < size_t > ( item.condition ) ];

		if ( ( node.kind == op::LAND || node.kind == op::LOR ) && node.a >= 0 && node.b >= 0 && b.same ( node.a, node.b ) )
			item.condition = node.a;

	}

}

void decompiler::wasm_data::gather ( int32_t pointer ) {

	for ( int32_t i = 0; i < image->global_addresses.count ( ); i++ ) {

		if ( i == pointer || i >= image->global_known.count ( ) || i >= image->global_names.count ( ) || i >= image->global_types.count ( ) || !image->global_known [ static_cast < size_t > ( i ) ] )
			continue;

		const wchar_t* name = image->global_names [ static_cast < size_t > ( i ) ].get ( );

		if ( !name [ 0 ] || ( name [ 0 ] == L'_' && name [ 1 ] == L'_' ) )
			continue;

		uint64_t at = image->global_types [ static_cast < size_t > ( i ) ];
		int64_t code = 0;
		int64_t heap = 0;

		if ( !wasm::read_typed ( image->data, image->size, at, code, heap ) || code != -0x01 || at >= image->size || image->data [ at ] != 0 )
			continue;

		values.push ( image->global_values [ static_cast < size_t > ( i ) ] );
		places.push ( image->global_addresses [ static_cast < size_t > ( i ) ] );

	}

}

int32_t decompiler::wasm_data::global_at ( int64_t value ) const {

	for ( int32_t i = 0; i < values.count ( ); i++ ) {

		if ( values [ static_cast < size_t > ( i ) ] == value )
			return i;

	}

	return -1;

}

bool decompiler::wasm_data::string_at ( int64_t value, uint64_t& place ) const {

	for ( const loader::wasm_segment& item : image->segments ) {

		if ( !item.active || value < 0 || static_cast < uint64_t > ( value ) < item.memory || static_cast < uint64_t > ( value ) >= item.memory + item.size )
			continue;

		uint64_t start = item.file + ( static_cast < uint64_t > ( value ) - item.memory );
		uint64_t end = item.file + item.size;
		int32_t length = 0;

		if ( end > image->size )
			return false;

		for ( uint64_t at = start; at < end; at++ ) {

			uint8_t c = image->data [ at ];

			if ( !c ) {

				bool opened = start == item.file || !image->data [ start - 1 ];

				if ( length < 2 || ( length < 4 && !opened ) )
					return false;

				place = start;

				return true;

			}

			if ( ( c < 0x20 || c > 0x7E ) && c != '\n' && c != '\r' && c != '\t' )
				return false;

			length++;

		}

		return false;

	}

	return false;

}

int32_t decompiler::wasm_data::value ( int32_t e ) {

	if ( e < 0 )
		return e;

	const expr item = b->exprs [ static_cast < size_t > ( e ) ];
	uint64_t place = 0;

	if ( item.kind == op::CONST && ( item.size == 4 || item.size == 8 ) && !( item.bits & FLOATING ) ) {

		int32_t found = global_at ( item.value );

		if ( found >= 0 )
			return b->make ( op::ADDRESS, item.size, b->make ( op::GLOBAL, 4, -1, -1, static_cast < int64_t > ( places [ static_cast < size_t > ( found ) ] ), 0 ), -1, 0, POINTER );

		if ( string_at ( item.value, place ) )
			return b->make ( op::TEXT, item.size, -1, -1, static_cast < int64_t > ( place ), POINTER );

	}

	return walk ( e );

}

int32_t decompiler::wasm_data::walk ( int32_t e ) {

	if ( e < 0 || e >= limit )
		return e;

	if ( done [ static_cast < size_t > ( e ) ] != -2 )
		return done [ static_cast < size_t > ( e ) ];

	expr item = b->exprs [ static_cast < size_t > ( e ) ];
	int32_t made = e;

	if ( item.kind == op::LOAD && item.a >= 0 && b->exprs [ static_cast < size_t > ( item.a ) ].kind == op::CONST && global_at ( b->exprs [ static_cast < size_t > ( item.a ) ].value ) >= 0 )
		made = b->make ( op::GLOBAL, item.size, -1, -1, static_cast < int64_t > ( places [ static_cast < size_t > ( global_at ( b->exprs [ static_cast < size_t > ( item.a ) ].value ) ) ] ), static_cast < uint8_t > ( item.bits & FLOATING ) );
	else {

		bool values_inside = item.kind == op::CALL || item.kind == op::INTRINSIC;
		int32_t a = walk ( item.a );
		int32_t right = item.kind == op::TERNARY ? value ( item.b ) : walk ( item.b );
		int32_t c = item.kind == op::TERNARY ? value ( item.c ) : walk ( item.c );
		bool changed = a != item.a || right != item.b || c != item.c;
		base::list < int32_t > list;

		for ( int32_t i = 0; i < item.arg_count; i++ ) {

			int32_t original = b->args [ static_cast < size_t > ( item.first_arg + i ) ];
			int32_t fresh = values_inside ? value ( original ) : walk ( original );

			list.push ( fresh );

			if ( fresh != original )
				changed = true;

		}

		if ( changed ) {

			item.a = a;
			item.b = right;
			item.c = c;

			if ( item.arg_count ) {

				item.first_arg = b->args.count ( );

				for ( int32_t one : list )
					b->args.push ( one );

			}

			b->exprs.push ( item );
			made = b->exprs.count ( ) - 1;
			b->deepen ( made );

		}

	}

	done [ static_cast < size_t > ( e ) ] = made;

	return made;

}

void decompiler::wasm_data::apply ( ) {

	limit = b->exprs.count ( );
	done.fill ( static_cast < size_t > ( limit ), -2 );

	for ( block_code& block : b->code ) {

		for ( int32_t s = block.first; s < block.first + block.count && s < b->statements.count ( ); s++ ) {

			statement& line = b->statements [ static_cast < size_t > ( s ) ];

			if ( line.kind == stmt::NOP || line.kind == stmt::ASM )
				continue;

			if ( line.kind == stmt::EXPR ) {

				line.right = walk ( line.right );

				continue;

			}

			if ( line.left >= 0 && line.kind == stmt::STORE ) {

				const expr target = b->exprs [ static_cast < size_t > ( line.left ) ];

				if ( target.kind == op::LOAD && target.a >= 0 && b->exprs [ static_cast < size_t > ( target.a ) ].kind == op::CONST && global_at ( b->exprs [ static_cast < size_t > ( target.a ) ].value ) >= 0 ) {

					line.kind = stmt::ASSIGN;
					line.left = walk ( line.left );

				} else if ( target.kind == op::LOAD ) {

					int32_t where = walk ( target.a );

					if ( where != target.a )
						line.left = b->make ( op::LOAD, target.size, where, -1, 0, target.bits );

				}

			} else if ( line.left >= 0 && b->exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR )
				line.left = walk ( line.left );

			line.right = value ( line.right );

		}

		block.condition = walk ( block.condition );
		block.selector = walk ( block.selector );
		block.returned = value ( block.returned );

	}

}

void decompiler::wasm_drop_handlers ( builder& b ) {

	base::list < analysis::edge > kept;
	analysis::function_graph& graph = b.graph;

	for ( int32_t i = 0; i < graph.blocks.count ( ); i++ ) {

		analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
		analysis::machine_ins last;
		bool handler = analysis::machine_decode ( *b.db, item.last, last ) && ( last.body.as_wasm.kind == wasm::role::TRY || last.body.as_wasm.kind == wasm::role::TRY_TABLE );
		int32_t first = kept.count ( );

		for ( int32_t e = 0; e < item.out_count; e++ ) {

			const analysis::edge& link = graph.edges [ static_cast < size_t > ( item.first_out + e ) ];

			if ( handler && link.kind == analysis::edge_kind::CASE )
				continue;

			kept.push ( link );

		}

		item.first_out = first;
		item.out_count = kept.count ( ) - first;

	}

	graph.edges = base::move ( kept );

}

bool decompiler::builder::lift_wasm ( ) {

	for ( int32_t i = 0; i < 64; i++ )
		family_var [ i ] = -1;

	if ( !db->file || !db->file->wasm )
		return false;

	const loader::wasm_image& image = *db->file->wasm;
	int32_t index = loader::wasm_function_at ( image, function );

	if ( index < 0 || image.functions [ static_cast < size_t > ( index ) ].start != function )
		return false;

	wasm_heights heights;

	if ( !wasm_measure ( image, static_cast < uint32_t > ( index ), heights ) )
		return false;

	if ( !analysis::build_graph ( *db, function, graph ) )
		return false;

	wasm_drop_handlers ( *this );

	if ( exprs.empty ( ) )
		constant ( 0, 4 );

	int32_t count = graph.blocks.count ( );

	if ( !count )
		return false;

	code.resize ( static_cast < size_t > ( count ) );

	wasm_lift state;

	state.b = this;
	state.image = &image;
	state.heights = &heights;

	for ( int32_t i = 0; i < heights.locals.count ( ); i++ ) {

		const wasm_value& shape = heights.locals [ static_cast < size_t > ( i ) ];
		int32_t var = state.fresh ( shape.size, shape.bits );

		if ( i < heights.params ) {

			vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
			vars [ static_cast < size_t > ( var ) ].position = i;

		}

		state.locals.push ( var );

	}

	params = heights.params;
	given_names.resize ( vars.size ( ) );

	for ( int32_t i = 0; i < state.locals.count ( ); i++ ) {

		const base::text* name = loader::wasm_group_name ( image.local_names, image.functions [ static_cast < size_t > ( index ) ].index, static_cast < uint32_t > ( i ) );

		if ( name )
			given_names [ static_cast < size_t > ( state.locals [ static_cast < size_t > ( i ) ] ) ] = *name;

	}

	returns_value = heights.results > 0;
	returns_float = returns_value && ( heights.result.bits & FLOATING );
	float_return = returns_float;

	if ( returns_value )
		return_size = heights.result.size;

	base::list < int32_t > order;
	base::list < uint8_t > seen;
	base::list < base::list < uint8_t > > entries;
	int32_t zero_first = 0;
	int32_t zero_count = 0;

	seen.fill ( static_cast < size_t > ( count ), 0 );
	entries.resize ( static_cast < size_t > ( count ) );
	order.push ( 0 );
	seen [ 0 ] = 1;

	for ( int32_t k = 0; k < order.count ( ); k++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( order [ static_cast < size_t > ( k ) ] ) ];

		for ( int32_t e = 0; e < item.out_count; e++ ) {

			int32_t to = graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to;

			if ( !seen [ static_cast < size_t > ( to ) ] ) {

				seen [ static_cast < size_t > ( to ) ] = 1;
				order.push ( to );

			}

		}

	}

	for ( const analysis::edge& link : graph.edges )
		code [ static_cast < size_t > ( link.to ) ].preds++;

	for ( int32_t block_index : order ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( block_index ) ];
		block_code& out_block = code [ static_cast < size_t > ( block_index ) ];
		base::list < wasm::instruction > list;
		base::list < x86::flow > flows;

		out_block.first = statements.count ( );
		out_block.reachable = true;
		out_block.last = item.last;
		out_block.delta_known = true;

		for ( uint64_t at = item.start; at < item.end; ) {

			analysis::machine_ins ins;

			if ( !analysis::machine_decode ( *db, at, ins ) || !ins.length )
				return false;

			list.push ( ins.body.as_wasm );
			flows.push ( ins.control );
			at += ins.length;

		}

		uint64_t first_at = item.start;

		for ( const wasm::instruction& ins : list ) {

			if ( ins.kind != wasm::role::LOCALS ) {

				first_at = ins.address;

				break;

			}

		}

		const wasm_step* opening = wasm_step_at ( heights, first_at );
		int32_t height = opening ? opening->height : 0;

		state.stack.clear ( );
		state.entry = entries [ static_cast < size_t > ( block_index ) ];
		state.block_first = statements.count ( );

		for ( int32_t k = 0; k < height; k++ )
			state.push ( -( k + 2 ) );

		if ( !block_index ) {

			state.now = function;
			zero_first = statements.count ( );

			for ( int32_t i = heights.params; i < state.locals.count ( ); i++ ) {

				int32_t var = state.locals [ static_cast < size_t > ( i ) ];
				const variable& shape = vars [ static_cast < size_t > ( var ) ];
				int32_t zero = ( shape.bits & FLOATING ) && shape.size <= 8 ? make ( op::REAL, shape.size, -1, -1, 0, FLOATING ) : constant ( 0, shape.size );

				state.emit ( stmt::ASSIGN, var_expr ( var, 0 ), zero );

			}

			zero_count = statements.count ( ) - zero_first;

		}

		for ( int32_t k = 0; k + 1 < list.count ( ); k++ ) {

			if ( !state.step ( list [ static_cast < size_t > ( k ) ] ) )
				return false;

		}

		const wasm::instruction& last = list.back ( );
		x86::flow control = flows.back ( );
		const wasm_step* info = wasm_step_at ( heights, last.address );
		int32_t taken = -1;
		int32_t other = -1;

		state.now = last.address;

		for ( int32_t e = 0; e < item.out_count; e++ ) {

			const analysis::edge& link = graph.edges [ static_cast < size_t > ( item.first_out + e ) ];

			if ( link.kind == analysis::edge_kind::NOT_TAKEN || link.kind == analysis::edge_kind::FALL )
				other = link.to;
			else if ( taken < 0 )
				taken = link.to;

		}

		bool structured = last.kind == wasm::role::TRY || last.kind == wasm::role::TRY_TABLE;

		if ( structured || control == x86::flow::NONE || control == x86::flow::CALL ) {

			if ( !state.step ( last ) )
				return false;

			state.flush ( );
			out_block.end = item.out_count ? term::FALL : term::STOP;
			out_block.taken = other >= 0 ? other : taken;

		} else if ( control == x86::flow::BRANCH ) {

			int32_t condition = -1;
			int32_t arity = info ? info->arity : 0;
			int32_t base_slot = info ? info->base : -1;

			if ( last.kind == wasm::role::IF ) {

				int32_t value = state.pop ( );

				state.flush ( );
				condition = negate ( state.truth ( value ) );

			} else if ( last.opcode == 0x0D ) {

				int32_t value = state.pop ( );

				state.flush ( );
				state.copy ( base_slot, arity );
				condition = state.truth ( value );

			} else if ( last.opcode == 0xD5 || last.opcode == 0xD6 ) {

				int32_t value = state.pop ( );
				int32_t nothing = make ( op::CONST, 4, -1, -1, 0, POINTER );

				state.push ( value );
				state.flush ( );
				condition = binary ( last.opcode == 0xD5 ? op::EQ : op::NE, state.read ( state.stack.count ( ) - 1 ), nothing, 4 );

				if ( last.opcode == 0xD5 && state.stack.count ( ) > 0 ) {

					int32_t top = state.stack.back ( );

					state.stack.pop ( );
					state.copy ( base_slot, arity );
					state.stack.push ( top );

				} else
					state.copy ( base_slot, arity );

			} else {

				state.flush ( );

				int32_t subject = state.stack.empty ( ) ? constant ( 0, 4 ) : state.read ( state.stack.count ( ) - 1 );
				int32_t list_args [ 2 ] = { subject, constant ( last.operands [ 2 ].value, 4 ) };

				condition = state.intrinsic ( wasm_intrinsic_id ( 0xFB0014 ), 1, 0, list_args, 2 );

				if ( last.opcode == 0xFB0019 )
					condition = negate ( condition );

				state.copy ( base_slot, arity );

			}

			out_block.end = term::BRANCH;
			out_block.condition = condition;
			out_block.taken = taken;
			out_block.other = other;

			if ( taken < 0 || other < 0 ) {

				out_block.end = term::FALL;
				out_block.taken = taken < 0 ? other : taken;
				out_block.condition = -1;

			}

		} else if ( control == x86::flow::JUMP && last.kind == wasm::role::TAIL ) {

			int32_t pops = info ? info->arity : 0;

			out_block.end = term::TAIL;
			out_block.returned = state.call ( last, -1, pops );

		} else if ( control == x86::flow::JUMP && last.kind == wasm::role::BREAK_TABLE ) {

			int32_t selector = state.pop ( );
			int32_t distinct = -1;
			bool clash = false;

			state.flush ( );

			if ( info ) {

				for ( int32_t k = 0; k < info->target_count; k++ ) {

					int32_t base_slot = heights.bases [ static_cast < size_t > ( info->first_target + k ) ];

					if ( base_slot < 0 || base_slot == state.stack.count ( ) - info->arity )
						continue;

					if ( distinct >= 0 && distinct != base_slot )
						clash = true;

					distinct = base_slot;

				}

				if ( distinct >= 0 )
					state.copy ( distinct, info->arity );

			}

			state.rough = state.rough || clash;
			out_block.end = item.out_count ? term::SWITCH : term::STOP;
			out_block.selector = selector;

		} else if ( control == x86::flow::JUMP ) {

			state.flush ( );

			if ( last.kind == wasm::role::BREAK && info )
				state.copy ( info->base, info->arity );

			out_block.end = item.out_count ? term::FALL : term::STOP;
			out_block.taken = taken >= 0 ? taken : other;

		} else if ( control == x86::flow::RETURN ) {

			if ( returns_value && !state.stack.empty ( ) ) {

				int32_t value = state.pop ( );

				if ( exprs [ static_cast < size_t > ( value ) ].size < return_size && !returns_float )
					value = cast ( value, return_size, 0 );

				out_block.returned = value;

			}

			out_block.end = term::RETURN;

		} else {

			if ( last.opcode == 0x08 || last.opcode == 0x09 || last.opcode == 0x0A ) {

				int32_t pops = info ? info->arity : 0;
				int32_t list_args [ 16 ];
				int32_t taken_args = pops > 15 ? 15 : pops;

				for ( int32_t k = taken_args - 1; k >= 0; k-- )
					list_args [ k + 1 ] = state.pop ( );

				list_args [ 0 ] = constant ( last.count ? last.operands [ 0 ].index : 0, 4 );
				state.settle ( );
				state.emit ( stmt::EXPR, -1, state.intrinsic ( wasm_intrinsic_id ( last.opcode ), 4, 0, list_args, taken_args + 1 ) );

			}

			out_block.end = term::STOP;

		}

		base::list < uint8_t > classes;

		for ( int32_t k = 0; k < state.stack.count ( ); k++ )
			classes.push ( static_cast < uint8_t > ( state.class_of ( state.stack [ static_cast < size_t > ( k ) ] ) ) );

		for ( int32_t e = 0; e < item.out_count; e++ ) {

			int32_t to = graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to;
			base::list < uint8_t >& target = entries [ static_cast < size_t > ( to ) ];

			if ( !target.empty ( ) )
				continue;

			const wasm_step* landing = wasm_step_at ( heights, graph.blocks [ static_cast < size_t > ( to ) ].start );
			int32_t wanted = landing ? landing->height : 0;

			for ( int32_t k = 0; k < wanted; k++ )
				target.push ( k < classes.count ( ) ? classes [ static_cast < size_t > ( k ) ] : 0 );

		}

		out_block.count = statements.count ( ) - out_block.first;

	}

	if ( !returns_value ) {

		for ( block_code& item : code ) {

			if ( item.end != term::RETURN )
				continue;

			item.returned = -1;

			if ( item.reachable )
				bare_return = true;

		}

	}

	wasm_rough = state.rough;

	wasm_drop_zeroes ( *this, zero_first, zero_count );
	wasm_shadow_frame ( *this, image );

	wasm_data data;

	data.b = this;
	data.image = &image;
	data.gather ( wasm_stack_global ( image ) );
	data.apply ( );
	prune ( );
	split_webs ( );
	fold_constants ( );
	inline_temps ( );
	prune ( );
	fold_constant_trees ( *this );
	merge_conditions ( );
	wasm_tidy_conditions ( *this );

	return true;

}