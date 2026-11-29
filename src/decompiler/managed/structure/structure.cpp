#include "decompiler/managed/structure/structure.h"
#include "decompiler/managed/expressions/expressions.h"
#include "decompiler/managed/flow/flow.h"
#include "decompiler/managed/body/body.h"
#include "decompiler/managed/filters/filters.h"

bool decompiler::managed::tree_has ( const method_state& state, int32_t tree, node_kind kind ) {

	if ( tree < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( tree ) ];

	if ( item.kind == kind )
		return true;

	if ( tree_has ( state, item.a, kind ) || tree_has ( state, item.b, kind ) || ( item.kind != node_kind::NEW_OBJECT && item.kind != node_kind::NEW_ARRAY && tree_has ( state, item.c, kind ) ) )
		return true;

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( tree_has ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], kind ) )
			return true;

	}

	return false;

}

void decompiler::managed::emit_simple ( method_state& state, int32_t list, statement_kind kind, uint64_t address ) {

	int32_t made = add_statement ( state, kind );

	state.statements [ static_cast < size_t > ( made ) ].address = address;
	append ( state, list, made );

}

bool decompiler::managed::tail_copyable ( const method_state& state, int32_t block, int32_t steps, int32_t depth ) {

	if ( block < 0 || depth > 3 )
		return false;

	const il_block& item = state.blocks [ static_cast < size_t > ( block ) ];
	const il_scope& here = state.scopes [ static_cast < size_t > ( state.emit_scope ) ];

	if ( item.absorbed || !item.simulated || item.entry_depth > 0 || item.entry_value >= 0 || is_scope_entry ( state, block ) )
		return false;

	if ( here.kind == scope_kind::FINALLY || here.kind == scope_kind::FAULT || here.kind == scope_kind::FILTER )
		return false;

	steps += item.steps.count ( );

	if ( steps > 3 )
		return false;

	if ( item.exit == exit_kind::RETURN ) {

		if ( item.scope != state.emit_scope )
			return steps == 0 && pure_node ( state, item.value ) && scope_within ( state, state.emit_scope, item.scope );

		return true;

	}

	if ( item.exit == exit_kind::THROW || item.exit == exit_kind::RETHROW )
		return item.scope == state.emit_scope && item.exit == exit_kind::THROW;

	if ( ( item.exit == exit_kind::JUMP || item.exit == exit_kind::FALL ) && item.taken >= 0 && state.blocks [ static_cast < size_t > ( item.taken ) ].scope == item.scope )
		return tail_copyable ( state, item.taken, steps, depth + 1 );

	return false;

}

void decompiler::managed::copy_tail ( method_state& state, int32_t list, int32_t block, int32_t depth ) {

	for ( int32_t guard = 0; block >= 0 && guard < 4; guard++ ) {

		const il_block& item = state.blocks [ static_cast < size_t > ( block ) ];

		for ( int32_t i = 0; i < item.steps.count ( ); i++ ) {

			int32_t made = add_statement ( state, statement_kind::STEP );
			cs_statement& entry = state.statements [ static_cast < size_t > ( made ) ];

			entry.step = state.blocks [ static_cast < size_t > ( block ) ].steps [ static_cast < size_t > ( i ) ];
			entry.address = entry.step.address;
			append ( state, list, made );

		}

		const il_block& done = state.blocks [ static_cast < size_t > ( block ) ];

		if ( done.exit == exit_kind::RETURN || done.exit == exit_kind::THROW || done.exit == exit_kind::RETHROW ) {

			int32_t made = add_statement ( state, statement_kind::STEP );
			cs_statement& entry = state.statements [ static_cast < size_t > ( made ) ];

			entry.step.kind = done.exit == exit_kind::RETURN ? ( state.machine == machine_kind::ITERATOR ? step_kind::YIELD_BREAK : step_kind::RETURN ) : ( done.exit == exit_kind::THROW ? step_kind::THROW : step_kind::RETHROW );
			entry.step.value = state.machine == machine_kind::ITERATOR ? -1 : done.value;
			entry.step.address = done.last_address;
			entry.address = done.last_address;
			append ( state, list, made );

			return;

		}

		state.emitted [ static_cast < size_t > ( block ) ] = 1;
		block = done.taken;

	}

}

void decompiler::managed::emit_goto ( method_state& state, int32_t list, int32_t target, uint64_t address ) {

	if ( tail_copyable ( state, target, 0, 0 ) ) {

		state.emitted [ static_cast < size_t > ( target ) ] = 1;
		copy_tail ( state, list, target, 0 );

		return;

	}

	int32_t made = add_statement ( state, statement_kind::GOTO );

	state.statements [ static_cast < size_t > ( made ) ].block = target;
	state.statements [ static_cast < size_t > ( made ) ].address = address;
	state.labeled [ static_cast < size_t > ( target ) ] = 1;
	append ( state, list, made );

}

int32_t decompiler::managed::innermost_loop ( const method_state& state ) {

	for ( int32_t i = state.contexts_open.count ( ) - 1; i >= 0; i-- ) {

		const flow_context& item = state.contexts_open [ static_cast < size_t > ( i ) ];

		if ( item.kind == context_kind::LOOP )
			return i;

	}

	return -1;

}

int32_t decompiler::managed::flow_to ( method_state& state, int32_t target, int32_t follow, int32_t list, uint64_t address ) {

	if ( target < 0 || target == follow )
		return -1;

	int32_t open = state.contexts_open.count ( );

	if ( open ) {

		const flow_context& inner = state.contexts_open [ static_cast < size_t > ( open - 1 ) ];

		if ( inner.follow == target ) {

			emit_simple ( state, list, statement_kind::BREAK, address );

			return -1;

		}

		if ( inner.kind == context_kind::SWITCH && inner.header >= 0 ) {

			const il_block& head = state.blocks [ static_cast < size_t > ( inner.header ) ];
			bool listed = head.fall == target;

			for ( int32_t value : head.cases )
				listed = listed || value == target;

			if ( listed ) {

				emit_goto ( state, list, target, address );

				return -1;

			}

		}

	}

	int32_t loop = innermost_loop ( state );

	if ( loop >= 0 && state.contexts_open [ static_cast < size_t > ( loop ) ].header == target ) {

		emit_simple ( state, list, statement_kind::CONTINUE, address );

		return -1;

	}

	for ( int32_t i = 0; i < open; i++ ) {

		const flow_context& item = state.contexts_open [ static_cast < size_t > ( i ) ];

		if ( item.follow == target || ( item.kind == context_kind::LOOP && item.header == target ) ) {

			emit_goto ( state, list, target, address );

			return -1;

		}

	}

	return target;

}

void decompiler::managed::emit_steps ( method_state& state, int32_t block, int32_t list ) {

	const il_block& item = state.blocks [ static_cast < size_t > ( block ) ];
	int32_t label = add_statement ( state, statement_kind::LABEL );

	state.statements [ static_cast < size_t > ( label ) ].block = block;
	state.statements [ static_cast < size_t > ( label ) ].address = item.address;
	append ( state, list, label );

	for ( int32_t i = 0; i < state.blocks [ static_cast < size_t > ( block ) ].steps.count ( ); i++ ) {

		int32_t made = add_statement ( state, statement_kind::STEP );
		cs_statement& entry = state.statements [ static_cast < size_t > ( made ) ];

		entry.step = state.blocks [ static_cast < size_t > ( block ) ].steps [ static_cast < size_t > ( i ) ];
		entry.address = entry.step.address;
		append ( state, list, made );

	}

}

int32_t decompiler::managed::valid_merge ( const method_state& state, int32_t block, int32_t scope ) {

	int32_t merge = state.ipdom [ static_cast < size_t > ( block ) ];

	if ( merge < 0 || !scope_within ( state, state.blocks [ static_cast < size_t > ( merge ) ].scope, scope ) )
		return -1;

	int32_t loop = innermost_loop ( state );

	if ( loop >= 0 ) {

		int32_t header = state.contexts_open [ static_cast < size_t > ( loop ) ].header;
		int32_t index = state.loop_of [ static_cast < size_t > ( header ) ];
		scope_kind kind = state.scopes [ static_cast < size_t > ( state.blocks [ static_cast < size_t > ( merge ) ].scope ) ].kind;

		if ( index >= 0 && merge != header && !state.loops [ static_cast < size_t > ( index ) ].body [ static_cast < size_t > ( merge ) ] && kind != scope_kind::FINALLY && kind != scope_kind::FAULT && !exit_region ( state, merge, loop ) )
			return -1;

	}

	if ( state.emitted [ static_cast < size_t > ( merge ) ] && ( loop < 0 || state.contexts_open [ static_cast < size_t > ( loop ) ].header != merge ) )
		return -1;

	return merge;

}

bool decompiler::managed::exit_region ( const method_state& state, int32_t block, int32_t loop ) {

	const flow_context& context = state.contexts_open [ static_cast < size_t > ( loop ) ];

	if ( block == context.follow || block == context.header || !dominates ( state, context.header, block ) )
		return false;

	base::list < uint8_t > seen;
	base::list < int32_t > work;

	seen.fill ( static_cast < size_t > ( state.blocks.count ( ) ), 0 );
	seen [ static_cast < size_t > ( block ) ] = 1;
	work.push ( block );

	while ( !work.empty ( ) ) {

		int32_t node = work.back ( );

		work.pop ( );

		for ( int32_t succ : state.succs [ static_cast < size_t > ( node ) ] ) {

			if ( succ == context.header )
				return false;

			if ( !seen [ static_cast < size_t > ( succ ) ] ) {

				seen [ static_cast < size_t > ( succ ) ] = 1;
				work.push ( succ );

			}

		}

	}

	return true;

}

void decompiler::managed::reach_set ( const method_state& state, int32_t from, int32_t scope, int32_t avoid, base::list < uint8_t >& seen ) {

	base::list < int32_t > work;

	seen.fill ( static_cast < size_t > ( state.blocks.count ( ) ), 0 );

	if ( from < 0 || from == avoid || !scope_within ( state, state.blocks [ static_cast < size_t > ( from ) ].scope, scope ) )
		return;

	seen [ static_cast < size_t > ( from ) ] = 1;
	work.push ( from );

	while ( !work.empty ( ) ) {

		int32_t node = work.back ( );

		work.pop ( );

		for ( int32_t succ : state.succs [ static_cast < size_t > ( node ) ] ) {

			if ( seen [ static_cast < size_t > ( succ ) ] || succ == avoid || state.emitted [ static_cast < size_t > ( succ ) ] || !scope_within ( state, state.blocks [ static_cast < size_t > ( succ ) ].scope, scope ) )
				continue;

			seen [ static_cast < size_t > ( succ ) ] = 1;
			work.push ( succ );

		}

	}

}

int32_t decompiler::managed::common_join ( const method_state& state, int32_t block, int32_t scope ) {

	const il_block& item = state.blocks [ static_cast < size_t > ( block ) ];
	int32_t loop = innermost_loop ( state );
	int32_t avoid = loop >= 0 ? state.contexts_open [ static_cast < size_t > ( loop ) ].header : -1;
	base::list < uint8_t > left;
	base::list < uint8_t > right;

	if ( item.exit != exit_kind::BRANCH || item.taken < 0 || item.fall < 0 )
		return -1;

	reach_set ( state, item.taken, scope, avoid, left );
	reach_set ( state, item.fall, scope, avoid, right );

	int32_t best = -1;

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		if ( !left [ static_cast < size_t > ( b ) ] || !right [ static_cast < size_t > ( b ) ] || b == block || state.rank [ static_cast < size_t > ( b ) ] < 0 || !dominates ( state, block, b ) || state.blocks [ static_cast < size_t > ( b ) ].scope != scope )
			continue;

		if ( loop >= 0 ) {

			int32_t index = state.loop_of [ static_cast < size_t > ( avoid ) ];

			if ( index >= 0 && !state.loops [ static_cast < size_t > ( index ) ].body [ static_cast < size_t > ( b ) ] && !exit_region ( state, b, loop ) )
				continue;

		}

		if ( best < 0 || state.rank [ static_cast < size_t > ( b ) ] < state.rank [ static_cast < size_t > ( best ) ] )
			best = b;

	}

	return best;

}

bool decompiler::managed::ends_flow ( const method_state& state, int32_t list ) {

	const cs_list& items = state.lists [ static_cast < size_t > ( list ) ];

	for ( int32_t i = items.items.count ( ) - 1; i >= 0; i-- ) {

		const cs_statement& item = state.statements [ static_cast < size_t > ( items.items [ static_cast < size_t > ( i ) ] ) ];

		if ( item.kind == statement_kind::LABEL ) {

			if ( state.labeled [ static_cast < size_t > ( item.block ) ] )
				return false;

			continue;

		}

		switch ( item.kind ) {

			case statement_kind::GOTO:
			case statement_kind::BREAK:
			case statement_kind::CONTINUE:
				return true;

			case statement_kind::STEP:
				return item.step.kind == step_kind::RETURN || item.step.kind == step_kind::THROW || item.step.kind == step_kind::RETHROW || item.step.kind == step_kind::YIELD_BREAK;

			case statement_kind::IF:
				return item.other >= 0 && ends_flow ( state, item.body ) && ends_flow ( state, item.other );

			default:
				return false;

		}

	}

	return false;

}

int32_t decompiler::managed::emit_if ( method_state& state, int32_t block, int32_t scope, int32_t follow, int32_t list, int32_t depth ) {

	const il_block& item = state.blocks [ static_cast < size_t > ( block ) ];
	int32_t condition = item.condition;
	int32_t taken = item.taken;
	int32_t fall = item.fall;
	uint64_t address = item.last_address;

	if ( taken == fall )
		return flow_to ( state, taken, follow, list, address );

	int32_t merge = valid_merge ( state, block, scope );

	if ( merge < 0 )
		merge = common_join ( state, block, scope );

	if ( merge < 0 && follow >= 0 && !state.emitted [ static_cast < size_t > ( follow ) ] ) {

		base::list < uint8_t > left;
		base::list < uint8_t > right;
		int32_t loop_at = innermost_loop ( state );
		int32_t header = loop_at >= 0 ? state.contexts_open [ static_cast < size_t > ( loop_at ) ].header : -1;

		reach_set ( state, taken, scope, header, left );
		reach_set ( state, fall, scope, header, right );

		if ( taken == follow || fall == follow || left [ static_cast < size_t > ( follow ) ] || right [ static_cast < size_t > ( follow ) ] )
			merge = follow;

	}

	auto arm = [ & ] ( int32_t start, int32_t stop ) {

		int32_t body = add_list ( state );
		int32_t next = flow_to ( state, start, stop, body, address );

		if ( next >= 0 )
			emit_range ( state, next, scope, stop, block, body, depth + 1 );

		return body;

	};

	if ( merge >= 0 ) {

		int32_t made = add_statement ( state, statement_kind::IF );

		state.statements [ static_cast < size_t > ( made ) ].address = address;

		if ( taken == merge ) {

			int32_t test = negate ( state, condition );
			int32_t body = arm ( fall, merge );

			state.statements [ static_cast < size_t > ( made ) ].condition = test;
			state.statements [ static_cast < size_t > ( made ) ].body = body;

		} else if ( fall == merge ) {

			int32_t body = arm ( taken, merge );

			state.statements [ static_cast < size_t > ( made ) ].condition = condition;
			state.statements [ static_cast < size_t > ( made ) ].body = body;

		} else {

			int32_t test = negate ( state, condition );
			int32_t body = arm ( fall, merge );
			int32_t other = arm ( taken, merge );

			state.statements [ static_cast < size_t > ( made ) ].condition = test;
			state.statements [ static_cast < size_t > ( made ) ].body = body;
			state.statements [ static_cast < size_t > ( made ) ].other = other;

		}

		append ( state, list, made );

		return flow_to ( state, merge, follow, list, address );

	}

	int32_t loop = innermost_loop ( state );
	int32_t avoid = loop >= 0 ? state.contexts_open [ static_cast < size_t > ( loop ) ].header : -1;
	bool fall_reaches = false;
	bool taken_reaches = false;
	int32_t fall_size = reach_count ( state, fall, taken, scope, avoid, fall_reaches );
	int32_t taken_size = reach_count ( state, taken, fall, scope, avoid, taken_reaches );
	bool pick_fall = true;

	bool fall_throws = state.blocks [ static_cast < size_t > ( fall ) ].exit == exit_kind::THROW;
	bool taken_throws = state.blocks [ static_cast < size_t > ( taken ) ].exit == exit_kind::THROW;

	if ( !fall_reaches && !taken_reaches && fall_throws != taken_throws )
		pick_fall = fall_throws;
	else if ( !fall_reaches && !taken_reaches )
		pick_fall = fall_size <= taken_size;
	else if ( !fall_reaches )
		pick_fall = true;
	else if ( !taken_reaches )
		pick_fall = false;
	else {

		int32_t made = add_statement ( state, statement_kind::IF );
		int32_t test = negate ( state, condition );
		int32_t body = arm ( fall, follow );
		int32_t other = arm ( taken, follow );

		state.statements [ static_cast < size_t > ( made ) ].address = address;
		state.statements [ static_cast < size_t > ( made ) ].condition = test;
		state.statements [ static_cast < size_t > ( made ) ].body = body;
		state.statements [ static_cast < size_t > ( made ) ].other = other;
		append ( state, list, made );

		return -1;

	}

	int32_t made = add_statement ( state, statement_kind::IF );
	int32_t test = pick_fall ? negate ( state, condition ) : condition;
	int32_t body = arm ( pick_fall ? fall : taken, pick_fall ? taken : fall );

	state.statements [ static_cast < size_t > ( made ) ].address = address;
	state.statements [ static_cast < size_t > ( made ) ].condition = test;
	state.statements [ static_cast < size_t > ( made ) ].body = body;
	append ( state, list, made );

	return flow_to ( state, pick_fall ? taken : fall, follow, list, address );

}

int32_t decompiler::managed::emit_switch ( method_state& state, int32_t block, int32_t scope, int32_t list, int32_t depth ) {

	const il_block& head = state.blocks [ static_cast < size_t > ( block ) ];
	int32_t merge = valid_merge ( state, block, scope );
	int32_t value = head.value;
	int64_t shift = 0;
	uint64_t address = head.last_address;
	base::list < int32_t > targets;

	if ( value >= 0 && !head.string_switch ) {

		const il_node& item = state.nodes [ static_cast < size_t > ( value ) ];

		if ( item.kind == node_kind::BINARY && ( item.op == op_kind::SUB || item.op == op_kind::ADD ) && item.b >= 0 && state.nodes [ static_cast < size_t > ( item.b ) ].kind == node_kind::INT ) {

			shift = item.op == op_kind::SUB ? state.nodes [ static_cast < size_t > ( item.b ) ].value : -state.nodes [ static_cast < size_t > ( item.b ) ].value;
			value = item.a;

		}

	}

	for ( int32_t target : head.cases ) {

		bool known = false;

		for ( int32_t have : targets )
			known = known || have == target;

		if ( !known && target >= 0 )
			targets.push ( target );

	}

	bool fallback_listed = false;

	for ( int32_t have : targets )
		fallback_listed = fallback_listed || have == head.fall;

	if ( !fallback_listed && head.fall >= 0 )
		targets.push ( head.fall );

	for ( int32_t i = 1; i < targets.count ( ); i++ ) {

		for ( int32_t k = i; k > 0 && state.blocks [ static_cast < size_t > ( targets [ static_cast < size_t > ( k ) ] ) ].start < state.blocks [ static_cast < size_t > ( targets [ static_cast < size_t > ( k - 1 ) ] ) ].start; k-- ) {

			int32_t hold = targets [ static_cast < size_t > ( k ) ];

			targets [ static_cast < size_t > ( k ) ] = targets [ static_cast < size_t > ( k - 1 ) ];
			targets [ static_cast < size_t > ( k - 1 ) ] = hold;

		}

	}

	int32_t made = add_statement ( state, statement_kind::SWITCH );
	flow_context context;

	context.kind = context_kind::SWITCH;
	context.header = block;
	context.follow = merge;
	state.contexts_open.push ( context );
	state.statements [ static_cast < size_t > ( made ) ].condition = value;
	state.statements [ static_cast < size_t > ( made ) ].shift = shift;
	state.statements [ static_cast < size_t > ( made ) ].address = address;
	state.statements [ static_cast < size_t > ( made ) ].first_section = state.sections.count ( );

	for ( int32_t target : targets ) {

		if ( target == merge )
			continue;

		cs_section section;

		for ( int32_t k = 0; k < head.cases.count ( ); k++ ) {

			if ( head.cases [ static_cast < size_t > ( k ) ] != target )
				continue;

			if ( head.string_switch && k < head.strings.count ( ) )
				section.strings.push ( head.strings [ static_cast < size_t > ( k ) ] );
			else
				section.labels.push ( k + shift );

		}

		section.fallback = target == head.fall;
		section.body = add_list ( state );

		if ( state.emitted [ static_cast < size_t > ( target ) ] )
			emit_goto ( state, section.body, target, address );
		else
			emit_range ( state, target, scope, merge, block, section.body, depth + 1 );

		if ( !ends_flow ( state, section.body ) )
			emit_simple ( state, section.body, statement_kind::BREAK, address );

		state.sections.push ( section );

	}

	state.contexts_open.pop ( );
	state.statements [ static_cast < size_t > ( made ) ].section_count = state.sections.count ( ) - state.statements [ static_cast < size_t > ( made ) ].first_section;
	append ( state, list, made );

	return merge >= 0 ? merge : -1;

}

int32_t decompiler::managed::emit_loop ( method_state& state, int32_t loop, int32_t scope, int32_t list, int32_t depth ) {

	int32_t header = state.loops [ static_cast < size_t > ( loop ) ].header;
	int32_t follow = state.loops [ static_cast < size_t > ( loop ) ].follow;
	flow_context context;

	if ( follow >= 0 && state.emitted [ static_cast < size_t > ( follow ) ] )
		follow = -1;

	context.kind = context_kind::LOOP;
	context.header = header;
	context.follow = follow;
	state.loop_open [ static_cast < size_t > ( header ) ] = 1;
	state.contexts_open.push ( context );

	int32_t body = add_list ( state );

	emit_range ( state, header, scope, -1, header, body, depth + 1 );

	for ( int32_t round = 0; round < 64; round++ ) {

		int32_t found = -1;

		for ( int32_t b = 0; b < state.blocks.count ( ) && found < 0; b++ ) {

			const il_block& item = state.blocks [ static_cast < size_t > ( b ) ];

			if ( state.loops [ static_cast < size_t > ( loop ) ].body [ static_cast < size_t > ( b ) ] && !state.emitted [ static_cast < size_t > ( b ) ] && item.reachable && !item.absorbed && item.scope == scope )
				found = b;

		}

		if ( found < 0 )
			break;

		if ( !ends_flow ( state, body ) )
			emit_simple ( state, body, statement_kind::CONTINUE, state.blocks [ static_cast < size_t > ( found ) ].address );

		state.labeled [ static_cast < size_t > ( found ) ] = 1;
		emit_range ( state, found, scope, -1, found, body, depth + 1 );

	}

	state.contexts_open.pop ( );

	int32_t made = add_statement ( state, statement_kind::WHILE );

	state.statements [ static_cast < size_t > ( made ) ].body = body;
	state.statements [ static_cast < size_t > ( made ) ].address = state.blocks [ static_cast < size_t > ( header ) ].address;
	append ( state, list, made );

	return follow;

}

int32_t decompiler::managed::region_continuation ( const method_state& state, int32_t region ) {

	const il_region& item = state.regions [ static_cast < size_t > ( region ) ];
	base::list < int32_t > targets;
	base::list < int32_t > weights;

	auto inside = [ & ] ( int32_t scope ) {

		if ( scope_within ( state, scope, item.try_scope ) )
			return true;

		for ( int32_t handler : item.handlers ) {

			if ( scope_within ( state, scope, handler ) )
				return true;

		}

		return false;

	};

	for ( const il_block& block : state.blocks ) {

		if ( block.absorbed || !block.reachable || block.exit != exit_kind::LEAVE || block.taken < 0 || !inside ( block.scope ) )
			continue;

		if ( inside ( state.blocks [ static_cast < size_t > ( block.taken ) ].scope ) )
			continue;

		bool known = false;

		for ( int32_t k = 0; k < targets.count ( ); k++ ) {

			if ( targets [ static_cast < size_t > ( k ) ] == block.taken ) {

				weights [ static_cast < size_t > ( k ) ]++;
				known = true;

			}

		}

		if ( !known ) {

			targets.push ( block.taken );
			weights.push ( 1 );

		}

	}

	int32_t best = -1;

	for ( int32_t k = 0; k < targets.count ( ); k++ ) {

		if ( best < 0 || weights [ static_cast < size_t > ( k ) ] > weights [ static_cast < size_t > ( best ) ] )
			best = k;

	}

	return best >= 0 ? targets [ static_cast < size_t > ( best ) ] : -1;

}

int32_t decompiler::managed::emit_try ( method_state& state, int32_t region, int32_t list, int32_t depth ) {

	const il_region& item = state.regions [ static_cast < size_t > ( region ) ];
	int32_t continuation = region_continuation ( state, region );
	int32_t try_scope = item.try_scope;
	int32_t entry = state.scopes [ static_cast < size_t > ( try_scope ) ].entry;
	int32_t made = add_statement ( state, statement_kind::TRY );
	int32_t body = add_list ( state );

	state.scopes [ static_cast < size_t > ( try_scope ) ].continuation = continuation;

	for ( int32_t handler : item.handlers )
		state.scopes [ static_cast < size_t > ( handler ) ].continuation = continuation;

	state.statements [ static_cast < size_t > ( made ) ].address = state.blocks [ static_cast < size_t > ( entry ) ].address;
	int32_t saved_leave = state.leave_list;

	state.leave_list = body;
	emit_range ( state, entry, try_scope, -1, entry, body, depth + 1 );
	emit_leftovers ( state, try_scope, body, depth + 1 );
	state.leave_list = saved_leave;
	state.statements [ static_cast < size_t > ( made ) ].body = body;
	state.statements [ static_cast < size_t > ( made ) ].first_catch = state.catches.count ( );

	for ( int32_t k = 0; k < item.handlers.count ( ); k++ ) {

		int32_t handler = state.regions [ static_cast < size_t > ( region ) ].handlers [ static_cast < size_t > ( k ) ];
		const il_scope& scope = state.scopes [ static_cast < size_t > ( handler ) ];
		cs_catch part;
		int32_t start = scope.entry;

		part.kind = scope.kind;
		part.type = scope.catch_type;
		part.body = add_list ( state );

		if ( start < 0 ) {

			state.catches.push ( part );

			continue;

		}

		part.address = state.blocks [ static_cast < size_t > ( start ) ].address;

		if ( scope.filter >= 0 ) {

			int32_t filter_entry = state.scopes [ static_cast < size_t > ( scope.filter ) ].entry;

			for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

				if ( scope_within ( state, state.blocks [ static_cast < size_t > ( b ) ].scope, scope.filter ) )
					state.emitted [ static_cast < size_t > ( b ) ] = 1;

			}

			int32_t variable = -1;
			uint32_t tested = 0;
			int32_t built = filter_entry >= 0 ? build_filter ( state, scope.filter, variable, tested ) : -1;

			if ( built >= 0 ) {

				part.filter = built;
				part.variable = variable;

				if ( tested )
					part.type = tested;

				part.named = variable < 0 && tree_has ( state, built, node_kind::CATCH_VALUE );

			} else if ( filter_entry >= 0 && state.blocks [ static_cast < size_t > ( filter_entry ) ].exit == exit_kind::END_FILTER ) {

				il_block& filter = state.blocks [ static_cast < size_t > ( filter_entry ) ];

				part.filter = filter.value;

				if ( !filter.steps.empty ( ) && filter.steps [ 0 ].kind == step_kind::STORE && state.nodes [ static_cast < size_t > ( filter.steps [ 0 ].value ) ].kind == node_kind::CATCH_VALUE && state.nodes [ static_cast < size_t > ( filter.steps [ 0 ].target ) ].kind == node_kind::LOCAL )
					part.variable = static_cast < int32_t > ( state.nodes [ static_cast < size_t > ( filter.steps [ 0 ].target ) ].value );

			}

		}

		il_block& first = state.blocks [ static_cast < size_t > ( start ) ];

		if ( !first.steps.empty ( ) && first.steps [ 0 ].kind == step_kind::STORE && state.nodes [ static_cast < size_t > ( first.steps [ 0 ].value ) ].kind == node_kind::CATCH_VALUE && state.nodes [ static_cast < size_t > ( first.steps [ 0 ].target ) ].kind == node_kind::LOCAL ) {

			int32_t local = static_cast < int32_t > ( state.nodes [ static_cast < size_t > ( first.steps [ 0 ].target ) ].value );

			if ( part.variable < 0 || part.variable == local ) {

				part.variable = local;
				first.steps.remove_at ( 0 );

			}

		}

		if ( part.variable < 0 && scope.kind != scope_kind::FINALLY && scope.kind != scope_kind::FAULT ) {

			for ( int32_t b = 0; b < state.blocks.count ( ) && !part.named; b++ ) {

				const il_block& other = state.blocks [ static_cast < size_t > ( b ) ];

				if ( other.absorbed || !scope_within ( state, other.scope, handler ) )
					continue;

				for ( const il_step& step : other.steps )
					part.named = part.named || tree_has ( state, step.value, node_kind::CATCH_VALUE ) || tree_has ( state, step.target, node_kind::CATCH_VALUE );

				part.named = part.named || tree_has ( state, other.condition, node_kind::CATCH_VALUE ) || tree_has ( state, other.value, node_kind::CATCH_VALUE );

			}

		}

		state.leave_list = part.body;
		emit_range ( state, start, handler, -1, start, part.body, depth + 1 );
		emit_leftovers ( state, handler, part.body, depth + 1 );
		state.leave_list = saved_leave;
		state.catches.push ( part );

	}

	state.statements [ static_cast < size_t > ( made ) ].catch_count = state.catches.count ( ) - state.statements [ static_cast < size_t > ( made ) ].first_catch;
	append ( state, list, made );

	return continuation;

}

void decompiler::managed::emit_leftovers ( method_state& state, int32_t scope, int32_t list, int32_t depth ) {

	int32_t saved = state.emit_scope;

	for ( int32_t round = 0; round < 64; round++ ) {

		state.emit_scope = scope;

		int32_t found = -1;

		for ( int32_t b = 0; b < state.blocks.count ( ) && found < 0; b++ ) {

			const il_block& item = state.blocks [ static_cast < size_t > ( b ) ];

			if ( item.absorbed || !item.reachable || state.emitted [ static_cast < size_t > ( b ) ] )
				continue;

			if ( item.scope == scope )
				found = b;
			else {

				int32_t child = child_scope ( state, item.scope, scope );

				if ( child >= 0 && state.scopes [ static_cast < size_t > ( child ) ].kind == scope_kind::TRY && state.scopes [ static_cast < size_t > ( child ) ].entry == b )
					found = b;

			}

		}

		if ( found < 0 )
			break;

		if ( !ends_flow ( state, list ) ) {

			const il_scope& owner = state.scopes [ static_cast < size_t > ( scope ) ];
			uint64_t address = state.blocks [ static_cast < size_t > ( found ) ].address;

			if ( owner.kind == scope_kind::METHOD && state.result.kind == value_kind::NOTHING ) {

				int32_t made = add_statement ( state, statement_kind::STEP );

				state.statements [ static_cast < size_t > ( made ) ].step.kind = step_kind::RETURN;
				state.statements [ static_cast < size_t > ( made ) ].address = address;
				append ( state, list, made );

			} else if ( owner.continuation >= 0 && ( owner.kind == scope_kind::TRY || owner.kind == scope_kind::CATCH || owner.kind == scope_kind::FILTER_HANDLER ) )
				emit_goto ( state, list, owner.continuation, address );

		}

		state.labeled [ static_cast < size_t > ( found ) ] = 1;
		emit_range ( state, found, scope, -1, found, list, depth + 1 );

	}

	state.emit_scope = saved;

}

void decompiler::managed::emit_range ( method_state& state, int32_t start, int32_t scope, int32_t follow, int32_t root, int32_t list, int32_t depth ) {

	int32_t saved = state.emit_scope;

	state.emit_scope = scope;
	emit_range_body ( state, start, scope, follow, root, list, depth );
	state.emit_scope = saved;

}

void decompiler::managed::emit_range_body ( method_state& state, int32_t start, int32_t scope, int32_t follow, int32_t root, int32_t list, int32_t depth ) {

	int32_t at = start;

	for ( int32_t guard = 0; at >= 0 && guard < 100000; guard++ ) {

		if ( at == follow )
			return;

		const il_block& item = state.blocks [ static_cast < size_t > ( at ) ];

		if ( state.emitted [ static_cast < size_t > ( at ) ] || depth > 160 ) {

			emit_goto ( state, list, at, item.address );

			return;

		}

		if ( !scope_within ( state, item.scope, scope ) ) {

			if ( at != state.scopes [ static_cast < size_t > ( scope ) ].continuation )
				emit_goto ( state, list, at, item.address );

			return;

		}

		int32_t loop = state.loop_of [ static_cast < size_t > ( at ) ];

		if ( loop >= 0 && !state.loop_open [ static_cast < size_t > ( at ) ] && state.loops [ static_cast < size_t > ( loop ) ].scope == scope ) {

			int32_t next = emit_loop ( state, loop, scope, list, depth );

			at = flow_to ( state, next, follow, list, item.address );

			continue;

		}

		if ( item.scope != scope ) {

			int32_t child = child_scope ( state, item.scope, scope );

			if ( child >= 0 && state.scopes [ static_cast < size_t > ( child ) ].kind == scope_kind::TRY && state.scopes [ static_cast < size_t > ( child ) ].entry == at ) {

				int32_t next = emit_try ( state, state.scopes [ static_cast < size_t > ( child ) ].region, list, depth );

				at = flow_to ( state, next, follow, list, item.address );

				continue;

			}

			emit_goto ( state, list, at, item.address );

			return;

		}

		if ( at != root && !dominates ( state, root, at ) ) {

			emit_goto ( state, list, at, item.address );

			return;

		}

		state.emitted [ static_cast < size_t > ( at ) ] = 1;
		emit_steps ( state, at, list );

		const il_block& block = state.blocks [ static_cast < size_t > ( at ) ];
		uint64_t address = block.last_address;

		switch ( block.exit ) {

			case exit_kind::FALL:
			case exit_kind::JUMP:
				at = flow_to ( state, block.taken, follow, list, address );
				break;

			case exit_kind::LEAVE: {

				int32_t target = block.taken;

				if ( target < 0 )
					return;

				if ( target == state.scopes [ static_cast < size_t > ( scope ) ].continuation ) {

					if ( list != state.leave_list ) {

						int32_t next = flow_to ( state, target, -1, list, address );

						if ( next >= 0 )
							emit_goto ( state, list, next, address );

					}

					return;

				}

				int32_t next = flow_to ( state, target, follow, list, address );

				if ( next >= 0 && scope_within ( state, state.blocks [ static_cast < size_t > ( next ) ].scope, scope ) ) {

					at = next;

					break;

				}

				if ( next >= 0 )
					emit_goto ( state, list, next, address );

				return;

			}

			case exit_kind::BRANCH:
				at = emit_if ( state, at, scope, follow, list, depth );
				break;

			case exit_kind::SWITCH:
				at = flow_to ( state, emit_switch ( state, at, scope, list, depth ), follow, list, address );
				break;

			case exit_kind::RETURN:
			case exit_kind::THROW:
			case exit_kind::RETHROW: {

				int32_t made = add_statement ( state, statement_kind::STEP );
				cs_statement& entry = state.statements [ static_cast < size_t > ( made ) ];

				entry.step.kind = block.exit == exit_kind::RETURN ? step_kind::RETURN : ( block.exit == exit_kind::THROW ? step_kind::THROW : step_kind::RETHROW );
				entry.step.value = block.value;

				if ( block.exit == exit_kind::RETURN && state.machine == machine_kind::ITERATOR ) {

					entry.step.kind = step_kind::YIELD_BREAK;
					entry.step.value = -1;

				}
				entry.step.address = address;
				entry.address = address;
				append ( state, list, made );

				return;

			}

			default:
				return;

		}

	}

}

bool decompiler::managed::build_structure ( method_state& state ) {

	int32_t count = state.blocks.count ( );

	state.emitted.fill ( static_cast < size_t > ( count ), 0 );
	state.labeled.fill ( static_cast < size_t > ( count ), 0 );
	state.contexts_open.clear ( );

	for ( int32_t b = 0; b < count; b++ ) {

		const il_block& item = state.blocks [ static_cast < size_t > ( b ) ];

		if ( item.absorbed || !item.reachable )
			state.emitted [ static_cast < size_t > ( b ) ] = 1;

	}

	state.body = add_list ( state );
	emit_range ( state, 0, 0, -1, 0, state.body, 0 );
	emit_leftovers ( state, 0, state.body, 0 );

	return true;

}
