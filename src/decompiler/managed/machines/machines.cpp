#include "decompiler/managed/machines/machines.h"
#include "decompiler/managed/attributes/attributes.h"
#include "decompiler/managed/types/types.h"
#include "decompiler/managed/body/body.h"
#include "decompiler/managed/walk/walk.h"
#include "decompiler/managed/idioms/idioms.h"
#include "decompiler/managed/refine/refine.h"
#include "decompiler/managed/expressions/expressions.h"
#include "base/strings/strings.h"

decompiler::managed::machine_kind decompiler::managed::machine_of ( const loader::clr::model& source, int32_t method, int32_t& move ) {

	move = -1;

	if ( method < 0 || method >= source.methods.count ( ) )
		return machine_kind::NONE;

	const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( method ) ];
	uint32_t token = 0x06000000u | static_cast < uint32_t > ( method + 1 );
	machine_kind kind = machine_kind::ASYNC;
	int32_t type = attribute_argument_type ( source, token, "System.Runtime.CompilerServices", "AsyncStateMachineAttribute" );

	if ( type < 0 ) {

		kind = machine_kind::ITERATOR;
		type = attribute_argument_type ( source, token, "System.Runtime.CompilerServices", "IteratorStateMachineAttribute" );

	}

	if ( type < 0 && info.owner >= 0 ) {

		const char* name = source.string ( info.name );

		for ( int32_t t = 0; t < source.types.count ( ) && type < 0; t++ ) {

			const char* nested = source.string ( source.types [ static_cast < size_t > ( t ) ].name );

			if ( source.types [ static_cast < size_t > ( t ) ].enclosing != info.owner || nested [ 0 ] != '<' )
				continue;

			int32_t i = 0;

			while ( name [ i ] && nested [ i + 1 ] == name [ i ] )
				i++;

			if ( !name [ i ] && starts_utf8 ( nested + i + 1, ">d__" ) )
				type = t;

		}

		if ( type >= 0 ) {

			kind = machine_kind::NONE;

			for ( const loader::clr::field_info& field : source.fields ) {

				if ( field.owner != type )
					continue;

				if ( same_text_utf8 ( source.string ( field.name ), "<>t__builder" ) )
					kind = machine_kind::ASYNC;
				else if ( same_text_utf8 ( source.string ( field.name ), "<>2__current" ) && kind == machine_kind::NONE )
					kind = machine_kind::ITERATOR;

			}

		}

	}

	if ( type < 0 || kind == machine_kind::NONE )
		return machine_kind::NONE;

	for ( int32_t m = 0; m < source.methods.count ( ); m++ ) {

		const loader::clr::method_info& item = source.methods [ static_cast < size_t > ( m ) ];

		if ( item.owner == type && item.body && ( same_text_utf8 ( source.string ( item.name ), "MoveNext" ) || ( starts_utf8 ( source.string ( item.name ), "System." ) && same_text_utf8 ( source.string ( item.name ) + base::text_length ( source.string ( item.name ) ) - 9, ".MoveNext" ) ) ) )
			move = m;

	}

	return move >= 0 ? kind : machine_kind::NONE;

}

bool decompiler::managed::self_field ( const method_state& state, int32_t node, const char* name ) {

	if ( node < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind == node_kind::ADDRESS )
		return self_field ( state, item.a, name );

	return item.kind == node_kind::FIELD && item.a >= 0 && state.nodes [ static_cast < size_t > ( item.a ) ].kind == node_kind::SELF && same_text_utf8 ( item.member.name, name );

}

bool decompiler::managed::self_field_prefix ( const method_state& state, int32_t node, const char* prefix ) {

	if ( node < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind == node_kind::ADDRESS )
		return self_field_prefix ( state, item.a, prefix );

	return item.kind == node_kind::FIELD && item.a >= 0 && state.nodes [ static_cast < size_t > ( item.a ) ].kind == node_kind::SELF && starts_utf8 ( item.member.name, prefix );

}

bool decompiler::managed::state_value ( const method_state& state, int32_t node, int64_t local ) {

	if ( node < 0 )
		return false;

	if ( local >= 0 && is_variable ( state, node, node_kind::LOCAL, local ) )
		return true;

	return self_field ( state, node, "<>1__state" );

}

bool decompiler::managed::state_test ( const method_state& state, int32_t condition, int64_t local, int64_t value, bool& result ) {

	if ( condition < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( condition ) ];

	if ( item.kind == node_kind::LOGIC_NOT ) {

		if ( !state_test ( state, item.a, local, value, result ) )
			return false;

		result = !result;

		return true;

	}

	if ( ( item.kind == node_kind::AND_ALSO || item.kind == node_kind::OR_ELSE ) ) {

		bool left = false;
		bool right = false;

		if ( !state_test ( state, item.a, local, value, left ) || !state_test ( state, item.b, local, value, right ) )
			return false;

		result = item.kind == node_kind::AND_ALSO ? left && right : left || right;

		return true;

	}

	if ( state_value ( state, condition, local ) ) {

		result = value != 0;

		return true;

	}

	if ( item.kind != node_kind::COMPARE )
		return false;

	int32_t variable = item.a;
	int32_t constant = item.b;
	op_kind op = item.op;

	if ( !state_value ( state, variable, local ) ) {

		variable = item.b;
		constant = item.a;
		op = swapped ( op );

	}

	if ( !state_value ( state, variable, local ) || constant < 0 || state.nodes [ static_cast < size_t > ( constant ) ].kind != node_kind::INT )
		return false;

	int64_t k = state.nodes [ static_cast < size_t > ( constant ) ].value;

	switch ( op ) {

		case op_kind::EQ:
			result = value == k;
			return true;

		case op_kind::NE:
			result = value != k;
			return true;

		case op_kind::LT:
			result = value < k;
			return true;

		case op_kind::LE:
			result = value <= k;
			return true;

		case op_kind::GT:
			result = value > k;
			return true;

		case op_kind::GE:
			result = value >= k;
			return true;

		default:
			return false;

	}

}

int32_t decompiler::managed::follow_dispatch ( const method_state& state, int32_t block, int64_t local, int64_t value, int32_t depth ) {

	if ( block < 0 || depth > 32 )
		return block;

	const il_block& item = state.blocks [ static_cast < size_t > ( block ) ];

	if ( depth > 0 && !item.steps.empty ( ) )
		return block;

	if ( item.exit == exit_kind::BRANCH ) {

		bool result = false;

		if ( !state_test ( state, item.condition, local, value, result ) )
			return block;

		return follow_dispatch ( state, result ? item.taken : item.fall, local, value, depth + 1 );

	}

	if ( item.exit == exit_kind::SWITCH && item.value >= 0 ) {

		int32_t switched = item.value;
		int64_t shift = 0;
		const il_node& node = state.nodes [ static_cast < size_t > ( switched ) ];

		if ( node.kind == node_kind::BINARY && ( node.op == op_kind::SUB || node.op == op_kind::ADD ) && node.b >= 0 && state.nodes [ static_cast < size_t > ( node.b ) ].kind == node_kind::INT ) {

			shift = node.op == op_kind::SUB ? state.nodes [ static_cast < size_t > ( node.b ) ].value : -state.nodes [ static_cast < size_t > ( node.b ) ].value;
			switched = node.a;

		}

		if ( !state_value ( state, switched, local ) )
			return block;

		int64_t index = value - shift;
		int32_t target = index >= 0 && index < item.cases.count ( ) ? item.cases [ static_cast < size_t > ( index ) ] : item.fall;

		return follow_dispatch ( state, target, local, value, depth + 1 );

	}

	if ( depth > 0 && ( item.exit == exit_kind::JUMP || item.exit == exit_kind::FALL ) && item.entry_depth <= 0 && item.taken >= 0 && item.scope == state.blocks [ static_cast < size_t > ( item.taken ) ].scope )
		return follow_dispatch ( state, item.taken, local, value, depth + 1 );

	return block;

}

bool decompiler::managed::fold_state_branches ( method_state& state, int64_t local, int64_t value ) {

	bool changed = false;

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		il_block& item = state.blocks [ static_cast < size_t > ( b ) ];

		if ( item.absorbed || !item.simulated || ( item.exit != exit_kind::BRANCH && item.exit != exit_kind::SWITCH ) )
			continue;

		int32_t target = -1;

		if ( item.exit == exit_kind::BRANCH ) {

			bool result = false;

			if ( !state_test ( state, item.condition, local, value, result ) )
				continue;

			target = result ? item.taken : item.fall;

		} else {

			int32_t chosen = follow_dispatch ( state, b, local, value, 0 );

			if ( chosen == b )
				continue;

			const il_block& head = state.blocks [ static_cast < size_t > ( b ) ];
			int32_t switched = head.value;
			int64_t shift = 0;
			const il_node& node = state.nodes [ static_cast < size_t > ( switched ) ];

			if ( node.kind == node_kind::BINARY && node.b >= 0 && state.nodes [ static_cast < size_t > ( node.b ) ].kind == node_kind::INT )
				shift = node.op == op_kind::SUB ? state.nodes [ static_cast < size_t > ( node.b ) ].value : -state.nodes [ static_cast < size_t > ( node.b ) ].value;

			int64_t index = value - shift;

			target = index >= 0 && index < head.cases.count ( ) ? head.cases [ static_cast < size_t > ( index ) ] : head.fall;

		}

		il_block& fixed = state.blocks [ static_cast < size_t > ( b ) ];

		fixed.exit = exit_kind::JUMP;
		fixed.taken = target;
		fixed.fall = -1;
		fixed.condition = -1;
		fixed.value = -1;
		fixed.cases.clear ( );
		changed = true;

	}

	return changed;

}

void decompiler::managed::dissolve_region ( method_state& state, int32_t region ) {

	il_region& item = state.regions [ static_cast < size_t > ( region ) ];
	int32_t scope = item.try_scope;
	int32_t parent = state.scopes [ static_cast < size_t > ( scope ) ].parent;

	for ( il_block& block : state.blocks ) {

		bool handled = false;

		for ( int32_t handler : item.handlers ) {

			const il_scope& part = state.scopes [ static_cast < size_t > ( handler ) ];

			handled = handled || scope_within ( state, block.scope, handler ) || ( part.filter >= 0 && scope_within ( state, block.scope, part.filter ) );

		}

		if ( handled ) {

			block.absorbed = true;

			continue;

		}

		if ( block.scope == scope ) {

			block.scope = parent;

			if ( block.exit == exit_kind::LEAVE )
				block.exit = exit_kind::JUMP;

		}

	}

	for ( il_scope& other : state.scopes ) {

		if ( other.parent == scope )
			other.parent = parent;

	}

	state.scopes [ static_cast < size_t > ( scope ) ].entry = -1;

	for ( int32_t handler : item.handlers ) {

		state.scopes [ static_cast < size_t > ( handler ) ].entry = -1;

		if ( state.scopes [ static_cast < size_t > ( handler ) ].filter >= 0 )
			state.scopes [ static_cast < size_t > ( state.scopes [ static_cast < size_t > ( handler ) ].filter ) ].entry = -1;

	}

}

bool decompiler::managed::tree_calls ( const method_state& state, int32_t node, const char* name, int32_t depth ) {

	return find_call ( state, node, name, depth ) >= 0;

}

int32_t decompiler::managed::find_call ( const method_state& state, int32_t node, const char* name, int32_t depth ) {

	if ( node < 0 || depth > 100 )
		return -1;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind == node_kind::CALL && same_text_utf8 ( item.member.name, name ) )
		return node;

	int32_t found = find_call ( state, item.a, name, depth + 1 );

	if ( found < 0 )
		found = find_call ( state, item.b, name, depth + 1 );

	if ( found < 0 )
		found = find_call ( state, item.c, name, depth + 1 );

	for ( int32_t i = 0; i < item.count && found < 0; i++ )
		found = find_call ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], name, depth + 1 );

	return found;

}

bool decompiler::managed::block_calls ( const method_state& state, int32_t block, const char* name, int32_t depth ) {

	if ( block < 0 || depth > 3 )
		return false;

	const il_block& item = state.blocks [ static_cast < size_t > ( block ) ];

	for ( const il_step& step : item.steps ) {

		if ( tree_calls ( state, step.value, name, 0 ) || tree_calls ( state, step.target, name, 0 ) )
			return true;

	}

	if ( item.exit == exit_kind::JUMP || item.exit == exit_kind::FALL || item.exit == exit_kind::LEAVE )
		return block_calls ( state, item.taken, name, depth + 1 );

	return false;

}

bool decompiler::managed::rewrite_awaits ( method_state& state ) {

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		const il_block& item = state.blocks [ static_cast < size_t > ( b ) ];

		if ( item.absorbed || !item.simulated || item.exit != exit_kind::BRANCH || item.condition < 0 )
			continue;

		int32_t test = item.condition;
		bool negated = false;

		if ( state.nodes [ static_cast < size_t > ( test ) ].kind == node_kind::LOGIC_NOT ) {

			test = state.nodes [ static_cast < size_t > ( test ) ].a;
			negated = true;

		}

		if ( !call_named ( state, test, "get_IsCompleted", 0 ) )
			continue;

		int32_t awaiter = call_receiver ( state, test );

		if ( awaiter < 0 || state.nodes [ static_cast < size_t > ( awaiter ) ].kind != node_kind::LOCAL )
			continue;

		int64_t local = state.nodes [ static_cast < size_t > ( awaiter ) ].value;
		int32_t completed = negated ? item.fall : item.taken;
		int32_t suspend = negated ? item.taken : item.fall;

		if ( !block_calls ( state, suspend, "AwaitUnsafeOnCompleted", 0 ) && !block_calls ( state, suspend, "AwaitOnCompleted", 0 ) )
			continue;

		int32_t source = -1;
		int32_t position = -1;

		for ( int32_t i = item.steps.count ( ) - 1; i >= 0 && position < 0; i-- ) {

			const il_step& step = item.steps [ static_cast < size_t > ( i ) ];

			if ( step.kind == step_kind::STORE && is_variable ( state, step.target, node_kind::LOCAL, local ) && call_named ( state, step.value, "GetAwaiter", 0 ) ) {

				position = i;
				source = call_receiver ( state, step.value );

			}

		}

		if ( position < 0 || source < 0 )
			continue;

		int32_t result = -1;
		int32_t at = completed;

		for ( int32_t guard = 0; at >= 0 && guard < 4 && result < 0; guard++ ) {

			const il_block& next = state.blocks [ static_cast < size_t > ( at ) ];

			for ( const il_step& step : next.steps ) {

				int32_t found = find_call ( state, step.value, "GetResult", 0 );

				if ( found >= 0 && is_variable ( state, call_receiver ( state, found ), node_kind::LOCAL, local ) ) {

					result = found;

					break;

				}

			}

			if ( result < 0 && next.steps.empty ( ) && ( next.exit == exit_kind::JUMP || next.exit == exit_kind::FALL ) )
				at = next.taken;
			else
				break;

		}

		if ( result < 0 )
			continue;

		il_node& call = state.nodes [ static_cast < size_t > ( result ) ];

		call.kind = node_kind::AWAIT;
		call.a = source;
		call.b = -1;
		call.c = -1;
		call.count = 0;
		call.shape = call_shape::PLAIN;

		il_block& fixed = state.blocks [ static_cast < size_t > ( b ) ];

		fixed.steps.remove_at ( static_cast < size_t > ( position ) );
		fixed.exit = exit_kind::JUMP;
		fixed.taken = completed;
		fixed.fall = -1;
		fixed.condition = -1;

	}

	return true;

}

bool decompiler::managed::rewrite_results ( method_state& state ) {

	for ( il_block& item : state.blocks ) {

		if ( item.absorbed || !item.simulated )
			continue;

		for ( int32_t i = 0; i < item.steps.count ( ); i++ ) {

			const il_step& step = item.steps [ static_cast < size_t > ( i ) ];

			if ( step.kind != step_kind::EXPRESSION || !call_named ( state, step.value, "SetResult", -1 ) || !self_field ( state, call_receiver ( state, step.value ), "<>t__builder" ) )
				continue;

			const il_node& call = state.nodes [ static_cast < size_t > ( step.value ) ];

			item.value = call.count ? state.arguments [ static_cast < size_t > ( call.first ) ] : -1;

			while ( item.steps.count ( ) > i )
				item.steps.remove_at ( static_cast < size_t > ( item.steps.count ( ) - 1 ) );

			item.exit = exit_kind::RETURN;
			item.taken = -1;
			item.fall = -1;
			item.condition = -1;

			break;

		}

	}

	return true;

}

bool decompiler::managed::rewrite_yields ( method_state& state, int64_t local ) {

	base::list < int32_t > targets;
	base::list < int32_t > blocks;

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		const il_block& item = state.blocks [ static_cast < size_t > ( b ) ];

		if ( item.absorbed || !item.simulated || item.exit != exit_kind::RETURN || item.value < 0 )
			continue;

		const il_node& value = state.nodes [ static_cast < size_t > ( item.value ) ];

		if ( ( value.kind != node_kind::BOOL && value.kind != node_kind::INT ) || !value.value )
			continue;

		int64_t next = -1;

		for ( const il_step& step : item.steps ) {

			if ( step.kind == step_kind::STORE && self_field ( state, step.target, "<>1__state" ) && step.value >= 0 && state.nodes [ static_cast < size_t > ( step.value ) ].kind == node_kind::INT )
				next = state.nodes [ static_cast < size_t > ( step.value ) ].value;

		}

		if ( next < 0 )
			return false;

		int32_t resume = follow_dispatch ( state, 0, local, next, 0 );

		if ( resume <= 0 )
			return false;

		blocks.push ( b );
		targets.push ( resume );

	}

	for ( int32_t k = 0; k < blocks.count ( ); k++ ) {

		il_block& item = state.blocks [ static_cast < size_t > ( blocks [ k ] ) ];
		bool yielded = false;

		for ( int32_t i = item.steps.count ( ) - 1; i >= 0; i-- ) {

			il_step& step = item.steps [ static_cast < size_t > ( i ) ];

			if ( step.kind == step_kind::STORE && self_field ( state, step.target, "<>2__current" ) ) {

				step.kind = step_kind::YIELD_RETURN;
				step.target = -1;
				yielded = true;

			}

		}

		if ( !yielded )
			return false;

		item.exit = exit_kind::JUMP;
		item.taken = targets [ k ];
		item.value = -1;

	}

	return true;

}

void decompiler::managed::drop_machinery ( method_state& state, int64_t local ) {

	for ( il_block& item : state.blocks ) {

		for ( int32_t i = item.steps.count ( ) - 1; i >= 0; i-- ) {

			const il_step& step = item.steps [ static_cast < size_t > ( i ) ];

			if ( step.kind != step_kind::STORE )
				continue;

			if ( self_field ( state, step.target, "<>1__state" ) || ( local >= 0 && is_variable ( state, step.target, node_kind::LOCAL, local ) ) || self_field_prefix ( state, step.target, "<>u__" ) || self_field ( state, step.target, "<>t__builder" ) )
				item.steps.remove_at ( static_cast < size_t > ( i ) );

		}

	}

}

bool decompiler::managed::rewrite_machine ( method_state& state ) {

	int64_t local = -1;

	if ( state.blocks.empty ( ) )
		return false;

	for ( const il_step& step : state.blocks [ 0 ].steps ) {

		if ( step.kind == step_kind::STORE && step.target >= 0 && state.nodes [ static_cast < size_t > ( step.target ) ].kind == node_kind::LOCAL && self_field ( state, step.value, "<>1__state" ) )
			local = state.nodes [ static_cast < size_t > ( step.target ) ].value;

	}

	if ( state.machine == machine_kind::ASYNC ) {

		for ( int32_t r = 0; r < state.regions.count ( ); r++ ) {

			const il_region& region = state.regions [ static_cast < size_t > ( r ) ];
			bool outer = false;

			for ( int32_t handler : region.handlers ) {

				const il_scope& scope = state.scopes [ static_cast < size_t > ( handler ) ];

				if ( scope.kind != scope_kind::CATCH || scope.entry < 0 )
					continue;

				for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

					if ( scope_within ( state, state.blocks [ static_cast < size_t > ( b ) ].scope, handler ) && block_calls ( state, b, "SetException", 3 ) )
						outer = true;

				}

			}

			if ( outer ) {

				dissolve_region ( state, r );

				break;

			}

		}

		rewrite_results ( state );
		rewrite_awaits ( state );
		fold_state_branches ( state, local, -1 );

	} else {

		if ( !state.regions.empty ( ) || !rewrite_yields ( state, local ) )
			return false;

		int32_t start = follow_dispatch ( state, 0, local, 0, 0 );
		il_block& entry = state.blocks [ 0 ];

		if ( start > 0 ) {

			entry.exit = exit_kind::JUMP;
			entry.taken = start;
			entry.fall = -1;
			entry.condition = -1;
			entry.cases.clear ( );

		}

	}

	drop_machinery ( state, local );

	return true;

}

void decompiler::managed::propagate_copies ( method_state& state, int32_t list, int32_t depth ) {

	if ( list < 0 || depth > 100 )
		return;

	base::list < int32_t > inner;

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		child_lists ( state, state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ], inner );

		base::list < int32_t > copy = inner;

		for ( int32_t child : copy )
			propagate_copies ( state, child, depth + 1 );

	}

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		int32_t first = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ];
		int64_t local = -1;
		int32_t value = -1;

		if ( hidden_label ( state, first ) || !local_store_of ( state, first, local, value ) )
			continue;

		int32_t next_at = next_real ( state, list, i );

		if ( next_at < 0 )
			continue;

		int32_t second = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( next_at ) ];
		const cs_statement& use = state.statements [ static_cast < size_t > ( second ) ];

		if ( use.kind != statement_kind::STEP || use.step.value < 0 || method_count ( state, node_kind::LOCAL, local ) != 2 || node_count ( state, use.step.value, node_kind::LOCAL, local, 0 ) != 1 || node_count ( state, use.step.target, node_kind::LOCAL, local, 0 ) )
			continue;

		bool direct = is_variable ( state, use.step.value, node_kind::LOCAL, local );

		if ( !direct && state.nodes [ static_cast < size_t > ( value ) ].kind != node_kind::AWAIT && !pure_tree ( state, value, 0 ) )
			continue;

		if ( direct )
			state.statements [ static_cast < size_t > ( second ) ].step.value = value;
		else {

			int32_t found = find_variable ( state, use.step.value, node_kind::LOCAL, local, 0 );

			if ( found < 0 )
				continue;

			replace_node ( state, state.statements [ static_cast < size_t > ( second ) ].step.value, found, value, 0 );

		}

		state.lists [ static_cast < size_t > ( list ) ].items.remove_at ( static_cast < size_t > ( i ) );
		i--;

	}

}

void decompiler::managed::finish_machine ( method_state& state ) {

	propagate_copies ( state, state.body, 0 );
	refine ( state, state.body );

	if ( state.machine != machine_kind::ITERATOR || state.body < 0 )
		return;

	int32_t last = last_real ( state, state.body );

	if ( last >= 0 && state.statements [ static_cast < size_t > ( last ) ].kind == statement_kind::STEP && state.statements [ static_cast < size_t > ( last ) ].step.kind == step_kind::YIELD_BREAK )
		remove_item ( state, state.body, last );

}
