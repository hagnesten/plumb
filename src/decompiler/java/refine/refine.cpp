#include "decompiler/java/refine/refine.h"
#include "decompiler/java/simplify/simplify.h"
#include "decompiler/java/types/types.h"
#include "decompiler/java/typing/typing.h"

bool decompiler::java::is_real ( const method_state& state, int32_t index ) {

	const statement& item = state.statements [ static_cast < size_t > ( index ) ];

	if ( item.kind != statement_kind::LABEL )
		return true;

	return item.block >= 0 && item.block < state.labeled.count ( ) && state.labeled [ static_cast < size_t > ( item.block ) ];

}

int32_t decompiler::java::first_real ( const method_state& state, int32_t list ) {

	const statement_list& items = state.lists [ static_cast < size_t > ( list ) ];

	for ( int32_t i = 0; i < items.items.count ( ); i++ ) {

		if ( is_real ( state, items.items [ static_cast < size_t > ( i ) ] ) )
			return i;

	}

	return -1;

}

int32_t decompiler::java::last_real ( const method_state& state, int32_t list, int32_t before ) {

	const statement_list& items = state.lists [ static_cast < size_t > ( list ) ];

	for ( int32_t i = base::min ( before, items.items.count ( ) ) - 1; i >= 0; i-- ) {

		if ( is_real ( state, items.items [ static_cast < size_t > ( i ) ] ) )
			return i;

	}

	return -1;

}

void decompiler::java::child_lists ( const method_state& state, int32_t index, base::list < int32_t >& out ) {

	const statement& item = state.statements [ static_cast < size_t > ( index ) ];

	out.clear ( );

	if ( item.init >= 0 )
		out.push ( item.init );

	if ( item.update >= 0 )
		out.push ( item.update );

	if ( item.body >= 0 )
		out.push ( item.body );

	if ( item.other >= 0 )
		out.push ( item.other );

	for ( int32_t s = 0; s < item.section_count; s++ )
		out.push ( state.sections [ static_cast < size_t > ( item.first_section + s ) ].body );

	for ( int32_t c = 0; c < item.catch_count; c++ )
		out.push ( state.catches [ static_cast < size_t > ( item.first_catch + c ) ].body );

	if ( item.finally_body >= 0 )
		out.push ( item.finally_body );

}

bool decompiler::java::has_continue ( const method_state& state, int32_t list, int32_t label, int32_t depth ) {

	if ( list < 0 )
		return false;

	base::list < int32_t > inner;

	for ( int32_t entry : state.lists [ static_cast < size_t > ( list ) ].items ) {

		const statement& item = state.statements [ static_cast < size_t > ( entry ) ];

		if ( item.kind == statement_kind::CONTINUE && ( ( item.label < 0 && depth == 0 ) || ( label >= 0 && item.label == label ) ) )
			return true;

		bool loop = item.kind == statement_kind::WHILE || item.kind == statement_kind::DO_WHILE || item.kind == statement_kind::FOR;

		child_lists ( state, entry, inner );

		base::list < int32_t > held = inner;

		for ( int32_t child : held ) {

			if ( has_continue ( state, child, label, depth + ( loop ? 1 : 0 ) ) )
				return true;

		}

	}

	return false;

}

bool decompiler::java::lone_break ( const method_state& state, int32_t list ) {

	int32_t found = 0;
	bool ok = false;

	for ( int32_t entry : state.lists [ static_cast < size_t > ( list ) ].items ) {

		if ( !is_real ( state, entry ) )
			continue;

		found++;
		ok = state.statements [ static_cast < size_t > ( entry ) ].kind == statement_kind::BREAK && state.statements [ static_cast < size_t > ( entry ) ].label < 0;

	}

	return found == 1 && ok;

}

bool decompiler::java::lone_continue ( const method_state& state, int32_t list ) {

	int32_t found = 0;
	bool ok = false;

	for ( int32_t entry : state.lists [ static_cast < size_t > ( list ) ].items ) {

		if ( !is_real ( state, entry ) )
			continue;

		found++;
		ok = state.statements [ static_cast < size_t > ( entry ) ].kind == statement_kind::CONTINUE && state.statements [ static_cast < size_t > ( entry ) ].label < 0;

	}

	return found == 1 && ok;

}

bool decompiler::java::is_lvalue ( const method_state& state, int32_t tree ) {

	if ( tree < 0 )
		return false;

	const node& item = node_at ( state, tree );

	switch ( item.kind ) {

		case node_kind::STORAGE:
		case node_kind::STATIC_FIELD:
			return true;

		case node_kind::FIELD:
			return item.a < 0 || !has_effects ( state, item.a );

		case node_kind::ELEMENT:
			return !has_effects ( state, item.a ) && !has_effects ( state, item.b );

		default:
			return false;

	}

}

void decompiler::java::refine_loop ( method_state& state, int32_t list, int32_t position ) {

	int32_t index = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( position ) ];
	statement held = state.statements [ static_cast < size_t > ( index ) ];

	if ( held.kind != statement_kind::WHILE )
		return;

	int32_t body = held.body;

	if ( held.condition < 0 ) {

		int32_t first = first_real ( state, body );

		if ( first >= 0 ) {

			const statement& head = state.statements [ static_cast < size_t > ( state.lists [ static_cast < size_t > ( body ) ].items [ static_cast < size_t > ( first ) ] ) ];

			if ( head.kind == statement_kind::IF && ( head.other < 0 || first_real ( state, head.other ) < 0 ) && lone_break ( state, head.body ) ) {

				int32_t condition = negate ( state, head.condition );

				state.statements [ static_cast < size_t > ( index ) ].condition = condition;
				state.lists [ static_cast < size_t > ( body ) ].items.remove_at ( static_cast < size_t > ( first ) );

			} else if ( head.kind == statement_kind::IF && ( head.other < 0 || first_real ( state, head.other ) < 0 ) ) {

				int32_t count = state.lists [ static_cast < size_t > ( body ) ].items.count ( );
				int32_t last = last_real ( state, body, count );
				int32_t next = -1;

				for ( int32_t i = first + 1; i < count && next < 0; i++ ) {

					if ( is_real ( state, state.lists [ static_cast < size_t > ( body ) ].items [ static_cast < size_t > ( i ) ] ) )
						next = i;

				}

				const statement& tail = state.statements [ static_cast < size_t > ( state.lists [ static_cast < size_t > ( body ) ].items [ static_cast < size_t > ( last ) ] ) ];

				if ( next == last && tail.kind == statement_kind::BREAK && tail.label < 0 ) {

					int32_t inner = head.body;
					int32_t condition = head.condition;

					state.statements [ static_cast < size_t > ( index ) ].condition = condition;
					state.statements [ static_cast < size_t > ( index ) ].body = inner;
					body = inner;

				}

			}

		}

	}

	{

		statement_list& items = state.lists [ static_cast < size_t > ( body ) ];
		int32_t last = last_real ( state, body, items.items.count ( ) );

		if ( last >= 0 ) {

			const statement& tail = state.statements [ static_cast < size_t > ( items.items [ static_cast < size_t > ( last ) ] ) ];

			if ( tail.kind == statement_kind::CONTINUE && ( tail.label < 0 || tail.label == held.label ) )
				items.items.remove_at ( static_cast < size_t > ( last ) );

		}

	}

	if ( state.statements [ static_cast < size_t > ( index ) ].condition < 0 && held.update < 0 ) {

		int32_t count = state.lists [ static_cast < size_t > ( body ) ].items.count ( );
		int32_t last = last_real ( state, body, count );

		if ( last >= 0 ) {

			const statement& tail = state.statements [ static_cast < size_t > ( state.lists [ static_cast < size_t > ( body ) ].items [ static_cast < size_t > ( last ) ] ) ];

			if ( tail.kind == statement_kind::IF && ( tail.other < 0 || first_real ( state, tail.other ) < 0 ) && lone_break ( state, tail.body ) && !has_continue ( state, body, held.label, 0 ) ) {

				int32_t condition = negate ( state, tail.condition );

				state.lists [ static_cast < size_t > ( body ) ].items.remove_at ( static_cast < size_t > ( last ) );
				state.statements [ static_cast < size_t > ( index ) ].kind = statement_kind::DO_WHILE;
				state.statements [ static_cast < size_t > ( index ) ].condition = condition;

			} else if ( tail.kind == statement_kind::BREAK && tail.label < 0 ) {

				int32_t before = last_real ( state, body, last );

				if ( before >= 0 ) {

					int32_t guard_index = state.lists [ static_cast < size_t > ( body ) ].items [ static_cast < size_t > ( before ) ];
					const statement& guard = state.statements [ static_cast < size_t > ( guard_index ) ];

					if ( guard.kind == statement_kind::IF && ( guard.other < 0 || first_real ( state, guard.other ) < 0 ) && lone_continue ( state, guard.body ) ) {

						int32_t condition = guard.condition;
						int32_t saved = guard.body;

						state.statements [ static_cast < size_t > ( guard_index ) ].body = -1;

						bool other = has_continue ( state, body, held.label, 0 );

						state.statements [ static_cast < size_t > ( guard_index ) ].body = saved;

						if ( !other ) {

							state.lists [ static_cast < size_t > ( body ) ].items.remove_at ( static_cast < size_t > ( last ) );
							state.lists [ static_cast < size_t > ( body ) ].items.remove_at ( static_cast < size_t > ( before ) );
							state.statements [ static_cast < size_t > ( index ) ].kind = statement_kind::DO_WHILE;
							state.statements [ static_cast < size_t > ( index ) ].condition = condition;

						}

					}

				}

			}

		}

	}

	{

		statement_list& items = state.lists [ static_cast < size_t > ( body ) ];
		int32_t last = last_real ( state, body, items.items.count ( ) );

		if ( last >= 0 ) {

			const statement& tail = state.statements [ static_cast < size_t > ( items.items [ static_cast < size_t > ( last ) ] ) ];

			if ( tail.kind == statement_kind::CONTINUE && ( tail.label < 0 || tail.label == held.label ) )
				items.items.remove_at ( static_cast < size_t > ( last ) );

		}

	}

	statement& item = state.statements [ static_cast < size_t > ( index ) ];

	if ( item.kind != statement_kind::WHILE )
		return;

	auto stored_variable = [ & ] ( int32_t entry ) {

		const statement& part = state.statements [ static_cast < size_t > ( entry ) ];

		if ( part.kind != statement_kind::STEP )
			return -1;

		if ( part.item.kind == step_kind::STORE && node_at ( state, part.item.target ).kind == node_kind::STORAGE )
			return node_at ( state, part.item.target ).variable;

		if ( part.item.kind == step_kind::EXPRESSION && part.item.value >= 0 && node_at ( state, part.item.value ).kind == node_kind::INCREMENT && node_at ( state, node_at ( state, part.item.value ).a ).kind == node_kind::STORAGE )
			return node_at ( state, node_at ( state, part.item.value ).a ).variable;

		return -1;

	};

	auto take_init = [ & ] ( int32_t variable ) {

		int32_t before = -1;

		for ( int32_t k = position - 1; k >= 0 && k >= position - 6; k-- ) {

			int32_t entry = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( k ) ];
			const statement& part = state.statements [ static_cast < size_t > ( entry ) ];

			if ( !is_real ( state, entry ) )
				return;

			if ( part.kind != statement_kind::STEP )
				return;

			if ( statement_refs ( state, entry, variable, false ) ) {

				before = k;

				break;

			}

		}

		if ( before < 0 )
			return;

		int32_t entry = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( before ) ];
		const statement& part = state.statements [ static_cast < size_t > ( entry ) ];

		if ( part.kind != statement_kind::STEP || part.item.kind != step_kind::STORE || node_at ( state, part.item.target ).kind != node_kind::STORAGE || node_at ( state, part.item.target ).variable != variable || uses_variable ( state, part.item.value, variable ) )
			return;

		for ( int32_t k = before + 1; k < position; k++ ) {

			const statement& other = state.statements [ static_cast < size_t > ( state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( k ) ] ) ];

			if ( other.item.kind == step_kind::STORE && node_at ( state, other.item.target ).kind == node_kind::STORAGE && uses_variable ( state, part.item.value, node_at ( state, other.item.target ).variable ) )
				return;

			if ( has_effects ( state, part.item.value ) && ( has_effects ( state, other.item.value ) || other.item.kind != step_kind::STORE ) )
				return;

		}

		int32_t init = add_list ( state );

		append ( state, init, entry );
		state.statements [ static_cast < size_t > ( index ) ].init = init;
		state.lists [ static_cast < size_t > ( list ) ].items.remove_at ( static_cast < size_t > ( before ) );

	};

	if ( item.update >= 0 ) {

		item.kind = statement_kind::FOR;

		const statement_list& update = state.lists [ static_cast < size_t > ( item.update ) ];

		if ( !update.items.empty ( ) ) {

			int32_t variable = stored_variable ( update.items.back ( ) );

			if ( variable >= 0 && ( uses_variable ( state, item.condition, variable ) || item.condition < 0 ) )
				take_init ( variable );

		}

		return;

	}

	if ( item.condition < 0 )
		return;

	int32_t last = last_real ( state, body, state.lists [ static_cast < size_t > ( body ) ].items.count ( ) );

	if ( last < 0 || has_continue ( state, body, item.label, 0 ) )
		return;

	int32_t entry = state.lists [ static_cast < size_t > ( body ) ].items [ static_cast < size_t > ( last ) ];
	int32_t variable = stored_variable ( entry );

	if ( variable < 0 || !uses_variable ( state, state.statements [ static_cast < size_t > ( index ) ].condition, variable ) )
		return;

	int32_t before = last_real ( state, list, position );

	if ( before < 0 )
		return;

	const statement& init = state.statements [ static_cast < size_t > ( state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( before ) ] ) ];

	if ( init.kind != statement_kind::STEP || init.item.kind != step_kind::STORE || node_at ( state, init.item.target ).kind != node_kind::STORAGE || node_at ( state, init.item.target ).variable != variable )
		return;

	int32_t update = add_list ( state );

	append ( state, update, entry );
	state.lists [ static_cast < size_t > ( body ) ].items.remove_at ( static_cast < size_t > ( last ) );
	state.statements [ static_cast < size_t > ( index ) ].update = update;
	state.statements [ static_cast < size_t > ( index ) ].kind = statement_kind::FOR;
	take_init ( variable );

}

void decompiler::java::refine_assignment ( method_state& state, statement& item ) {

	if ( item.kind != statement_kind::STEP || item.item.kind != step_kind::STORE || item.item.value < 0 || item.variable >= 0 )
		return;

	int32_t target = item.item.target;
	int32_t value = item.item.value;

	if ( node_at ( state, value ).kind == node_kind::CAST && node_at ( state, value ).a >= 0 && node_at ( state, node_at ( state, value ).a ).kind == node_kind::BINARY ) {

		java_type wanted = target_type ( state, target );
		java_type cast = node_at ( state, value ).type;

		if ( same_type ( state, wanted, cast ) )
			value = node_at ( state, value ).a;

	}

	if ( node_at ( state, value ).kind == node_kind::CONCAT && is_lvalue ( state, target ) ) {

		const node& concat = node_at ( state, value );

		if ( concat.first < 0 || concat.first >= state.groups.count ( ) )
			return;

		base::list < int32_t > parts = state.groups [ static_cast < size_t > ( concat.first ) ];

		if ( parts.count ( ) < 2 || !same_node ( state, parts [ 0 ], target ) || !is_string ( state, target_type ( state, target ) ) )
			return;

		int32_t rest = -1;

		if ( parts.count ( ) == 2 && is_string ( state, node_type ( state, parts [ 1 ] ) ) )
			rest = parts [ 1 ];
		else {

			base::list < int32_t > tail;

			for ( int32_t i = 1; i < parts.count ( ); i++ )
				tail.push ( parts [ static_cast < size_t > ( i ) ] );

			if ( tail.count ( ) == 1 )
				rest = tail [ 0 ];
			else {

				state.groups.push ( tail );
				rest = add_node ( state, node_kind::CONCAT );
				node_at ( state, rest ).first = state.groups.count ( ) - 1;
				node_at ( state, rest ).type = node_at ( state, value ).type;

			}

		}

		int32_t made = add_binary ( state, op_kind::ADD, target, rest, node_at ( state, value ).type );

		node_at ( state, made ).flags |= node_compound;
		item.item.value = made;

		return;

	}

	if ( node_at ( state, value ).kind != node_kind::BINARY || !is_lvalue ( state, target ) )
		return;

	node binary = node_at ( state, value );

	if ( is_comparison ( binary.op ) || binary.op == op_kind::NONE || binary.op == op_kind::NEG || binary.op == op_kind::NOT || !same_node ( state, binary.a, target ) )
		return;

	if ( binary.op == op_kind::ADD && binary.b >= 0 && ( node_at ( state, binary.b ).kind == node_kind::INT || node_at ( state, binary.b ).kind == node_kind::LONG ) && node_at ( state, binary.b ).value < 0 && node_at ( state, binary.b ).value > -2147483647 ) {

		int32_t positive = copy_node ( state, binary.b );

		node_at ( state, positive ).value = -node_at ( state, positive ).value;
		binary.op = op_kind::SUB;
		binary.b = positive;

	}

	bool one = binary.b >= 0 && ( node_at ( state, binary.b ).kind == node_kind::INT || node_at ( state, binary.b ).kind == node_kind::LONG ) && node_at ( state, binary.b ).value == 1;

	if ( one && ( binary.op == op_kind::ADD || binary.op == op_kind::SUB ) && node_at ( state, binary.b ).type.kind != type_kind::CHAR ) {

		int32_t made = add_node ( state, node_kind::INCREMENT );

		node_at ( state, made ).a = target;
		node_at ( state, made ).flags = static_cast < uint8_t > ( node_postfix | ( binary.op == op_kind::SUB ? node_decrement : 0 ) );
		node_at ( state, made ).type = binary.type;
		item.item.kind = step_kind::EXPRESSION;
		item.item.target = -1;
		item.item.value = made;

		return;

	}

	int32_t made = add_node ( state, node_kind::BINARY );

	node_at ( state, made ) = binary;
	node_at ( state, made ).flags |= node_compound;
	item.item.value = made;

}

bool decompiler::java::refine_increment ( method_state& state, int32_t list, int32_t position ) {

	statement_list& items = state.lists [ static_cast < size_t > ( list ) ];

	if ( position + 1 >= items.items.count ( ) )
		return false;

	int32_t first_index = items.items [ static_cast < size_t > ( position ) ];
	int32_t second_index = items.items [ static_cast < size_t > ( position + 1 ) ];
	statement first = state.statements [ static_cast < size_t > ( first_index ) ];
	statement second = state.statements [ static_cast < size_t > ( second_index ) ];

	if ( first.kind != statement_kind::STEP || second.kind != statement_kind::STEP || first.item.kind != step_kind::STORE || second.item.kind != step_kind::STORE )
		return false;

	if ( node_at ( state, first.item.target ).kind != node_kind::STORAGE )
		return false;

	int32_t temp = node_at ( state, first.item.target ).variable;

	if ( temp < 0 || !state.variables [ static_cast < size_t > ( temp ) ].temporary )
		return false;

	int32_t uses = state.variables [ static_cast < size_t > ( temp ) ].uses;
	int32_t lvalue = -1;
	bool postfix = false;
	bool down = false;
	int32_t remaining = 0;

	auto unit = [ & ] ( int32_t tree, int32_t& base_out, bool& minus ) {

		if ( tree < 0 )
			return false;

		const node& item = node_at ( state, tree );

		if ( item.kind != node_kind::BINARY || ( item.op != op_kind::ADD && item.op != op_kind::SUB ) || item.b < 0 )
			return false;

		const node& amount = node_at ( state, item.b );

		if ( ( amount.kind != node_kind::INT && amount.kind != node_kind::LONG ) || ( amount.value != 1 && amount.value != -1 ) )
			return false;

		minus = ( item.op == op_kind::SUB ) != ( amount.value == -1 );
		base_out = item.a;

		return true;

	};

	int32_t base_node = -1;
	bool minus = false;

	if ( is_lvalue ( state, first.item.value ) && same_node ( state, second.item.target, first.item.value ) && unit ( second.item.value, base_node, minus ) ) {

		const node& origin = node_at ( state, base_node );
		bool from_temp = origin.kind == node_kind::STORAGE && origin.variable == temp;

		if ( !from_temp && !same_node ( state, base_node, first.item.value ) )
			return false;

		lvalue = second.item.target;
		postfix = true;
		down = minus;
		remaining = uses - ( from_temp ? 1 : 0 );

	} else if ( unit ( first.item.value, base_node, minus ) && is_lvalue ( state, base_node ) && same_node ( state, second.item.target, base_node ) && node_at ( state, second.item.value ).kind == node_kind::STORAGE && node_at ( state, second.item.value ).variable == temp ) {

		lvalue = second.item.target;
		postfix = false;
		down = minus;
		remaining = uses - 1;

	} else
		return false;

	int32_t made = add_node ( state, node_kind::INCREMENT );

	node_at ( state, made ).a = lvalue;
	node_at ( state, made ).flags = static_cast < uint8_t > ( ( postfix ? node_postfix : 0 ) | ( down ? node_decrement : 0 ) );
	node_at ( state, made ).type = node_at ( state, first.item.value ).type;

	if ( remaining == 0 ) {

		statement& fixed = state.statements [ static_cast < size_t > ( second_index ) ];

		fixed.item.kind = step_kind::EXPRESSION;
		fixed.item.target = -1;
		fixed.item.value = made;
		state.lists [ static_cast < size_t > ( list ) ].items.remove_at ( static_cast < size_t > ( position ) );

		return true;

	}

	if ( remaining != 1 || position + 2 >= state.lists [ static_cast < size_t > ( list ) ].items.count ( ) )
		return false;

	int32_t third_index = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( position + 2 ) ];
	const statement& third = state.statements [ static_cast < size_t > ( third_index ) ];
	base::list < int32_t > roots;

	if ( third.kind == statement_kind::STEP ) {

		if ( third.item.target >= 0 && node_at ( state, third.item.target ).kind != node_kind::STORAGE )
			roots.push ( third.item.target );

		roots.push ( third.item.value );

	} else if ( third.kind == statement_kind::IF || third.kind == statement_kind::SWITCH || third.kind == statement_kind::WHILE || third.kind == statement_kind::DO_WHILE )
		roots.push ( third.condition );

	auto find = [ & ] ( auto& self, int32_t tree ) -> int32_t {

		if ( tree < 0 )
			return -1;

		const node& item = node_at ( state, tree );

		if ( item.kind == node_kind::STORAGE )
			return item.variable == temp ? tree : -1;

		int32_t found = self ( self, item.a );

		if ( found < 0 )
			found = self ( self, item.b );

		if ( found < 0 )
			found = self ( self, item.c );

		if ( item.kind == node_kind::ARRAY_LITERAL || item.kind == node_kind::CONCAT ) {

			if ( item.first >= 0 && item.first < state.groups.count ( ) ) {

				for ( int32_t part : state.groups [ static_cast < size_t > ( item.first ) ] ) {

					if ( found < 0 )
						found = self ( self, part );

				}

			}

			return found;

		}

		for ( int32_t i = 0; i < item.count && found < 0; i++ )
			found = self ( self, state.arguments [ static_cast < size_t > ( item.first + i ) ] );

		return found;

	};

	int32_t use = -1;

	for ( int32_t root : roots ) {

		if ( use < 0 )
			use = find ( find, root );

	}

	if ( use < 0 || third.kind == statement_kind::WHILE || third.kind == statement_kind::DO_WHILE )
		return false;

	node_at ( state, use ) = node_at ( state, made );
	state.lists [ static_cast < size_t > ( list ) ].items.remove_at ( static_cast < size_t > ( position + 1 ) );
	state.lists [ static_cast < size_t > ( list ) ].items.remove_at ( static_cast < size_t > ( position ) );

	return true;

}

bool decompiler::java::refine_synchronized ( method_state& state, int32_t list, int32_t position ) {

	statement_list& items = state.lists [ static_cast < size_t > ( list ) ];

	if ( position + 1 >= items.items.count ( ) )
		return false;

	int32_t enter_index = items.items [ static_cast < size_t > ( position ) ];
	int32_t try_index = items.items [ static_cast < size_t > ( position + 1 ) ];
	const statement& enter = state.statements [ static_cast < size_t > ( enter_index ) ];
	const statement& guarded = state.statements [ static_cast < size_t > ( try_index ) ];

	if ( enter.kind != statement_kind::STEP || enter.item.kind != step_kind::MONITOR_ENTER || guarded.kind != statement_kind::TRY || guarded.catch_count || guarded.finally_body < 0 )
		return false;

	int32_t exit = -1;

	for ( int32_t entry : state.lists [ static_cast < size_t > ( guarded.finally_body ) ].items ) {

		if ( !is_real ( state, entry ) )
			continue;

		if ( exit >= 0 )
			return false;

		exit = entry;

	}

	if ( exit < 0 )
		return false;

	const statement& leave = state.statements [ static_cast < size_t > ( exit ) ];

	if ( leave.kind != statement_kind::STEP || leave.item.kind != step_kind::MONITOR_EXIT )
		return false;

	int32_t lock = enter.item.value;
	int32_t body = guarded.body;
	bool drop_store = false;
	int32_t held = node_at ( state, leave.item.value ).kind == node_kind::STORAGE ? node_at ( state, leave.item.value ).variable : -1;
	const statement* store = nullptr;

	if ( position > 0 ) {

		const statement& before = state.statements [ static_cast < size_t > ( items.items [ static_cast < size_t > ( position - 1 ) ] ) ];

		if ( before.kind == statement_kind::STEP && before.item.kind == step_kind::STORE && node_at ( state, before.item.target ).kind == node_kind::STORAGE && node_at ( state, before.item.target ).variable == held && held >= 0 )
			store = &before;

	}

	if ( !same_node ( state, leave.item.value, enter.item.value ) ) {

		if ( !store || ( !same_node ( state, store->item.value, enter.item.value ) && !uses_variable ( state, enter.item.value, held ) ) )
			return false;

	}

	if ( store && !state.variables [ static_cast < size_t > ( held ) ].named ) {

		lock = same_node ( state, store->item.value, enter.item.value ) || uses_variable ( state, enter.item.value, held ) ? store->item.value : enter.item.value;
		drop_store = true;

	}

	statement& fixed = state.statements [ static_cast < size_t > ( try_index ) ];

	fixed.kind = statement_kind::SYNCHRONIZED;
	fixed.condition = lock;
	fixed.body = body;
	fixed.finally_body = -1;
	state.lists [ static_cast < size_t > ( list ) ].items.remove_at ( static_cast < size_t > ( position ) );

	if ( drop_store )
		state.lists [ static_cast < size_t > ( list ) ].items.remove_at ( static_cast < size_t > ( position - 1 ) );

	return true;

}

int32_t decompiler::java::builder_concat ( method_state& state, int32_t tree ) {

	if ( tree < 0 )
		return -1;

	const node& top = node_at ( state, tree );

	if ( top.kind != node_kind::CALL || top.count != 0 || !text_is ( state, top.member.name, L"toString" ) || top.a < 0 )
		return -1;

	if ( !text_is ( state, top.member.owner, L"java.lang.StringBuilder" ) && !text_is ( state, top.member.owner, L"java.lang.StringBuffer" ) )
		return -1;

	base::list < int32_t > reversed;
	int32_t at = top.a;

	for ( int32_t guard = 0; guard < 4096; guard++ ) {

		const node& item = node_at ( state, at );

		if ( item.kind == node_kind::CALL && item.count == 1 && text_is ( state, item.member.name, L"append" ) && item.a >= 0 ) {

			reversed.push ( state.arguments [ static_cast < size_t > ( item.first ) ] );
			at = item.a;

			continue;

		}

		if ( item.kind != node_kind::NEW_OBJECT || ( !text_is ( state, item.member.owner, L"java.lang.StringBuilder" ) && !text_is ( state, item.member.owner, L"java.lang.StringBuffer" ) ) )
			return -1;

		if ( item.count == 1 ) {

			int32_t argument = state.arguments [ static_cast < size_t > ( item.first ) ];
			java_type type = node_type ( state, argument );

			if ( is_string ( state, type ) )
				reversed.push ( argument );
			else {

				const node& inner = node_at ( state, argument );

				if ( inner.kind == node_kind::CALL && inner.count == 1 && text_is ( state, inner.member.name, L"valueOf" ) && text_is ( state, inner.member.owner, L"java.lang.String" ) )
					reversed.push ( state.arguments [ static_cast < size_t > ( inner.first ) ] );
				else if ( !is_integral ( type ) )
					return -1;

			}

		} else if ( item.count > 1 )
			return -1;

		break;

	}

	if ( reversed.empty ( ) )
		return -1;

	base::list < int32_t > parts;

	for ( int32_t i = reversed.count ( ) - 1; i >= 0; i-- )
		parts.push ( reversed [ static_cast < size_t > ( i ) ] );

	state.groups.push ( parts );

	int32_t made = add_node ( state, node_kind::CONCAT );

	node_at ( state, made ).first = state.groups.count ( ) - 1;
	node_at ( state, made ).type = object_type ( state, L"java.lang.String" );

	return made;

}

void decompiler::java::rewrite_concats ( method_state& state, int32_t tree ) {

	if ( tree < 0 )
		return;

	node item = node_at ( state, tree );

	rewrite_concats ( state, item.a );
	rewrite_concats ( state, item.b );
	rewrite_concats ( state, item.c );

	if ( item.kind == node_kind::ARRAY_LITERAL || item.kind == node_kind::CONCAT ) {

		if ( item.first >= 0 && item.first < state.groups.count ( ) ) {

			base::list < int32_t > parts = state.groups [ static_cast < size_t > ( item.first ) ];

			for ( int32_t part : parts )
				rewrite_concats ( state, part );

		}

	} else {

		for ( int32_t i = 0; i < item.count; i++ )
			rewrite_concats ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ] );

	}

	int32_t made = builder_concat ( state, tree );

	if ( made >= 0 )
		node_at ( state, tree ) = node_at ( state, made );

}

bool decompiler::java::refine_builder ( method_state& state, int32_t list, int32_t position ) {

	const statement_list& items = state.lists [ static_cast < size_t > ( list ) ];
	const statement& head = state.statements [ static_cast < size_t > ( items.items [ static_cast < size_t > ( position ) ] ) ];

	if ( head.kind != statement_kind::STEP || head.item.kind != step_kind::STORE || node_at ( state, head.item.target ).kind != node_kind::STORAGE )
		return false;

	const node& made = node_at ( state, head.item.value );

	if ( made.kind != node_kind::NEW_OBJECT || ( !text_is ( state, made.member.owner, L"java.lang.StringBuilder" ) && !text_is ( state, made.member.owner, L"java.lang.StringBuffer" ) ) )
		return false;

	int32_t variable = node_at ( state, head.item.target ).variable;

	if ( variable < 0 || !state.variables [ static_cast < size_t > ( variable ) ].temporary )
		return false;

	int32_t chain = head.item.value;
	int32_t appends = 0;

	for ( int32_t p = position + 1; p < items.items.count ( ); p++ ) {

		const statement& part = state.statements [ static_cast < size_t > ( items.items [ static_cast < size_t > ( p ) ] ) ];

		if ( !is_real ( state, items.items [ static_cast < size_t > ( p ) ] ) )
			return false;

		if ( part.kind != statement_kind::STEP )
			return false;

		const node* call = part.item.value >= 0 ? &node_at ( state, part.item.value ) : nullptr;

		if ( part.item.kind == step_kind::EXPRESSION && call && call->kind == node_kind::CALL && call->count == 1 && text_is ( state, call->member.name, L"append" ) && call->a >= 0 && node_at ( state, call->a ).kind == node_kind::STORAGE && node_at ( state, call->a ).variable == variable ) {

			int32_t link = copy_node ( state, part.item.value );

			node_at ( state, link ).a = chain;
			chain = link;
			appends++;

			continue;

		}

		if ( state.variables [ static_cast < size_t > ( variable ) ].uses != appends + 1 || !appends )
			return false;

		auto find = [ & ] ( auto& self, int32_t tree ) -> int32_t {

			if ( tree < 0 )
				return -1;

			const node& item = node_at ( state, tree );

			if ( item.kind == node_kind::CALL && item.count == 0 && text_is ( state, item.member.name, L"toString" ) && item.a >= 0 && node_at ( state, item.a ).kind == node_kind::STORAGE && node_at ( state, item.a ).variable == variable )
				return tree;

			int32_t found = self ( self, item.a );

			if ( found < 0 )
				found = self ( self, item.b );

			if ( found < 0 )
				found = self ( self, item.c );

			for ( int32_t i = 0; i < item.count && found < 0 && item.kind != node_kind::ARRAY_LITERAL && item.kind != node_kind::CONCAT; i++ )
				found = self ( self, state.arguments [ static_cast < size_t > ( item.first + i ) ] );

			return found;

		};

		int32_t use = find ( find, part.item.value );

		if ( use < 0 && part.item.target >= 0 && node_at ( state, part.item.target ).kind != node_kind::STORAGE )
			use = find ( find, part.item.target );

		if ( use < 0 )
			return false;

		int32_t whole = copy_node ( state, use );

		node_at ( state, whole ).a = chain;

		int32_t concat = builder_concat ( state, whole );

		if ( concat < 0 )
			return false;

		node_at ( state, use ) = node_at ( state, concat );
		state.lists [ static_cast < size_t > ( list ) ].items.remove_range ( static_cast < size_t > ( position ), static_cast < size_t > ( p - position ) );

		return true;

	}

	return false;

}

void decompiler::java::refine_list ( method_state& state, int32_t list ) {

	if ( list < 0 )
		return;

	base::list < int32_t > inner;

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		int32_t entry = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ];

		child_lists ( state, entry, inner );

		base::list < int32_t > held = inner;

		for ( int32_t child : held )
			refine_list ( state, child );

		const statement& item = state.statements [ static_cast < size_t > ( entry ) ];

		rewrite_concats ( state, item.condition );

		if ( item.kind == statement_kind::STEP ) {

			rewrite_concats ( state, item.item.value );
			rewrite_concats ( state, item.item.target );

		}

	}

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		if ( refine_builder ( state, list, i ) )
			i--;

	}

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		if ( refine_increment ( state, list, i ) )
			i = base::max ( -1, i - 2 );

	}

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		if ( refine_synchronized ( state, list, i ) )
			i = base::max ( -1, i - 2 );

	}

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ )
		refine_assignment ( state, state.statements [ static_cast < size_t > ( state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ] ) ] );

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		int32_t entry = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ];
		int32_t before = state.lists [ static_cast < size_t > ( list ) ].items.count ( );

		if ( state.statements [ static_cast < size_t > ( entry ) ].update >= 0 ) {

			for ( int32_t part : state.lists [ static_cast < size_t > ( state.statements [ static_cast < size_t > ( entry ) ].update ) ].items )
				refine_assignment ( state, state.statements [ static_cast < size_t > ( part ) ] );

		}

		refine_loop ( state, list, i );

		if ( state.lists [ static_cast < size_t > ( list ) ].items.count ( ) < before )
			i--;

		statement& item = state.statements [ static_cast < size_t > ( entry ) ];

		if ( item.kind == statement_kind::IF && item.other >= 0 && first_real ( state, item.body ) < 0 && first_real ( state, item.other ) >= 0 ) {

			item.condition = negate ( state, item.condition );
			item.body = item.other;
			item.other = -1;

		}

		if ( item.kind == statement_kind::IF && item.other >= 0 && first_real ( state, item.other ) < 0 )
			item.other = -1;

		if ( item.update >= 0 ) {

			for ( int32_t part : state.lists [ static_cast < size_t > ( item.update ) ].items )
				refine_assignment ( state, state.statements [ static_cast < size_t > ( part ) ] );

		}

	}

}

void decompiler::java::build_tree ( const method_state& state, list_tree& tree ) {

	tree.parent_list.fill ( static_cast < size_t > ( state.lists.count ( ) ), -1 );
	tree.parent_statement.fill ( static_cast < size_t > ( state.lists.count ( ) ), -1 );
	tree.owner_list.fill ( static_cast < size_t > ( state.statements.count ( ) ), -1 );
	tree.in_loop.fill ( static_cast < size_t > ( state.lists.count ( ) ), 0 );

	base::list < int32_t > work;
	base::list < int32_t > inner;

	if ( state.body < 0 )
		return;

	work.push ( state.body );

	while ( !work.empty ( ) ) {

		int32_t list = work.back ( );

		work.pop ( );

		for ( int32_t entry : state.lists [ static_cast < size_t > ( list ) ].items ) {

			tree.owner_list [ static_cast < size_t > ( entry ) ] = list;
			child_lists ( state, entry, inner );

			const statement& item = state.statements [ static_cast < size_t > ( entry ) ];
			bool loop = item.kind == statement_kind::WHILE || item.kind == statement_kind::DO_WHILE || item.kind == statement_kind::FOR;

			for ( int32_t child : inner ) {

				tree.parent_list [ static_cast < size_t > ( child ) ] = list;
				tree.parent_statement [ static_cast < size_t > ( child ) ] = entry;
				tree.in_loop [ static_cast < size_t > ( child ) ] = loop || tree.in_loop [ static_cast < size_t > ( list ) ] ? 1 : 0;
				work.push ( child );

			}

		}

	}

}

bool decompiler::java::statement_refs ( const method_state& state, int32_t index, int32_t variable, bool deep ) {

	const statement& item = state.statements [ static_cast < size_t > ( index ) ];

	if ( item.kind == statement_kind::STEP && ( uses_variable ( state, item.item.target, variable ) || uses_variable ( state, item.item.value, variable ) ) )
		return true;

	if ( uses_variable ( state, item.condition, variable ) )
		return true;

	if ( !deep )
		return false;

	base::list < int32_t > inner;

	child_lists ( state, index, inner );

	for ( int32_t child : inner ) {

		for ( int32_t entry : state.lists [ static_cast < size_t > ( child ) ].items ) {

			if ( statement_refs ( state, entry, variable, true ) )
				return true;

		}

	}

	return false;

}

void decompiler::java::declare_variables ( method_state& state ) {

	list_tree tree;

	build_tree ( state, tree );

	base::list < uint8_t > skip;

	skip.fill ( static_cast < size_t > ( state.variables.count ( ) ), 0 );

	for ( const catch_clause& item : state.catches ) {

		if ( item.variable >= 0 )
			skip [ static_cast < size_t > ( item.variable ) ] = 1;

	}

	base::list < int32_t > depth;

	depth.fill ( static_cast < size_t > ( state.lists.count ( ) ), 0 );

	for ( int32_t l = 0; l < state.lists.count ( ); l++ ) {

		int32_t total = 0;

		for ( int32_t at = l; at >= 0 && total < 100000; at = tree.parent_list [ static_cast < size_t > ( at ) ] )
			total++;

		depth [ static_cast < size_t > ( l ) ] = total;

	}

	auto common = [ & ] ( int32_t a, int32_t b ) {

		if ( a < 0 )
			return b;

		while ( a != b && a >= 0 && b >= 0 ) {

			if ( depth [ static_cast < size_t > ( a ) ] >= depth [ static_cast < size_t > ( b ) ] )
				a = tree.parent_list [ static_cast < size_t > ( a ) ];
			else
				b = tree.parent_list [ static_cast < size_t > ( b ) ];

		}

		return a >= 0 ? a : state.body;

	};

	for ( int32_t v = 0; v < state.variables.count ( ); v++ ) {

		const variable_info& info = state.variables [ static_cast < size_t > ( v ) ];

		if ( info.parameter || info.self || skip [ static_cast < size_t > ( v ) ] )
			continue;

		int32_t home = -1;

		for ( int32_t s = 0; s < state.statements.count ( ); s++ ) {

			int32_t owner = tree.owner_list [ static_cast < size_t > ( s ) ];

			if ( owner < 0 || !statement_refs ( state, s, v, false ) )
				continue;

			home = common ( home, owner );

		}

		if ( home < 0 )
			continue;

		const statement_list& items = state.lists [ static_cast < size_t > ( home ) ];
		int32_t first = -1;

		for ( int32_t i = 0; i < items.items.count ( ) && first < 0; i++ ) {

			if ( statement_refs ( state, items.items [ static_cast < size_t > ( i ) ], v, true ) )
				first = i;

		}

		if ( first < 0 )
			continue;

		int32_t entry = items.items [ static_cast < size_t > ( first ) ];
		statement& item = state.statements [ static_cast < size_t > ( entry ) ];

		if ( item.kind == statement_kind::STEP && item.item.kind == step_kind::STORE && node_at ( state, item.item.target ).kind == node_kind::STORAGE && node_at ( state, item.item.target ).variable == v && !uses_variable ( state, item.item.value, v ) && item.variable < 0 ) {

			item.variable = v;

			continue;

		}

		if ( item.kind == statement_kind::FOR && item.init >= 0 && !state.lists [ static_cast < size_t > ( item.init ) ].items.empty ( ) ) {

			bool later = false;

			for ( int32_t i = first + 1; i < items.items.count ( ) && !later; i++ )
				later = statement_refs ( state, items.items [ static_cast < size_t > ( i ) ], v, true );

			statement& init = state.statements [ static_cast < size_t > ( state.lists [ static_cast < size_t > ( item.init ) ].items [ 0 ] ) ];

			if ( !later && init.kind == statement_kind::STEP && init.item.kind == step_kind::STORE && node_at ( state, init.item.target ).kind == node_kind::STORAGE && node_at ( state, init.item.target ).variable == v && !uses_variable ( state, init.item.value, v ) && init.variable < 0 ) {

				init.variable = v;

				continue;

			}

		}

		int32_t target = home;
		int32_t position = first;

		for ( int32_t at = home; at >= 0 && tree.in_loop [ static_cast < size_t > ( at ) ]; ) {

			int32_t owner = tree.parent_statement [ static_cast < size_t > ( at ) ];
			int32_t up = tree.parent_list [ static_cast < size_t > ( at ) ];

			if ( owner < 0 || up < 0 )
				break;

			target = up;

			for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( up ) ].items.count ( ); i++ ) {

				if ( state.lists [ static_cast < size_t > ( up ) ].items [ static_cast < size_t > ( i ) ] == owner )
					position = i;

			}

			at = up;

		}

		int32_t made = add_statement ( state, statement_kind::DECLARE );

		state.statements [ static_cast < size_t > ( made ) ].variable = v;
		state.statements [ static_cast < size_t > ( made ) ].address = state.statements [ static_cast < size_t > ( state.lists [ static_cast < size_t > ( target ) ].items [ static_cast < size_t > ( position ) ] ) ].address;
		state.lists [ static_cast < size_t > ( target ) ].items.insert ( static_cast < size_t > ( position ), made );
		tree.owner_list.push ( target );

	}

}

void decompiler::java::refine ( method_state& state ) {

	refine_list ( state, state.body );

	statement_list& body = state.lists [ static_cast < size_t > ( state.body ) ];
	int32_t last = last_real ( state, state.body, body.items.count ( ) );

	if ( last >= 0 && last == body.items.count ( ) - 1 ) {

		const statement& tail = state.statements [ static_cast < size_t > ( body.items [ static_cast < size_t > ( last ) ] ) ];

		if ( tail.kind == statement_kind::STEP && tail.item.kind == step_kind::RETURN && tail.item.value < 0 )
			body.items.remove_at ( static_cast < size_t > ( last ) );

	}

	int32_t first = first_real ( state, state.body );

	if ( state.is_ctor && first >= 0 ) {

		const statement& head = state.statements [ static_cast < size_t > ( state.lists [ static_cast < size_t > ( state.body ) ].items [ static_cast < size_t > ( first ) ] ) ];

		if ( head.kind == statement_kind::STEP && head.item.kind == step_kind::EXPRESSION && head.item.value >= 0 && node_at ( state, head.item.value ).kind == node_kind::CALL && node_at ( state, head.item.value ).call == call_kind::CONSTRUCT_SUPER && node_at ( state, head.item.value ).count == 0 )
			state.lists [ static_cast < size_t > ( state.body ) ].items.remove_at ( static_cast < size_t > ( first ) );

	}

	declare_variables ( state );

}
