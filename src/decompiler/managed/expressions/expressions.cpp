#include "decompiler/managed/expressions/expressions.h"
#include "decompiler/managed/types/types.h"

decompiler::managed::sig_type decompiler::managed::node_type ( const method_state& state, int32_t index ) {

	if ( index < 0 )
		return sig_type ( );

	return state.nodes [ static_cast < size_t > ( index ) ].type;

}

decompiler::managed::value_kind decompiler::managed::node_value ( const method_state& state, int32_t index ) {

	return node_type ( state, index ).kind;

}

int32_t decompiler::managed::make_load ( method_state& state, node_kind kind, int64_t index ) {

	if ( kind == node_kind::ARG && state.has_this && index == 0 ) {

		int32_t made = add_node ( state, node_kind::SELF );
		il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

		if ( state.owner >= 0 ) {

			item.type.token = 0x02000000u | static_cast < uint32_t > ( state.owner + 1 );
			item.type.kind = named_kind ( *state.source, item.type.token, false );

		} else
			item.type.kind = value_kind::CLASS;

		return made;

	}

	int32_t made = add_node ( state, kind );
	il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

	item.value = index;

	if ( kind == node_kind::LOCAL && index >= 0 && index < state.locals.count ( ) )
		item.type = state.locals [ static_cast < size_t > ( index ) ];
	else if ( kind == node_kind::ARG ) {

		int64_t param = index - ( state.has_this ? 1 : 0 );

		if ( param >= 0 && param < state.params.count ( ) )
			item.type = state.params [ static_cast < size_t > ( param ) ];

	} else if ( kind == node_kind::SLOT && index >= 0 && index < state.slots.count ( ) )
		item.type = state.slots [ static_cast < size_t > ( index ) ];
	else if ( kind == node_kind::TEMP && index >= 0 && index < state.temps.count ( ) )
		item.type = state.temps [ static_cast < size_t > ( index ) ];

	return made;

}

int32_t decompiler::managed::make_unary ( method_state& state, op_kind op, int32_t a ) {

	const il_node& inner = state.nodes [ static_cast < size_t > ( a ) ];

	if ( op == op_kind::NEG && ( inner.kind == node_kind::INT || inner.kind == node_kind::LONG ) )
		return add_constant ( state, -inner.value, inner.type.kind );

	int32_t made = add_node ( state, node_kind::UNARY );
	il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

	item.op = op;
	item.a = a;
	item.type = state.nodes [ static_cast < size_t > ( a ) ].type;

	if ( item.type.kind != value_kind::INT64 && item.type.kind != value_kind::UINT64 && item.type.kind != value_kind::FLOAT32 && item.type.kind != value_kind::FLOAT64 && item.type.kind != value_kind::NATIVE && item.type.kind != value_kind::VALUE )
		item.type = kind_type ( value_kind::INT32 );

	return made;

}

decompiler::managed::value_kind decompiler::managed::unsigned_twin ( value_kind kind ) {

	switch ( kind ) {

		case value_kind::INT8:
			return value_kind::UINT8;

		case value_kind::INT16:
			return value_kind::UINT16;

		case value_kind::INT32:
			return value_kind::UINT32;

		case value_kind::INT64:
			return value_kind::UINT64;

		case value_kind::NATIVE:
			return value_kind::UNATIVE;

		default:
			return kind;

	}

}

decompiler::managed::value_kind decompiler::managed::convert_source ( const method_state& state, const il_node& item ) {

	value_kind kind = node_value ( state, item.a );

	return ( item.flags & node_unsigned ) ? unsigned_twin ( kind ) : kind;

}

int32_t decompiler::managed::as_unsigned ( method_state& state, int32_t value ) {

	value_kind kind = node_value ( state, value );
	value_kind twin = unsigned_twin ( kind );

	if ( twin == kind )
		return value;

	const il_node& item = state.nodes [ static_cast < size_t > ( value ) ];

	if ( item.kind == node_kind::INT && item.value >= 0 )
		return add_constant ( state, item.value, twin );

	if ( item.kind == node_kind::LONG && item.value >= 0 )
		return add_constant ( state, item.value, twin );

	int32_t made = add_node ( state, node_kind::CONVERT );

	state.nodes [ static_cast < size_t > ( made ) ].a = value;
	state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( twin );

	return made;

}

int32_t decompiler::managed::make_binary ( method_state& state, op_kind op, int32_t a, int32_t b, bool unsigned_op ) {

	if ( unsigned_op && ( op == op_kind::DIV || op == op_kind::REM || op == op_kind::SHR ) ) {

		a = as_unsigned ( state, a );

		if ( op != op_kind::SHR )
			b = as_unsigned ( state, b );

	}

	value_kind left = node_value ( state, a );
	value_kind right = node_value ( state, b );
	value_kind result = value_kind::INT32;

	if ( left == value_kind::BOOL && right == value_kind::BOOL && ( op == op_kind::AND || op == op_kind::OR || op == op_kind::XOR ) )
		result = value_kind::BOOL;
	else if ( left == value_kind::BOOL && ( op == op_kind::AND || op == op_kind::OR || op == op_kind::XOR ) && state.nodes [ static_cast < size_t > ( b ) ].kind == node_kind::INT ) {

		b = coerce ( state, b, kind_type ( value_kind::BOOL ) );
		result = value_kind::BOOL;

	} else if ( op == op_kind::SHL || op == op_kind::SHR )
		result = left == value_kind::INT64 || left == value_kind::UINT64 || left == value_kind::UINT32 || left == value_kind::NATIVE ? left : value_kind::INT32;
	else if ( left == value_kind::FLOAT64 || right == value_kind::FLOAT64 )
		result = value_kind::FLOAT64;
	else if ( left == value_kind::FLOAT32 || right == value_kind::FLOAT32 )
		result = value_kind::FLOAT32;
	else if ( left == value_kind::UINT64 || right == value_kind::UINT64 )
		result = value_kind::UINT64;
	else if ( left == value_kind::INT64 || right == value_kind::INT64 )
		result = value_kind::INT64;
	else if ( left == value_kind::NATIVE || right == value_kind::NATIVE || left == value_kind::POINTER || right == value_kind::POINTER )
		result = left == value_kind::POINTER || right == value_kind::POINTER ? value_kind::POINTER : value_kind::NATIVE;
	else if ( left == value_kind::UINT32 || right == value_kind::UINT32 )
		result = value_kind::UINT32;

	int32_t made = add_node ( state, node_kind::BINARY );
	il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

	item.op = op;
	item.a = a;
	item.b = b;
	item.flags = unsigned_op ? node_unsigned : 0;

	if ( result == value_kind::POINTER )
		item.type = node_value ( state, a ) == value_kind::POINTER ? node_type ( state, a ) : node_type ( state, b );
	else
		item.type = kind_type ( result );

	return made;

}

decompiler::managed::op_kind decompiler::managed::flipped ( op_kind op ) {

	switch ( op ) {

		case op_kind::EQ:
			return op_kind::NE;

		case op_kind::NE:
			return op_kind::EQ;

		case op_kind::LT:
			return op_kind::GE;

		case op_kind::GE:
			return op_kind::LT;

		case op_kind::GT:
			return op_kind::LE;

		case op_kind::LE:
			return op_kind::GT;

		default:
			return op;

	}

}

decompiler::managed::op_kind decompiler::managed::swapped ( op_kind op ) {

	switch ( op ) {

		case op_kind::LT:
			return op_kind::GT;

		case op_kind::GT:
			return op_kind::LT;

		case op_kind::LE:
			return op_kind::GE;

		case op_kind::GE:
			return op_kind::LE;

		default:
			return op;

	}

}

int32_t decompiler::managed::make_compare ( method_state& state, op_kind op, int32_t a, int32_t b, bool unsigned_op ) {

	const il_node& left = state.nodes [ static_cast < size_t > ( a ) ];
	const il_node& right = state.nodes [ static_cast < size_t > ( b ) ];

	if ( left.kind == node_kind::NULL_REF && right.kind != node_kind::NULL_REF ) {

		int32_t hold = a;

		a = b;
		b = hold;
		op = swapped ( op );

		return make_compare ( state, op, a, b, unsigned_op );

	}

	if ( right.kind == node_kind::NULL_REF ) {

		if ( op == op_kind::GT || op == op_kind::LT )
			op = op_kind::NE;
		else if ( op == op_kind::LE || op == op_kind::GE )
			op = op_kind::EQ;

		if ( left.kind == node_kind::AS ) {

			int32_t test = add_node ( state, node_kind::IS );
			il_node& item = state.nodes [ static_cast < size_t > ( test ) ];

			item.a = state.nodes [ static_cast < size_t > ( a ) ].a;
			item.token = state.nodes [ static_cast < size_t > ( a ) ].token;
			item.type = kind_type ( value_kind::BOOL );

			return op == op_kind::NE ? test : negate ( state, test );

		}

	}

	value_kind lk = left.type.kind;
	value_kind rk = right.type.kind;

	if ( unsigned_op && op != op_kind::EQ && op != op_kind::NE && ( is_integer ( lk ) || lk == value_kind::NATIVE ) && ( is_integer ( rk ) || rk == value_kind::NATIVE ) && ( unsigned_twin ( lk ) != lk || unsigned_twin ( rk ) != rk ) && !enum_type ( state, left.type ) && !enum_type ( state, right.type ) ) {

		a = as_unsigned ( state, a );
		b = as_unsigned ( state, b );

		return make_compare ( state, op, a, b, false );

	}

	if ( lk == value_kind::BOOL && right.kind == node_kind::INT )
		b = coerce ( state, b, kind_type ( value_kind::BOOL ) );
	else if ( rk == value_kind::BOOL && left.kind == node_kind::INT )
		a = coerce ( state, a, kind_type ( value_kind::BOOL ) );
	else if ( lk == value_kind::CHAR && right.kind == node_kind::INT )
		b = coerce ( state, b, kind_type ( value_kind::CHAR ) );
	else if ( rk == value_kind::CHAR && left.kind == node_kind::INT )
		a = coerce ( state, a, kind_type ( value_kind::CHAR ) );
	else if ( right.kind == node_kind::INT && enum_type ( state, left.type ) )
		b = coerce ( state, b, left.type );

	const il_node& fixed_left = state.nodes [ static_cast < size_t > ( a ) ];
	const il_node& fixed_right = state.nodes [ static_cast < size_t > ( b ) ];

	if ( fixed_left.type.kind == value_kind::BOOL && fixed_right.kind == node_kind::BOOL && !fixed_right.value && ( op == op_kind::GT || op == op_kind::LE ) )
		return op == op_kind::GT ? a : negate ( state, a );

	if ( fixed_left.type.kind == value_kind::BOOL && fixed_right.kind == node_kind::BOOL && ( op == op_kind::EQ || op == op_kind::NE ) ) {

		bool positive = ( fixed_right.value != 0 ) == ( op == op_kind::EQ );

		return positive ? a : negate ( state, a );

	}

	int32_t made = add_node ( state, node_kind::COMPARE );
	il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

	item.op = op;
	item.a = a;
	item.b = b;
	item.flags = unsigned_op ? node_unsigned : 0;
	item.type = kind_type ( value_kind::BOOL );

	return made;

}

int32_t decompiler::managed::make_truth ( method_state& state, int32_t a ) {

	const il_node item = state.nodes [ static_cast < size_t > ( a ) ];
	value_kind kind = item.type.kind;

	if ( item.kind == node_kind::AS ) {

		int32_t test = add_node ( state, node_kind::IS );
		il_node& made = state.nodes [ static_cast < size_t > ( test ) ];

		made.a = state.nodes [ static_cast < size_t > ( a ) ].a;
		made.token = state.nodes [ static_cast < size_t > ( a ) ].token;
		made.type = kind_type ( value_kind::BOOL );

		return test;

	}

	if ( kind == value_kind::BOOL || kind == value_kind::UNKNOWN || kind == value_kind::GENERIC )
		return a;

	if ( item.kind == node_kind::INT )
		return add_constant ( state, item.value != 0, value_kind::BOOL );

	if ( is_reference ( kind ) || kind == value_kind::POINTER || kind == value_kind::BYREF ) {

		int32_t empty = add_node ( state, node_kind::NULL_REF );

		state.nodes [ static_cast < size_t > ( empty ) ].type = kind_type ( value_kind::NULL_VALUE );

		return make_compare ( state, op_kind::NE, a, empty, false );

	}

	if ( kind == value_kind::FLOAT64 || kind == value_kind::FLOAT32 ) {

		int32_t zero = add_node ( state, kind == value_kind::FLOAT64 ? node_kind::REAL : node_kind::FLOAT );

		state.nodes [ static_cast < size_t > ( zero ) ].type = kind_type ( kind );

		return make_compare ( state, op_kind::NE, a, zero, false );

	}

	int32_t zero = add_constant ( state, 0, is_integer ( kind ) ? kind : value_kind::INT32 );

	if ( enum_type ( state, item.type ) )
		zero = coerce ( state, zero, item.type );

	return make_compare ( state, op_kind::NE, a, zero, false );

}

bool decompiler::managed::negatable ( const method_state& state, int32_t a, int32_t depth ) {

	if ( a < 0 || depth > 16 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( a ) ];

	switch ( item.kind ) {

		case node_kind::COMPARE:
		case node_kind::LOGIC_NOT:
		case node_kind::BOOL:
			return true;

		case node_kind::AND_ALSO:
		case node_kind::OR_ELSE:
			return negatable ( state, item.a, depth + 1 ) && negatable ( state, item.b, depth + 1 );

		default:
			return false;

	}

}

int32_t decompiler::managed::negate ( method_state& state, int32_t a ) {

	il_node item = state.nodes [ static_cast < size_t > ( a ) ];

	if ( item.kind == node_kind::LOGIC_NOT )
		return item.a;

	if ( item.kind == node_kind::BOOL )
		return add_constant ( state, item.value ? 0 : 1, value_kind::BOOL );

	if ( item.kind == node_kind::COMPARE ) {

		int32_t made = add_node ( state, node_kind::COMPARE );

		state.nodes [ static_cast < size_t > ( made ) ] = item;
		state.nodes [ static_cast < size_t > ( made ) ].op = flipped ( item.op );

		return made;

	}

	if ( ( item.kind == node_kind::AND_ALSO || item.kind == node_kind::OR_ELSE ) && negatable ( state, a, 0 ) )
		return make_logic ( state, item.kind == node_kind::OR_ELSE, negate ( state, item.a ), negate ( state, item.b ) );

	int32_t made = add_node ( state, node_kind::LOGIC_NOT );

	state.nodes [ static_cast < size_t > ( made ) ].a = a;
	state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( value_kind::BOOL );

	return made;

}

int32_t decompiler::managed::make_logic ( method_state& state, bool both, int32_t a, int32_t b ) {

	int32_t made = add_node ( state, both ? node_kind::AND_ALSO : node_kind::OR_ELSE );
	il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

	item.a = a;
	item.b = b;
	item.type = kind_type ( value_kind::BOOL );

	return made;

}

int32_t decompiler::managed::make_ternary ( method_state& state, int32_t condition, int32_t yes, int32_t no ) {

	value_kind yes_kind = node_value ( state, yes );
	value_kind no_kind = node_value ( state, no );

	if ( yes_kind == value_kind::BOOL && state.nodes [ static_cast < size_t > ( no ) ].kind == node_kind::INT )
		no = coerce ( state, no, kind_type ( value_kind::BOOL ) );
	else if ( no_kind == value_kind::BOOL && state.nodes [ static_cast < size_t > ( yes ) ].kind == node_kind::INT )
		yes = coerce ( state, yes, kind_type ( value_kind::BOOL ) );

	const il_node& left = state.nodes [ static_cast < size_t > ( yes ) ];
	const il_node& right = state.nodes [ static_cast < size_t > ( no ) ];

	if ( left.kind == node_kind::BOOL && right.kind == node_kind::BOOL ) {

		if ( left.value && !right.value )
			return condition;

		if ( !left.value && right.value )
			return negate ( state, condition );

	}

	if ( right.kind == node_kind::BOOL && left.type.kind == value_kind::BOOL )
		return right.value ? make_logic ( state, false, negate ( state, condition ), yes ) : make_logic ( state, true, condition, yes );

	if ( left.kind == node_kind::BOOL && right.type.kind == value_kind::BOOL )
		return left.value ? make_logic ( state, false, condition, no ) : make_logic ( state, true, negate ( state, condition ), no );

	int32_t made = add_node ( state, node_kind::TERNARY );
	il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

	item.a = condition;
	item.b = yes;
	item.c = no;
	item.type = state.nodes [ static_cast < size_t > ( yes ) ].kind == node_kind::NULL_REF ? state.nodes [ static_cast < size_t > ( no ) ].type : state.nodes [ static_cast < size_t > ( yes ) ].type;

	return made;

}

bool decompiler::managed::enum_type ( const method_state& state, const sig_type& type ) {

	if ( type.kind != value_kind::VALUE )
		return false;

	uint32_t token = type.token;

	if ( type.at && type.at + 1 < type.end && *type.at == 0x11 ) {

		const uint8_t* at = type.at + 1;
		bool ok = true;

		token = coded_type ( loader::clr::compressed ( at, type.end, ok ) );

		if ( !ok )
			return false;

	}

	if ( ( token >> 24 ) != 0x02 )
		return false;

	uint32_t row = token & 0xFFFFFF;

	if ( !row || row > static_cast < uint32_t > ( state.source->types.count ( ) ) )
		return false;

	uint32_t extends = coded_type ( state.source->types [ row - 1 ].extends );

	return extends && type_is ( *state.source, extends, "System", "Enum" );

}

int32_t decompiler::managed::coerce ( method_state& state, int32_t index, const sig_type& type ) {

	if ( index < 0 )
		return index;

	il_node item = state.nodes [ static_cast < size_t > ( index ) ];

	if ( item.kind == node_kind::TERNARY ) {

		int32_t yes = coerce ( state, item.b, type );
		int32_t no = coerce ( state, item.c, type );

		if ( yes == item.b && no == item.c )
			return index;

		return make_ternary ( state, item.a, yes, no );

	}

	if ( item.kind == node_kind::LONG && ( type.kind == value_kind::UINT64 || type.kind == value_kind::INT64 ) && type.kind != item.type.kind )
		return add_constant ( state, item.value, type.kind );

	if ( item.kind != node_kind::INT )
		return index;

	if ( type.kind == value_kind::BOOL )
		return add_constant ( state, item.value != 0, value_kind::BOOL );

	if ( type.kind == value_kind::CHAR )
		return add_constant ( state, item.value & 0xFFFF, value_kind::CHAR );

	if ( enum_type ( state, type ) ) {

		int32_t made = add_node ( state, node_kind::CAST );

		state.nodes [ static_cast < size_t > ( made ) ].a = index;
		state.nodes [ static_cast < size_t > ( made ) ].type = type;

		return made;

	}

	if ( type.kind == value_kind::INT64 || type.kind == value_kind::UINT64 )
		return add_constant ( state, item.value, type.kind );

	if ( is_integer ( type.kind ) && type.kind != item.type.kind ) {

		int32_t made = add_constant ( state, item.value, type.kind );

		return made;

	}

	return index;

}

bool decompiler::managed::implicit_widening ( value_kind from, value_kind to ) {

	if ( from == to )
		return true;

	switch ( from ) {

		case value_kind::INT8:
			return to == value_kind::INT16 || to == value_kind::INT32 || to == value_kind::INT64 || to == value_kind::FLOAT32 || to == value_kind::FLOAT64;

		case value_kind::UINT8:
			return to == value_kind::INT16 || to == value_kind::UINT16 || to == value_kind::INT32 || to == value_kind::UINT32 || to == value_kind::INT64 || to == value_kind::UINT64 || to == value_kind::FLOAT32 || to == value_kind::FLOAT64;

		case value_kind::INT16:
			return to == value_kind::INT32 || to == value_kind::INT64 || to == value_kind::FLOAT32 || to == value_kind::FLOAT64;

		case value_kind::UINT16:
		case value_kind::CHAR:
			return to == value_kind::INT32 || to == value_kind::UINT32 || to == value_kind::INT64 || to == value_kind::UINT64 || to == value_kind::FLOAT32 || to == value_kind::FLOAT64;

		case value_kind::INT32:
			return to == value_kind::INT64 || to == value_kind::FLOAT32 || to == value_kind::FLOAT64;

		case value_kind::UINT32:
			return to == value_kind::INT64 || to == value_kind::UINT64 || to == value_kind::FLOAT32 || to == value_kind::FLOAT64;

		case value_kind::INT64:
		case value_kind::UINT64:
			return to == value_kind::FLOAT32 || to == value_kind::FLOAT64;

		case value_kind::FLOAT32:
			return to == value_kind::FLOAT64;

		default:
			return false;

	}

}

int32_t decompiler::managed::make_convert ( method_state& state, int32_t a, value_kind target, bool unsigned_source, bool checked ) {

	const il_node& inner = state.nodes [ static_cast < size_t > ( a ) ];

	if ( inner.kind == node_kind::INT || inner.kind == node_kind::LONG || inner.kind == node_kind::CHAR ) {

		int64_t value = inner.value;

		if ( unsigned_source && inner.kind != node_kind::LONG )
			value = static_cast < int64_t > ( static_cast < uint32_t > ( value ) );

		switch ( target ) {

			case value_kind::INT64:
			case value_kind::UINT64:
				return add_constant ( state, target == value_kind::UINT64 && inner.kind != node_kind::LONG && !unsigned_source && value < 0 ? static_cast < int64_t > ( static_cast < uint32_t > ( value ) ) : value, target );

			case value_kind::INT32:
				return add_constant ( state, static_cast < int32_t > ( value ), value_kind::INT32 );

			case value_kind::UINT32:
				return add_constant ( state, static_cast < uint32_t > ( value ), value_kind::UINT32 );

			case value_kind::INT8:
				return add_constant ( state, static_cast < int8_t > ( value ), value_kind::INT8 );

			case value_kind::UINT8:
				return add_constant ( state, static_cast < uint8_t > ( value ), value_kind::UINT8 );

			case value_kind::INT16:
				return add_constant ( state, static_cast < int16_t > ( value ), value_kind::INT16 );

			case value_kind::UINT16:
				return add_constant ( state, static_cast < uint16_t > ( value ), value_kind::UINT16 );

			case value_kind::FLOAT64:
			case value_kind::FLOAT32: {

				int32_t made = add_node ( state, target == value_kind::FLOAT64 ? node_kind::REAL : node_kind::FLOAT );

				state.nodes [ static_cast < size_t > ( made ) ].real = static_cast < double > ( value );
				state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( target );

				return made;

			}

			default:
				break;

		}

	}

	int32_t made = add_node ( state, node_kind::CONVERT );
	il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

	item.a = a;
	item.type = kind_type ( target );
	item.flags = static_cast < uint8_t > ( ( unsigned_source ? node_unsigned : 0 ) | ( checked ? node_checked : 0 ) );

	return made;

}
