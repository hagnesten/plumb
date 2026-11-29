#include "decompiler/java/simplify/simplify.h"
#include "decompiler/java/flow/flow.h"
#include "decompiler/java/webs/webs.h"
#include "decompiler/java/types/types.h"

bool decompiler::java::is_boolean_node ( const method_state& state, int32_t tree ) {

	if ( tree < 0 )
		return false;

	const node& item = node_at ( state, tree );

	switch ( item.kind ) {

		case node_kind::LOGIC_NOT:
		case node_kind::AND_ALSO:
		case node_kind::OR_ELSE:
		case node_kind::INSTANCE_OF:
			return true;

		case node_kind::BINARY:
			return is_comparison ( item.op ) || ( ( item.op == op_kind::AND || item.op == op_kind::OR || item.op == op_kind::XOR ) && is_boolean_node ( state, item.a ) && is_boolean_node ( state, item.b ) );

		case node_kind::STORAGE:

			if ( item.variable >= 0 && item.variable < state.variables.count ( ) )
				return state.variables [ static_cast < size_t > ( item.variable ) ].type.kind == type_kind::BOOLEAN && !state.variables [ static_cast < size_t > ( item.variable ) ].type.dims;

			return item.type.kind == type_kind::BOOLEAN && !item.type.dims;

		case node_kind::TERNARY:
			return is_boolean_node ( state, item.b ) && is_boolean_node ( state, item.c );

		case node_kind::INT:
			return item.type.kind == type_kind::BOOLEAN;

		default:
			return item.type.kind == type_kind::BOOLEAN && !item.type.dims;

	}

}

int32_t decompiler::java::negate ( method_state& state, int32_t condition ) {

	if ( condition < 0 )
		return condition;

	node item = node_at ( state, condition );

	switch ( item.kind ) {

		case node_kind::LOGIC_NOT:
			return item.a;

		case node_kind::BINARY:

			if ( is_comparison ( item.op ) ) {

				int32_t made = copy_node ( state, condition );

				node_at ( state, made ).op = flip_comparison ( item.op );

				return made;

			}

			break;

		case node_kind::AND_ALSO:
		case node_kind::OR_ELSE: {

			int32_t left = negate ( state, item.a );
			int32_t right = negate ( state, item.b );

			return make_logic ( state, item.kind == node_kind::OR_ELSE, left, right );

		}

		case node_kind::INT:

			if ( item.type.kind == type_kind::BOOLEAN ) {

				int32_t made = copy_node ( state, condition );

				node_at ( state, made ).value = item.value ? 0 : 1;

				return made;

			}

			break;

		default:
			break;

	}

	int32_t made = add_node ( state, node_kind::LOGIC_NOT );

	node_at ( state, made ).a = condition;
	node_at ( state, made ).type = kind_type ( type_kind::BOOLEAN );

	return made;

}

int32_t decompiler::java::make_logic ( method_state& state, bool both, int32_t a, int32_t b ) {

	int32_t made = add_node ( state, both ? node_kind::AND_ALSO : node_kind::OR_ELSE );

	node_at ( state, made ).a = a;
	node_at ( state, made ).b = b;
	node_at ( state, made ).type = kind_type ( type_kind::BOOLEAN );

	return made;

}

bool decompiler::java::same_guards ( const method_state& state, int32_t a, int32_t b ) {

	const base::list < int32_t >& x = state.guards [ static_cast < size_t > ( a ) ];
	const base::list < int32_t >& y = state.guards [ static_cast < size_t > ( b ) ];

	if ( x.count ( ) != y.count ( ) )
		return false;

	for ( int32_t i = 0; i < x.count ( ); i++ ) {

		if ( x [ static_cast < size_t > ( i ) ] != y [ static_cast < size_t > ( i ) ] )
			return false;

	}

	return true;

}

bool decompiler::java::merge_chains ( method_state& state ) {

	bool changed = false;

	for ( int32_t a = 0; a < state.blocks.count ( ); a++ ) {

		for ( int32_t guard = 0; guard < 10000; guard++ ) {

			block& item = block_at ( state, a );

			if ( item.absorbed || !item.reachable || ( item.exit != exit_kind::FALL && item.exit != exit_kind::JUMP ) )
				break;

			int32_t b = item.taken;

			if ( b <= 0 || b == a || block_at ( state, b ).absorbed || block_at ( state, b ).handler || state.preds [ static_cast < size_t > ( b ) ].count ( ) != 1 || !same_guards ( state, a, b ) )
				break;

			block next = block_at ( state, b );
			block& head = block_at ( state, a );

			for ( const step& entry : next.steps )
				head.steps.push ( entry );

			head.exit = next.exit;
			head.condition = next.condition;
			head.value = next.value;
			head.taken = next.taken;
			head.fall = next.fall;
			head.cases = next.cases;
			head.keys = next.keys;
			head.last_address = next.last_address;
			head.end = base::max ( head.end, next.end );
			block_at ( state, b ).absorbed = true;
			block_at ( state, b ).steps.clear ( );

			for ( base::list < int32_t >& list : state.preds ) {

				for ( int32_t& value : list ) {

					if ( value == b )
						value = a;

				}

			}

			state.preds [ static_cast < size_t > ( b ) ].clear ( );
			changed = true;

		}

	}

	if ( changed )
		build_edges ( state );

	return changed;

}

bool decompiler::java::collapse_conditions ( method_state& state ) {

	bool changed = false;

	for ( int32_t a = 0; a < state.blocks.count ( ); a++ ) {

		block& head = block_at ( state, a );

		if ( head.absorbed || !head.reachable || head.exit != exit_kind::BRANCH )
			continue;

		for ( int32_t side = 0; side < 2; side++ ) {

			int32_t t1 = block_at ( state, a ).taken;
			int32_t f1 = block_at ( state, a ).fall;
			int32_t inner = side == 0 ? f1 : t1;

			if ( inner <= 0 || inner == a || t1 == f1 )
				continue;

			const block& second = block_at ( state, inner );

			if ( second.absorbed || second.handler || second.exit != exit_kind::BRANCH || !second.steps.empty ( ) || state.preds [ static_cast < size_t > ( inner ) ].count ( ) != 1 || !same_guards ( state, a, inner ) )
				continue;

			int32_t c1 = block_at ( state, a ).condition;
			int32_t c2 = second.condition;
			int32_t t2 = second.taken;
			int32_t f2 = second.fall;
			int32_t made = -1;
			int32_t taken = -1;
			int32_t fall = -1;

			if ( t2 == inner || f2 == inner || t2 == a || f2 == a || t2 == f2 )
				continue;

			if ( side == 0 ) {

				if ( t2 == t1 ) {

					made = make_logic ( state, false, c1, c2 );
					taken = t1;
					fall = f2;

				} else if ( f2 == t1 ) {

					made = make_logic ( state, false, c1, negate ( state, c2 ) );
					taken = t1;
					fall = t2;

				}

			} else {

				if ( f2 == f1 ) {

					made = make_logic ( state, true, c1, c2 );
					taken = t2;
					fall = f1;

				} else if ( t2 == f1 ) {

					made = make_logic ( state, true, c1, negate ( state, c2 ) );
					taken = f2;
					fall = f1;

				}

			}

			if ( made < 0 )
				continue;

			block& fixed = block_at ( state, a );

			fixed.condition = made;
			fixed.taken = taken;
			fixed.fall = fall;
			fixed.last_address = block_at ( state, inner ).last_address;
			block_at ( state, inner ).absorbed = true;
			build_edges ( state );
			changed = true;
			side = -1;

		}

	}

	return changed;

}

bool decompiler::java::form_ternaries ( method_state& state ) {

	bool changed = false;

	for ( int32_t a = 0; a < state.blocks.count ( ); a++ ) {

		const block& head = block_at ( state, a );

		if ( head.absorbed || !head.reachable || head.exit != exit_kind::BRANCH )
			continue;

		int32_t t = head.taken;
		int32_t f = head.fall;

		if ( t <= 0 || f <= 0 || t == f || t == a || f == a )
			continue;

		const block& yes = block_at ( state, t );
		const block& no = block_at ( state, f );

		if ( yes.absorbed || no.absorbed || yes.handler || no.handler || yes.steps.count ( ) != 1 || no.steps.count ( ) != 1 )
			continue;

		if ( ( yes.exit != exit_kind::JUMP && yes.exit != exit_kind::FALL ) || ( no.exit != exit_kind::JUMP && no.exit != exit_kind::FALL ) || yes.taken != no.taken || yes.taken < 0 || yes.taken == a )
			continue;

		if ( state.preds [ static_cast < size_t > ( t ) ].count ( ) != 1 || state.preds [ static_cast < size_t > ( f ) ].count ( ) != 1 || !same_guards ( state, a, t ) || !same_guards ( state, a, f ) )
			continue;

		const step& x = yes.steps [ 0 ];
		const step& y = no.steps [ 0 ];

		if ( x.kind != step_kind::STORE || y.kind != step_kind::STORE || node_at ( state, x.target ).kind != node_kind::STORAGE || node_at ( state, y.target ).kind != node_kind::STORAGE )
			continue;

		const node& left = node_at ( state, x.target );
		const node& right = node_at ( state, y.target );

		if ( left.variable < 0 || left.variable != right.variable || !state.variables [ static_cast < size_t > ( left.variable ) ].temporary )
			continue;

		int32_t test = negate ( state, block_at ( state, a ).condition );
		int32_t made = add_node ( state, node_kind::TERNARY );
		node& item = node_at ( state, made );

		item.a = test;
		item.b = y.value;
		item.c = x.value;
		item.type = merge_type ( state, node_at ( state, x.value ).type, node_at ( state, y.value ).type );

		step entry = x;
		int32_t merge = yes.taken;

		entry.value = made;
		entry.address = block_at ( state, a ).last_address;

		block& fixed = block_at ( state, a );

		fixed.steps.push ( entry );
		fixed.exit = exit_kind::JUMP;
		fixed.taken = merge;
		fixed.fall = -1;
		fixed.condition = -1;
		block_at ( state, t ).absorbed = true;
		block_at ( state, f ).absorbed = true;
		build_edges ( state );
		changed = true;

	}

	return changed;

}

bool decompiler::java::effects_before ( const method_state& state, int32_t tree, int32_t variable, bool& found ) {

	if ( tree < 0 || found )
		return false;

	const node& item = node_at ( state, tree );

	if ( item.kind == node_kind::STORAGE ) {

		if ( item.variable == variable )
			found = true;

		return false;

	}

	if ( item.kind == node_kind::TERNARY ) {

		if ( effects_before ( state, item.a, variable, found ) )
			return true;

		if ( found )
			return false;

		if ( uses_variable ( state, item.b, variable ) || uses_variable ( state, item.c, variable ) ) {

			found = true;

			return true;

		}

		return has_effects ( state, item.b ) || has_effects ( state, item.c );

	}

	if ( item.kind == node_kind::AND_ALSO || item.kind == node_kind::OR_ELSE ) {

		if ( effects_before ( state, item.a, variable, found ) )
			return true;

		if ( found )
			return false;

		if ( uses_variable ( state, item.b, variable ) ) {

			found = true;

			return true;

		}

		return has_effects ( state, item.b );

	}

	if ( effects_before ( state, item.a, variable, found ) )
		return true;

	if ( found )
		return false;

	if ( effects_before ( state, item.b, variable, found ) )
		return true;

	if ( found )
		return false;

	if ( effects_before ( state, item.c, variable, found ) )
		return true;

	if ( found )
		return false;

	if ( item.kind == node_kind::ARRAY_LITERAL || item.kind == node_kind::CONCAT ) {

		if ( item.first >= 0 && item.first < state.groups.count ( ) ) {

			for ( int32_t part : state.groups [ static_cast < size_t > ( item.first ) ] ) {

				if ( effects_before ( state, part, variable, found ) )
					return true;

				if ( found )
					return false;

			}

		}

	} else {

		for ( int32_t i = 0; i < item.count; i++ ) {

			if ( effects_before ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], variable, found ) )
				return true;

			if ( found )
				return false;

		}

	}

	switch ( item.kind ) {

		case node_kind::CALL:
		case node_kind::NEW_OBJECT:
		case node_kind::ASSIGN:
		case node_kind::INCREMENT:
		case node_kind::DYNAMIC:
			return true;

		default:
			return false;

	}

}

int32_t decompiler::java::use_step ( const method_state& state, const block& item, int32_t from, int32_t variable ) {

	for ( int32_t j = from + 1; j < item.steps.count ( ); j++ ) {

		const step& entry = item.steps [ static_cast < size_t > ( j ) ];

		if ( uses_variable ( state, entry.value, variable ) )
			return j;

		if ( entry.target >= 0 && !( entry.kind == step_kind::STORE && node_at ( state, entry.target ).kind == node_kind::STORAGE ) && uses_variable ( state, entry.target, variable ) )
			return j;

	}

	if ( item.exit == exit_kind::BRANCH && uses_variable ( state, item.condition, variable ) )
		return item.steps.count ( );

	if ( ( item.exit == exit_kind::SWITCH || item.exit == exit_kind::RETURN || item.exit == exit_kind::THROW ) && uses_variable ( state, item.value, variable ) )
		return item.steps.count ( );

	return -1;

}

bool decompiler::java::can_move ( const method_state& state, const block& item, int32_t from, int32_t to, int32_t value ) {

	bool effects = has_effects ( state, value );
	bool memory = reads_memory ( state, value );

	for ( int32_t k = from + 1; k < to; k++ ) {

		const step& entry = item.steps [ static_cast < size_t > ( k ) ];

		if ( entry.kind != step_kind::STORE || node_at ( state, entry.target ).kind != node_kind::STORAGE ) {

			if ( effects || memory )
				return false;

			if ( entry.kind == step_kind::STORE || entry.kind == step_kind::EXPRESSION )
				continue;

			return false;

		}

		int32_t variable = node_at ( state, entry.target ).variable;

		if ( uses_variable ( state, value, variable ) )
			return false;

		if ( ( effects || memory ) && ( has_effects ( state, entry.value ) || ( effects && reads_memory ( state, entry.value ) ) ) )
			return false;

	}

	return true;

}

bool decompiler::java::inline_temps ( method_state& state ) {

	bool changed = false;

	auto find_use = [ & ] ( auto& self, int32_t tree, int32_t variable ) -> int32_t {

		if ( tree < 0 )
			return -1;

		const node& item = node_at ( state, tree );

		if ( item.kind == node_kind::STORAGE )
			return item.variable == variable ? tree : -1;

		int32_t found = self ( self, item.a, variable );

		if ( found < 0 )
			found = self ( self, item.b, variable );

		if ( found < 0 )
			found = self ( self, item.c, variable );

		if ( item.kind == node_kind::ARRAY_LITERAL || item.kind == node_kind::CONCAT ) {

			if ( item.first >= 0 && item.first < state.groups.count ( ) ) {

				for ( int32_t part : state.groups [ static_cast < size_t > ( item.first ) ] ) {

					if ( found < 0 )
						found = self ( self, part, variable );

				}

			}

			return found;

		}

		for ( int32_t i = 0; i < item.count && found < 0; i++ )
			found = self ( self, state.arguments [ static_cast < size_t > ( item.first + i ) ], variable );

		return found;

	};

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		if ( block_at ( state, b ).absorbed || !block_at ( state, b ).reachable )
			continue;

		for ( int32_t i = 0; i < block_at ( state, b ).steps.count ( ); i++ ) {

			const block& item = block_at ( state, b );
			step entry = item.steps [ static_cast < size_t > ( i ) ];

			if ( entry.kind != step_kind::STORE || node_at ( state, entry.target ).kind != node_kind::STORAGE || entry.value < 0 )
				continue;

			int32_t variable = node_at ( state, entry.target ).variable;

			if ( variable < 0 )
				continue;

			const variable_info& info = state.variables [ static_cast < size_t > ( variable ) ];

			if ( !info.temporary || info.defs != 1 || info.uses != 1 || uses_variable ( state, entry.value, variable ) || node_at ( state, entry.value ).kind == node_kind::CAUGHT )
				continue;

			int32_t j = use_step ( state, item, i, variable );

			if ( j < 0 || !can_move ( state, item, i, j, entry.value ) )
				continue;

			bool impure = has_effects ( state, entry.value ) || reads_memory ( state, entry.value );

			if ( impure ) {

				bool found = false;
				bool blocked = false;

				if ( j < item.steps.count ( ) ) {

					const step& user = item.steps [ static_cast < size_t > ( j ) ];

					if ( user.target >= 0 && !( user.kind == step_kind::STORE && node_at ( state, user.target ).kind == node_kind::STORAGE ) )
						blocked = effects_before ( state, user.target, variable, found );

					if ( !blocked && !found )
						blocked = effects_before ( state, user.value, variable, found );

				} else
					blocked = effects_before ( state, item.exit == exit_kind::BRANCH ? item.condition : item.value, variable, found );

				if ( blocked || !found )
					continue;

			}

			int32_t use = -1;

			if ( j < item.steps.count ( ) ) {

				const step& user = item.steps [ static_cast < size_t > ( j ) ];

				if ( user.target >= 0 && !( user.kind == step_kind::STORE && node_at ( state, user.target ).kind == node_kind::STORAGE ) )
					use = find_use ( find_use, user.target, variable );

				if ( use < 0 )
					use = find_use ( find_use, user.value, variable );

			} else
				use = find_use ( find_use, item.exit == exit_kind::BRANCH ? item.condition : item.value, variable );

			if ( use < 0 )
				continue;

			node replacement = node_at ( state, entry.value );

			if ( replacement.type.kind == type_kind::UNKNOWN && !replacement.type.dims )
				replacement.type = node_at ( state, use ).type;

			node_at ( state, use ) = replacement;
			block_at ( state, b ).steps.remove_at ( static_cast < size_t > ( i ) );
			state.variables [ static_cast < size_t > ( variable ) ].defs = 0;
			state.variables [ static_cast < size_t > ( variable ) ].uses = 0;
			changed = true;
			i = -1;

		}

	}

	return changed;

}

bool decompiler::java::drop_dead ( method_state& state ) {

	bool changed = false;

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		block& item = block_at ( state, b );

		if ( item.absorbed || !item.reachable )
			continue;

		for ( int32_t i = 0; i < item.steps.count ( ); i++ ) {

			step& entry = item.steps [ static_cast < size_t > ( i ) ];

			if ( entry.kind != step_kind::STORE || node_at ( state, entry.target ).kind != node_kind::STORAGE )
				continue;

			int32_t variable = node_at ( state, entry.target ).variable;

			if ( variable < 0 )
				continue;

			const variable_info& info = state.variables [ static_cast < size_t > ( variable ) ];

			if ( !info.temporary || info.uses != 0 || info.defs == 0 )
				continue;

			if ( entry.value >= 0 && has_effects ( state, entry.value ) && node_at ( state, entry.value ).kind != node_kind::UNINIT ) {

				entry.kind = step_kind::EXPRESSION;
				entry.target = -1;

			} else {

				item.steps.remove_at ( static_cast < size_t > ( i ) );
				i--;

			}

			changed = true;

		}

	}

	return changed;

}

bool decompiler::java::thread_jumps ( method_state& state ) {

	bool changed = false;
	int32_t count = state.blocks.count ( );

	auto final_target = [ & ] ( int32_t start ) {

		int32_t at = start;

		for ( int32_t guard = 0; guard < 64 && at > 0; guard++ ) {

			const block& item = block_at ( state, at );

			if ( item.absorbed || item.handler || !item.steps.empty ( ) || ( item.exit != exit_kind::JUMP && item.exit != exit_kind::FALL ) || item.taken < 0 || item.taken == at )
				break;

			at = item.taken;

		}

		return at;

	};

	for ( int32_t b = 0; b < count; b++ ) {

		block& item = block_at ( state, b );

		if ( item.absorbed )
			continue;

		auto retarget = [ & ] ( int32_t& target ) {

			if ( target <= 0 )
				return;

			int32_t moved = final_target ( target );

			if ( moved != target && moved != b ) {

				target = moved;
				changed = true;

			}

		};

		switch ( item.exit ) {

			case exit_kind::FALL:
			case exit_kind::JUMP:
				retarget ( item.taken );
				break;

			case exit_kind::BRANCH:
				retarget ( item.taken );
				retarget ( item.fall );
				break;

			case exit_kind::SWITCH:

				for ( int32_t& target : item.cases )
					retarget ( target );

				retarget ( item.fall );

				break;

			default:
				break;

		}

	}

	if ( changed )
		build_edges ( state );

	return changed;

}

void decompiler::java::simplify_flow ( method_state& state ) {

	for ( int32_t round = 0; round < 200; round++ ) {

		bool changed = false;

		build_edges ( state );
		changed = thread_jumps ( state ) || changed;
		changed = merge_chains ( state ) || changed;
		changed = collapse_conditions ( state ) || changed;
		changed = form_ternaries ( state ) || changed;
		count_variables ( state );
		changed = inline_temps ( state ) || changed;
		count_variables ( state );
		changed = drop_dead ( state ) || changed;
		count_variables ( state );

		if ( !changed )
			break;

	}

	build_edges ( state );

}
