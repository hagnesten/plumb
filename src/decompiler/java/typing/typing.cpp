#include "decompiler/java/typing/typing.h"
#include "decompiler/java/types/types.h"
#include "decompiler/java/simplify/simplify.h"

decompiler::java::java_type decompiler::java::node_type ( const method_state& state, int32_t tree ) {

	if ( tree < 0 )
		return java_type ( );

	const node& item = node_at ( state, tree );

	if ( item.kind == node_kind::STORAGE && item.variable >= 0 && item.variable < state.variables.count ( ) ) {

		const java_type& type = state.variables [ static_cast < size_t > ( item.variable ) ].type;

		if ( type.kind != type_kind::UNKNOWN || type.dims )
			return type;

	}

	if ( item.kind == node_kind::ELEMENT && ( item.type.kind == type_kind::UNKNOWN || is_object_class ( state, item.type ) ) ) {

		java_type array = node_type ( state, item.a );

		if ( array.dims )
			return element_type ( array );

	}

	return item.type;

}

decompiler::java::java_type decompiler::java::target_type ( const method_state& state, int32_t target ) {

	if ( target < 0 )
		return java_type ( );

	const node& item = node_at ( state, target );

	if ( item.kind == node_kind::ELEMENT ) {

		java_type array = node_type ( state, item.a );

		if ( array.dims )
			return element_type ( array );

	}

	return node_type ( state, target );

}

void decompiler::java::fit_value ( method_state& state, int32_t tree, const java_type& expected, type_hints& hints ) {

	if ( tree < 0 || ( expected.kind == type_kind::UNKNOWN && !expected.dims ) )
		return;

	node& item = node_at ( state, tree );

	switch ( item.kind ) {

		case node_kind::STORAGE: {

			if ( !hints.collect || item.variable < 0 || item.variable >= state.variables.count ( ) )
				return;

			const variable_info& owner = state.variables [ static_cast < size_t > ( item.variable ) ];

			if ( owner.typed )
				return;

			java_type& hint = hints.hints [ static_cast < size_t > ( item.variable ) ];

			hint = merge_type ( state, hint, expected );
			hints.seen [ static_cast < size_t > ( item.variable ) ] = 1;

			return;

		}

		case node_kind::INT: {

			if ( expected.dims || expected.kind == type_kind::OBJECT ) {

				if ( item.value == 0 ) {

					item.kind = node_kind::NULL_REF;
					item.type = expected;

				}

				return;

			}

			switch ( expected.kind ) {

				case type_kind::BOOLEAN:
				case type_kind::CHAR:
				case type_kind::BYTE:
				case type_kind::SHORT:
				case type_kind::INT:
					item.type = expected;
					return;

				case type_kind::FLOAT:

					if ( item.flags & node_raw ) {

						item.kind = node_kind::FLOAT;
						item.real = static_cast < double > ( __builtin_bit_cast ( float, static_cast < uint32_t > ( item.value ) ) );
						item.type = expected;

					}

					return;

				case type_kind::LONG:

					if ( item.flags & node_raw ) {

						item.kind = node_kind::LONG;
						item.type = expected;

					}

					return;

				case type_kind::DOUBLE:

					if ( item.flags & node_raw ) {

						item.kind = node_kind::DOUBLE;
						item.real = __builtin_bit_cast ( double, static_cast < uint64_t > ( item.value ) << 32 >> 32 );
						item.type = expected;

					}

					return;

				default:
					return;

			}

		}

		case node_kind::LONG:

			if ( ( item.flags & node_raw ) && expected.kind == type_kind::DOUBLE && !expected.dims ) {

				item.kind = node_kind::DOUBLE;
				item.real = __builtin_bit_cast ( double, static_cast < uint64_t > ( item.value ) );
				item.type = expected;

			}

			return;

		case node_kind::TERNARY: {

			int32_t yes = item.b;
			int32_t no = item.c;
			int32_t condition = item.a;

			if ( node_at ( state, tree ).type.kind == type_kind::UNKNOWN || node_at ( state, tree ).type.kind == type_kind::INT )
				node_at ( state, tree ).type = expected;

			fit_value ( state, yes, expected, hints );
			fit_value ( state, no, expected, hints );

			if ( expected.kind == type_kind::BOOLEAN && !expected.dims && node_at ( state, yes ).kind == node_kind::INT && node_at ( state, no ).kind == node_kind::INT ) {

				int64_t a = node_at ( state, yes ).value;
				int64_t b = node_at ( state, no ).value;

				if ( a == 1 && b == 0 )
					node_at ( state, tree ) = node_at ( state, condition );
				else if ( a == 0 && b == 1 ) {

					int32_t flipped = negate ( state, condition );

					node_at ( state, tree ) = node_at ( state, flipped );

				}

			}

			return;

		}

		default:
			return;

	}

}

void decompiler::java::simplify_compare ( method_state& state, int32_t tree ) {

	node item = node_at ( state, tree );

	if ( item.kind != node_kind::BINARY || ( item.op != op_kind::EQ && item.op != op_kind::NE ) )
		return;

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t value = side == 0 ? item.a : item.b;
		int32_t constant = side == 0 ? item.b : item.a;
		java_type type = node_type ( state, value );

		if ( constant < 0 || value < 0 || node_at ( state, constant ).kind != node_kind::INT )
			continue;

		int64_t number = node_at ( state, constant ).value;

		if ( is_reference ( type ) && number == 0 ) {

			node_at ( state, constant ).kind = node_kind::NULL_REF;
			node_at ( state, constant ).type = type;

			return;

		}

		bool boolean = ( type.kind == type_kind::BOOLEAN && !type.dims ) || is_boolean_node ( state, value );

		if ( !boolean || ( number != 0 && number != 1 ) )
			continue;

		bool positive = ( item.op == op_kind::NE ) == ( number == 0 );

		if ( positive )
			node_at ( state, tree ) = node_at ( state, value );
		else {

			int32_t flipped = negate ( state, value );

			node_at ( state, tree ) = node_at ( state, flipped );

		}

		return;

	}

}

void decompiler::java::walk_types ( method_state& state, int32_t tree, type_hints& hints ) {

	if ( tree < 0 )
		return;

	if ( node_at ( state, tree ).kind == node_kind::BINARY && is_comparison ( node_at ( state, tree ).op ) ) {

		node& compare = node_at ( state, tree );

		if ( compare.a >= 0 && compare.b >= 0 && node_at ( state, compare.a ).kind == node_kind::COMPARE && node_at ( state, compare.b ).kind == node_kind::INT && node_at ( state, compare.b ).value == 0 ) {

			int32_t left = node_at ( state, compare.a ).a;
			int32_t right = node_at ( state, compare.a ).b;

			compare.a = left;
			compare.b = right;

		}

	}

	if ( node_at ( state, tree ).kind == node_kind::BINARY )
		simplify_compare ( state, tree );

	node item = node_at ( state, tree );
	java_type boolean = kind_type ( type_kind::BOOLEAN );
	java_type integer = kind_type ( type_kind::INT );

	auto owner_type = [ & ] ( ) {

		java_type made;

		if ( item.member.owner >= 0 ) {

			made.kind = type_kind::OBJECT;
			made.name = item.member.owner;

		}

		return made;

	};

	switch ( item.kind ) {

		case node_kind::CALL:
		case node_kind::NEW_OBJECT:
		case node_kind::LAMBDA:
		case node_kind::METHOD_REFERENCE:
		case node_kind::DYNAMIC: {

			if ( item.a >= 0 ) {

				if ( item.kind == node_kind::CALL )
					fit_value ( state, item.a, owner_type ( ), hints );

				walk_types ( state, item.a, hints );

			}

			for ( int32_t i = 0; i < item.count; i++ ) {

				int32_t argument = state.arguments [ static_cast < size_t > ( item.first + i ) ];

				if ( i < item.member.param_count && item.kind != node_kind::LAMBDA && item.kind != node_kind::METHOD_REFERENCE && item.kind != node_kind::DYNAMIC )
					fit_value ( state, argument, state.param_types [ static_cast < size_t > ( item.member.first_param + i ) ], hints );

				walk_types ( state, argument, hints );

			}

			return;

		}

		case node_kind::FIELD:
			fit_value ( state, item.a, owner_type ( ), hints );
			walk_types ( state, item.a, hints );
			return;

		case node_kind::ELEMENT:
			walk_types ( state, item.a, hints );
			fit_value ( state, item.b, integer, hints );
			walk_types ( state, item.b, hints );
			return;

		case node_kind::NEW_ARRAY:

			for ( int32_t i = 0; i < item.count; i++ ) {

				int32_t argument = state.arguments [ static_cast < size_t > ( item.first + i ) ];

				fit_value ( state, argument, integer, hints );
				walk_types ( state, argument, hints );

			}

			return;

		case node_kind::ARRAY_LITERAL:
		case node_kind::CONCAT: {

			if ( item.first < 0 || item.first >= state.groups.count ( ) )
				return;

			base::list < int32_t > parts = state.groups [ static_cast < size_t > ( item.first ) ];
			java_type inner = element_type ( item.type );

			for ( int32_t part : parts ) {

				if ( item.kind == node_kind::ARRAY_LITERAL )
					fit_value ( state, part, inner, hints );

				walk_types ( state, part, hints );

			}

			return;

		}

		case node_kind::BINARY: {

			if ( is_comparison ( item.op ) ) {

				java_type left = node_type ( state, item.a );
				java_type right = node_type ( state, item.b );

				if ( item.b >= 0 && node_at ( state, item.b ).kind == node_kind::INT && ( left.kind == type_kind::CHAR || left.kind == type_kind::BYTE || left.kind == type_kind::SHORT ) && !left.dims )
					node_at ( state, item.b ).type = left;

				if ( item.a >= 0 && node_at ( state, item.a ).kind == node_kind::INT && ( right.kind == type_kind::CHAR || right.kind == type_kind::BYTE || right.kind == type_kind::SHORT ) && !right.dims )
					node_at ( state, item.a ).type = right;

				if ( hints.collect ) {

					fit_value ( state, item.a, right, hints );
					fit_value ( state, item.b, left, hints );

				}

			} else if ( item.op == op_kind::SHL || item.op == op_kind::SHR || item.op == op_kind::USHR ) {

				fit_value ( state, item.a, item.type, hints );
				fit_value ( state, item.b, integer, hints );

			} else if ( ( item.op == op_kind::AND || item.op == op_kind::OR || item.op == op_kind::XOR ) && ( is_boolean_node ( state, item.a ) || is_boolean_node ( state, item.b ) ) ) {

				fit_value ( state, item.a, boolean, hints );
				fit_value ( state, item.b, boolean, hints );

			} else {

				fit_value ( state, item.a, item.type, hints );
				fit_value ( state, item.b, item.type, hints );

			}

			walk_types ( state, item.a, hints );
			walk_types ( state, item.b, hints );

			return;

		}

		case node_kind::UNARY:
			fit_value ( state, item.a, item.type, hints );
			walk_types ( state, item.a, hints );
			return;

		case node_kind::LOGIC_NOT:
		case node_kind::AND_ALSO:
		case node_kind::OR_ELSE:
			fit_value ( state, item.a, boolean, hints );
			fit_value ( state, item.b, boolean, hints );
			walk_types ( state, item.a, hints );
			walk_types ( state, item.b, hints );
			return;

		case node_kind::TERNARY:
			walk_types ( state, item.a, hints );
			fit_value ( state, item.b, item.type, hints );
			fit_value ( state, item.c, item.type, hints );
			walk_types ( state, item.b, hints );
			walk_types ( state, item.c, hints );
			return;

		case node_kind::INSTANCE_OF:
		case node_kind::CAST: {

			java_type object;

			object.kind = type_kind::OBJECT;
			object.name = add_text ( state, L"java.lang.Object" );

			if ( is_reference ( item.type ) )
				fit_value ( state, item.a, object, hints );

			walk_types ( state, item.a, hints );

			return;

		}

		case node_kind::LENGTH:
			walk_types ( state, item.a, hints );
			return;

		case node_kind::ASSIGN:
		case node_kind::INCREMENT:
			walk_types ( state, item.a, hints );
			walk_types ( state, item.b, hints );
			return;

		default:
			walk_types ( state, item.a, hints );
			walk_types ( state, item.b, hints );
			walk_types ( state, item.c, hints );
			return;

	}

}

void decompiler::java::walk_step ( method_state& state, const step& entry, type_hints& hints ) {

	switch ( entry.kind ) {

		case step_kind::STORE: {

			java_type expected = target_type ( state, entry.target );

			fit_value ( state, entry.value, expected, hints );
			walk_types ( state, entry.value, hints );

			if ( entry.target >= 0 && node_at ( state, entry.target ).kind != node_kind::STORAGE )
				walk_types ( state, entry.target, hints );

			if ( hints.collect && entry.target >= 0 && node_at ( state, entry.target ).kind == node_kind::ELEMENT && entry.value >= 0 ) {

				java_type value = node_type ( state, entry.value );

				if ( value.kind != type_kind::UNKNOWN && value.kind != type_kind::NULL_TYPE )
					fit_value ( state, node_at ( state, entry.target ).a, array_of ( value, 1 ), hints );

			}

			return;

		}

		case step_kind::RETURN:
			fit_value ( state, entry.value, state.result, hints );
			walk_types ( state, entry.value, hints );
			return;

		default:
			walk_types ( state, entry.value, hints );
			return;

	}

}

void decompiler::java::type_pass ( method_state& state, type_hints& hints ) {

	java_type boolean = kind_type ( type_kind::BOOLEAN );
	java_type integer = kind_type ( type_kind::INT );

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		if ( block_at ( state, b ).absorbed || !block_at ( state, b ).reachable )
			continue;

		for ( int32_t s = 0; s < block_at ( state, b ).steps.count ( ); s++ ) {

			step entry = block_at ( state, b ).steps [ static_cast < size_t > ( s ) ];

			walk_step ( state, entry, hints );

		}

		const block& item = block_at ( state, b );
		exit_kind exit = item.exit;
		int32_t condition = item.condition;
		int32_t value = item.value;

		if ( exit == exit_kind::BRANCH ) {

			walk_types ( state, condition, hints );
			fit_value ( state, condition, boolean, hints );

		} else if ( exit == exit_kind::SWITCH ) {

			fit_value ( state, value, integer, hints );
			walk_types ( state, value, hints );

		} else if ( exit == exit_kind::RETURN ) {

			fit_value ( state, value, state.result, hints );
			walk_types ( state, value, hints );

		} else if ( exit == exit_kind::THROW )
			walk_types ( state, value, hints );

	}

}

void decompiler::java::retype ( method_state& state ) {

	type_hints hints;

	hints.hints.resize ( static_cast < size_t > ( state.variables.count ( ) ) );
	hints.seen.fill ( static_cast < size_t > ( state.variables.count ( ) ), 0 );
	hints.collect = true;
	type_pass ( state, hints );

	for ( int32_t v = 0; v < state.variables.count ( ); v++ ) {

		variable_info& item = state.variables [ static_cast < size_t > ( v ) ];

		if ( item.typed )
			continue;

		const java_type& hint = hints.hints [ static_cast < size_t > ( v ) ];
		bool weak = item.type.kind == type_kind::UNKNOWN && !item.type.dims;

		if ( hints.seen [ static_cast < size_t > ( v ) ] && ( weak || ( item.type.kind == type_kind::INT && !item.type.dims && ( hint.kind == type_kind::BOOLEAN || hint.kind == type_kind::CHAR ) ) || ( is_object_class ( state, item.type ) && is_reference ( hint ) ) ) )
			item.type = hint;

		if ( item.type.kind == type_kind::UNKNOWN && !item.type.dims ) {

			for ( const def_site& site : state.defs ) {

				if ( site.block < 0 || site.storage != item.storage || site.step < 0 )
					continue;

				const block& owner = block_at ( state, site.block );

				if ( site.step >= owner.steps.count ( ) )
					continue;

				const step& entry = owner.steps [ static_cast < size_t > ( site.step ) ];

				if ( entry.kind != step_kind::STORE || entry.target < 0 || node_at ( state, entry.target ).variable != v || entry.value < 0 )
					continue;

				const node& value = node_at ( state, entry.value );

				if ( value.kind == node_kind::NULL_REF )
					item.type = object_type ( state, L"java.lang.Object" );
				else if ( value.kind == node_kind::LONG )
					item.type = kind_type ( type_kind::LONG );
				else if ( value.kind == node_kind::FLOAT )
					item.type = kind_type ( type_kind::FLOAT );
				else if ( value.kind == node_kind::DOUBLE )
					item.type = kind_type ( type_kind::DOUBLE );
				else
					item.type = value.type.kind == type_kind::UNKNOWN ? kind_type ( type_kind::INT ) : value.type;

				break;

			}

		}

		if ( item.type.kind == type_kind::UNKNOWN && !item.type.dims )
			item.type = kind_type ( type_kind::INT );

		if ( item.type.kind == type_kind::NULL_TYPE )
			item.type = object_type ( state, L"java.lang.Object" );

	}

	hints.collect = false;
	type_pass ( state, hints );

}
