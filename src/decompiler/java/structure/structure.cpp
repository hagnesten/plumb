#include "decompiler/java/structure/structure.h"
#include "decompiler/java/flow/flow.h"
#include "decompiler/java/simplify/simplify.h"

void decompiler::java::emit_simple ( method_state& state, int32_t list, statement_kind kind, uint64_t address, int32_t label ) {

	int32_t made = add_statement ( state, kind );

	state.statements [ static_cast < size_t > ( made ) ].address = address;
	state.statements [ static_cast < size_t > ( made ) ].label = label;
	append ( state, list, made );

}

void decompiler::java::emit_goto ( method_state& state, int32_t list, int32_t target, uint64_t address ) {

	int32_t made = add_statement ( state, statement_kind::GOTO );

	state.statements [ static_cast < size_t > ( made ) ].block = target;
	state.statements [ static_cast < size_t > ( made ) ].address = address;
	state.labeled [ static_cast < size_t > ( target ) ] = 1;
	state.gotos++;
	append ( state, list, made );

}

int32_t decompiler::java::innermost_loop ( const method_state& state ) {

	for ( int32_t i = state.open.count ( ) - 1; i >= 0; i-- ) {

		if ( state.open [ static_cast < size_t > ( i ) ].kind == context_kind::LOOP )
			return i;

	}

	return -1;

}

int32_t decompiler::java::context_label ( method_state& state, int32_t context ) {

	flow_context& item = state.open [ static_cast < size_t > ( context ) ];

	if ( item.label < 0 ) {

		item.label = state.label_count++;

		if ( item.statement >= 0 )
			state.statements [ static_cast < size_t > ( item.statement ) ].label = item.label;

	}

	return item.label;

}

int32_t decompiler::java::flow_to ( method_state& state, int32_t target, int32_t follow, int32_t list, uint64_t address ) {

	if ( target < 0 )
		return -1;

	if ( target == follow )
		return -2;

	int32_t open = state.open.count ( );

	if ( open ) {

		const flow_context& inner = state.open [ static_cast < size_t > ( open - 1 ) ];

		if ( inner.follow == target ) {

			emit_simple ( state, list, statement_kind::BREAK, address, -1 );

			return -1;

		}

	}

	int32_t loop = innermost_loop ( state );

	if ( loop >= 0 ) {

		const flow_context& item = state.open [ static_cast < size_t > ( loop ) ];

		if ( item.header == target || ( item.latch >= 0 && item.latch == target ) ) {

			emit_simple ( state, list, statement_kind::CONTINUE, address, -1 );

			return -1;

		}

	}

	for ( int32_t i = open - 1; i >= 0; i-- ) {

		const flow_context& item = state.open [ static_cast < size_t > ( i ) ];

		if ( item.follow == target ) {

			emit_simple ( state, list, statement_kind::BREAK, address, context_label ( state, i ) );

			return -1;

		}

		if ( item.kind == context_kind::LOOP && ( item.header == target || ( item.latch >= 0 && item.latch == target ) ) ) {

			emit_simple ( state, list, statement_kind::CONTINUE, address, context_label ( state, i ) );

			return -1;

		}

	}

	return target;

}

void decompiler::java::emit_steps ( method_state& state, int32_t block, int32_t list ) {

	const java::block& item = block_at ( state, block );
	int32_t label = add_statement ( state, statement_kind::LABEL );

	state.statements [ static_cast < size_t > ( label ) ].block = block;
	state.statements [ static_cast < size_t > ( label ) ].address = item.address;
	append ( state, list, label );

	for ( int32_t i = 0; i < block_at ( state, block ).steps.count ( ); i++ ) {

		int32_t made = add_statement ( state, statement_kind::STEP );
		statement& entry = state.statements [ static_cast < size_t > ( made ) ];

		entry.item = block_at ( state, block ).steps [ static_cast < size_t > ( i ) ];
		entry.address = entry.item.address;
		append ( state, list, made );

	}

}

int32_t decompiler::java::valid_merge ( const method_state& state, int32_t block, int32_t scope ) {

	int32_t merge = state.ipdom [ static_cast < size_t > ( block ) ];

	if ( merge < 0 || !scope_within ( state, block_at ( state, merge ).scope, scope ) )
		return -1;

	int32_t loop = innermost_loop ( state );

	if ( loop >= 0 ) {

		int32_t header = state.open [ static_cast < size_t > ( loop ) ].header;
		int32_t index = state.loop_of [ static_cast < size_t > ( header ) ];

		if ( index >= 0 && merge != header && merge != state.open [ static_cast < size_t > ( loop ) ].latch && !state.loops [ static_cast < size_t > ( index ) ].body [ static_cast < size_t > ( merge ) ] )
			return -1;

	}

	if ( state.emitted [ static_cast < size_t > ( merge ) ] && ( loop < 0 || ( state.open [ static_cast < size_t > ( loop ) ].header != merge && state.open [ static_cast < size_t > ( loop ) ].latch != merge ) ) )
		return -1;

	return merge;

}

bool decompiler::java::ends_flow ( const method_state& state, int32_t list ) {

	const statement_list& items = state.lists [ static_cast < size_t > ( list ) ];

	for ( int32_t i = items.items.count ( ) - 1; i >= 0; i-- ) {

		const statement& item = state.statements [ static_cast < size_t > ( items.items [ static_cast < size_t > ( i ) ] ) ];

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
				return item.item.kind == step_kind::RETURN || item.item.kind == step_kind::THROW;

			case statement_kind::IF:
				return item.other >= 0 && ends_flow ( state, item.body ) && ends_flow ( state, item.other );

			case statement_kind::TRY: {

				if ( item.finally_body >= 0 && ends_flow ( state, item.finally_body ) )
					return true;

				if ( !ends_flow ( state, item.body ) )
					return false;

				for ( int32_t c = 0; c < item.catch_count; c++ ) {

					if ( !ends_flow ( state, state.catches [ static_cast < size_t > ( item.first_catch + c ) ].body ) )
						return false;

				}

				return true;

			}

			default:
				return false;

		}

	}

	return false;

}

int32_t decompiler::java::emit_if ( method_state& state, int32_t block, int32_t scope, int32_t follow, int32_t list, int32_t depth ) {

	const java::block& item = block_at ( state, block );
	int32_t condition = item.condition;
	int32_t taken = item.taken;
	int32_t fall = item.fall;
	uint64_t address = item.last_address;

	if ( taken == fall )
		return flow_to ( state, taken, follow, list, address );

	int32_t merge = valid_merge ( state, block, scope );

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
	int32_t avoid = loop >= 0 ? state.open [ static_cast < size_t > ( loop ) ].header : -1;
	bool fall_reaches = false;
	bool taken_reaches = false;
	int32_t fall_size = reach_count ( state, fall, taken, scope, avoid, fall_reaches );
	int32_t taken_size = reach_count ( state, taken, fall, scope, avoid, taken_reaches );
	bool pick_fall = true;
	bool fall_throws = block_at ( state, fall ).exit == exit_kind::THROW;
	bool taken_throws = block_at ( state, taken ).exit == exit_kind::THROW;

	int32_t exit_target = loop >= 0 ? state.open [ static_cast < size_t > ( loop ) ].follow : -1;

	if ( exit_target >= 0 && taken == exit_target && fall != exit_target )
		pick_fall = false;
	else if ( exit_target >= 0 && fall == exit_target && taken != exit_target )
		pick_fall = true;
	else if ( !fall_reaches && !taken_reaches && fall_throws != taken_throws )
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

int32_t decompiler::java::emit_switch ( method_state& state, int32_t block, int32_t scope, int32_t list, int32_t depth ) {

	const java::block& head = block_at ( state, block );
	int32_t merge = valid_merge ( state, block, scope );
	uint64_t address = head.last_address;
	base::list < int32_t > targets;
	base::list < int32_t > cases = head.cases;
	base::list < int64_t > keys = head.keys;
	int32_t fallback = head.fall;
	int32_t value = head.value;

	for ( int32_t target : cases ) {

		bool known = false;

		for ( int32_t have : targets )
			known = known || have == target;

		if ( !known && target >= 0 )
			targets.push ( target );

	}

	bool fallback_listed = false;

	for ( int32_t have : targets )
		fallback_listed = fallback_listed || have == fallback;

	if ( !fallback_listed && fallback >= 0 )
		targets.push ( fallback );

	for ( int32_t i = 1; i < targets.count ( ); i++ ) {

		for ( int32_t k = i; k > 0 && block_at ( state, targets [ static_cast < size_t > ( k ) ] ).start < block_at ( state, targets [ static_cast < size_t > ( k - 1 ) ] ).start; k-- ) {

			int32_t hold = targets [ static_cast < size_t > ( k ) ];

			targets [ static_cast < size_t > ( k ) ] = targets [ static_cast < size_t > ( k - 1 ) ];
			targets [ static_cast < size_t > ( k - 1 ) ] = hold;

		}

	}

	if ( merge >= 0 ) {

		bool listed = false;

		for ( int32_t have : targets )
			listed = listed || have == merge;

		if ( listed && merge != fallback ) {

			bool only = true;

			for ( int32_t k = 0; k < cases.count ( ); k++ )
				only = only && cases [ static_cast < size_t > ( k ) ] != merge;

			if ( !only )
				merge = -1;

		}

	}

	int32_t made = add_statement ( state, statement_kind::SWITCH );
	flow_context context;

	context.kind = context_kind::SWITCH;
	context.header = block;
	context.follow = merge;
	context.statement = made;
	state.open.push ( context );
	state.statements [ static_cast < size_t > ( made ) ].condition = value;
	state.statements [ static_cast < size_t > ( made ) ].address = address;
	state.statements [ static_cast < size_t > ( made ) ].first_section = state.sections.count ( );

	base::list < int32_t > shown;

	for ( int32_t target : targets ) {

		if ( target != merge )
			shown.push ( target );

	}

	for ( int32_t s = 0; s < shown.count ( ); s++ ) {

		int32_t target = shown [ static_cast < size_t > ( s ) ];
		int32_t next = s + 1 < shown.count ( ) ? shown [ static_cast < size_t > ( s + 1 ) ] : -1;
		switch_section section;

		for ( int32_t k = 0; k < cases.count ( ); k++ ) {

			if ( cases [ static_cast < size_t > ( k ) ] == target )
				section.keys.push ( keys [ static_cast < size_t > ( k ) ] );

		}

		section.fallback = target == fallback;
		section.body = add_list ( state );

		int32_t stopped = -1;

		if ( state.emitted [ static_cast < size_t > ( target ) ] )
			emit_goto ( state, section.body, target, address );
		else
			stopped = emit_range ( state, target, scope, next >= 0 && !state.emitted [ static_cast < size_t > ( next ) ] ? next : merge, block, section.body, depth + 1 );

		bool through = next >= 0 && stopped == next;

		if ( stopped >= 0 && stopped != next && stopped != merge )
			emit_goto ( state, section.body, stopped, address );
		else if ( !through && !ends_flow ( state, section.body ) && ( merge >= 0 || s + 1 < shown.count ( ) ) )
			emit_simple ( state, section.body, statement_kind::BREAK, address, -1 );

		state.sections.push ( section );

	}

	state.open.pop ( );
	state.statements [ static_cast < size_t > ( made ) ].section_count = state.sections.count ( ) - state.statements [ static_cast < size_t > ( made ) ].first_section;
	append ( state, list, made );

	return merge >= 0 ? merge : -1;

}

int32_t decompiler::java::emit_loop ( method_state& state, int32_t loop, int32_t scope, int32_t list, int32_t depth ) {

	int32_t header = state.loops [ static_cast < size_t > ( loop ) ].header;
	int32_t follow = state.loops [ static_cast < size_t > ( loop ) ].follow;
	int32_t latch = state.loops [ static_cast < size_t > ( loop ) ].update ? state.loops [ static_cast < size_t > ( loop ) ].latch : -1;
	int32_t made = add_statement ( state, statement_kind::WHILE );
	flow_context context;

	if ( follow >= 0 && state.emitted [ static_cast < size_t > ( follow ) ] )
		follow = -1;

	if ( latch >= 0 && state.emitted [ static_cast < size_t > ( latch ) ] )
		latch = -1;

	context.kind = context_kind::LOOP;
	context.header = header;
	context.follow = follow;
	context.latch = latch;
	context.statement = made;
	state.loop_open [ static_cast < size_t > ( header ) ] = 1;
	state.open.push ( context );

	if ( latch >= 0 )
		state.emitted [ static_cast < size_t > ( latch ) ] = 1;

	int32_t body = add_list ( state );

	emit_range ( state, header, scope, -1, header, body, depth + 1 );

	for ( int32_t round = 0; round < 64; round++ ) {

		int32_t found = -1;

		for ( int32_t b = 0; b < state.blocks.count ( ) && found < 0; b++ ) {

			const block& item = block_at ( state, b );

			if ( state.loops [ static_cast < size_t > ( loop ) ].body [ static_cast < size_t > ( b ) ] && !state.emitted [ static_cast < size_t > ( b ) ] && item.reachable && !item.absorbed && item.scope == scope )
				found = b;

		}

		if ( found < 0 )
			break;

		if ( !ends_flow ( state, body ) )
			emit_simple ( state, body, statement_kind::CONTINUE, block_at ( state, found ).address, -1 );

		state.labeled [ static_cast < size_t > ( found ) ] = 1;
		emit_range ( state, found, scope, -1, found, body, depth + 1 );

	}

	state.open.pop ( );
	state.statements [ static_cast < size_t > ( made ) ].body = body;
	state.statements [ static_cast < size_t > ( made ) ].block = header;
	state.statements [ static_cast < size_t > ( made ) ].address = block_at ( state, header ).address;

	if ( latch >= 0 ) {

		int32_t update = add_list ( state );

		for ( const step& entry : block_at ( state, latch ).steps ) {

			int32_t part = add_statement ( state, statement_kind::STEP );

			state.statements [ static_cast < size_t > ( part ) ].item = entry;
			state.statements [ static_cast < size_t > ( part ) ].address = entry.address;
			append ( state, update, part );

		}

		state.statements [ static_cast < size_t > ( made ) ].update = update;

	}

	append ( state, list, made );

	return follow;

}

int32_t decompiler::java::region_continuation ( const method_state& state, int32_t region ) {

	base::list < int32_t > targets;
	base::list < int32_t > weights;

	auto inside = [ & ] ( int32_t scope ) {

		for ( int32_t s = 1; s < state.scopes.count ( ); s++ ) {

			if ( state.scopes [ static_cast < size_t > ( s ) ].region == region && scope_within ( state, scope, s ) )
				return true;

		}

		return false;

	};

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		const block& item = block_at ( state, b );

		if ( item.absorbed || !item.reachable || !inside ( item.scope ) )
			continue;

		for ( int32_t succ : state.normal_succs [ static_cast < size_t > ( b ) ] ) {

			if ( inside ( block_at ( state, succ ).scope ) )
				continue;

			bool known = false;

			for ( int32_t k = 0; k < targets.count ( ); k++ ) {

				if ( targets [ static_cast < size_t > ( k ) ] == succ ) {

					weights [ static_cast < size_t > ( k ) ]++;
					known = true;

				}

			}

			if ( !known ) {

				targets.push ( succ );
				weights.push ( 1 );

			}

		}

	}

	int32_t best = -1;

	for ( int32_t k = 0; k < targets.count ( ); k++ ) {

		if ( best < 0 || weights [ static_cast < size_t > ( k ) ] > weights [ static_cast < size_t > ( best ) ] || ( weights [ static_cast < size_t > ( k ) ] == weights [ static_cast < size_t > ( best ) ] && block_at ( state, targets [ static_cast < size_t > ( k ) ] ).start < block_at ( state, targets [ static_cast < size_t > ( best ) ] ).start ) )
			best = k;

	}

	return best >= 0 ? targets [ static_cast < size_t > ( best ) ] : -1;

}

int32_t decompiler::java::take_catch_variable ( method_state& state, int32_t block ) {

	if ( block < 0 )
		return -1;

	java::block& item = block_at ( state, block );

	if ( item.steps.empty ( ) )
		return -1;

	const step& first = item.steps [ 0 ];

	if ( first.kind != step_kind::STORE || first.value < 0 || node_at ( state, first.value ).kind != node_kind::CAUGHT || node_at ( state, first.target ).kind != node_kind::STORAGE )
		return -1;

	int32_t variable = node_at ( state, first.target ).variable;

	item.steps.remove_at ( 0 );

	return variable;

}

int32_t decompiler::java::emit_try ( method_state& state, int32_t region, int32_t list, int32_t depth ) {

	const region_info& item = state.regions [ static_cast < size_t > ( region ) ];
	int32_t continuation = region_continuation ( state, region );
	int32_t try_scope = item.try_scope;
	int32_t entry = state.scopes [ static_cast < size_t > ( try_scope ) ].entry;
	int32_t made = add_statement ( state, statement_kind::TRY );
	int32_t body = add_list ( state );

	for ( int32_t s = 1; s < state.scopes.count ( ); s++ ) {

		if ( state.scopes [ static_cast < size_t > ( s ) ].region == region )
			state.scopes [ static_cast < size_t > ( s ) ].continuation = continuation;

	}

	state.statements [ static_cast < size_t > ( made ) ].address = block_at ( state, entry ).address;
	emit_range ( state, entry, try_scope, -1, entry, body, depth + 1 );
	emit_leftovers ( state, try_scope, body, depth + 1 );
	state.statements [ static_cast < size_t > ( made ) ].body = body;
	state.statements [ static_cast < size_t > ( made ) ].first_catch = state.catches.count ( );

	for ( int32_t s = 1; s < state.scopes.count ( ); s++ ) {

		const scope_info& scope = state.scopes [ static_cast < size_t > ( s ) ];

		if ( scope.region != region || scope.kind != scope_kind::CATCH )
			continue;

		catch_clause part;
		int32_t start = scope.entry;

		part.types = scope.types;
		part.body = add_list ( state );
		part.address = block_at ( state, start ).address;
		part.variable = take_catch_variable ( state, start );
		emit_range ( state, start, s, -1, start, part.body, depth + 1 );
		emit_leftovers ( state, s, part.body, depth + 1 );
		state.catches.push ( part );

	}

	state.statements [ static_cast < size_t > ( made ) ].catch_count = state.catches.count ( ) - state.statements [ static_cast < size_t > ( made ) ].first_catch;

	if ( item.finally_scope >= 0 ) {

		int32_t finally_body = add_list ( state );
		int32_t start = state.scopes [ static_cast < size_t > ( item.finally_scope ) ].entry;

		emit_range ( state, start, item.finally_scope, -1, start, finally_body, depth + 1 );
		emit_leftovers ( state, item.finally_scope, finally_body, depth + 1 );
		state.statements [ static_cast < size_t > ( made ) ].finally_body = finally_body;

	}

	append ( state, list, made );

	return continuation;

}

void decompiler::java::emit_leftovers ( method_state& state, int32_t scope, int32_t list, int32_t depth ) {

	for ( int32_t round = 0; round < 256; round++ ) {

		int32_t found = -1;

		for ( int32_t b = 0; b < state.blocks.count ( ) && found < 0; b++ ) {

			const block& item = block_at ( state, b );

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
			return;

		if ( !ends_flow ( state, list ) ) {

			const scope_info& owner = state.scopes [ static_cast < size_t > ( scope ) ];
			uint64_t address = block_at ( state, found ).address;

			if ( owner.kind == scope_kind::METHOD && state.result.kind == type_kind::VOID && !state.result.dims ) {

				int32_t made = add_statement ( state, statement_kind::STEP );

				state.statements [ static_cast < size_t > ( made ) ].item.kind = step_kind::RETURN;
				state.statements [ static_cast < size_t > ( made ) ].address = address;
				append ( state, list, made );

			} else if ( owner.continuation >= 0 && owner.kind != scope_kind::METHOD )
				emit_goto ( state, list, owner.continuation, address );

		}

		state.labeled [ static_cast < size_t > ( found ) ] = 1;
		emit_range ( state, found, scope, -1, found, list, depth + 1 );

	}

}

int32_t decompiler::java::emit_range ( method_state& state, int32_t start, int32_t scope, int32_t follow, int32_t root, int32_t list, int32_t depth ) {

	int32_t at = start;

	for ( int32_t guard = 0; at >= 0 && guard < 100000; guard++ ) {

		if ( at == follow )
			return follow;

		const block& item = block_at ( state, at );

		if ( state.emitted [ static_cast < size_t > ( at ) ] || depth > 160 ) {

			emit_goto ( state, list, at, item.address );

			return -1;

		}

		if ( !scope_within ( state, item.scope, scope ) ) {

			if ( at != state.scopes [ static_cast < size_t > ( scope ) ].continuation )
				emit_goto ( state, list, at, item.address );

			return -1;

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

			return -1;

		}

		if ( at != root && !dominates ( state, root, at ) ) {

			emit_goto ( state, list, at, item.address );

			return -1;

		}

		state.emitted [ static_cast < size_t > ( at ) ] = 1;
		emit_steps ( state, at, list );

		const block& current = block_at ( state, at );
		uint64_t address = current.last_address;

		switch ( current.exit ) {

			case exit_kind::FALL:
			case exit_kind::JUMP:
				at = flow_to ( state, current.taken, follow, list, address );
				break;

			case exit_kind::BRANCH:
				at = emit_if ( state, at, scope, follow, list, depth );
				break;

			case exit_kind::SWITCH:
				at = flow_to ( state, emit_switch ( state, at, scope, list, depth ), follow, list, address );
				break;

			case exit_kind::RETURN:
			case exit_kind::THROW: {

				int32_t made = add_statement ( state, statement_kind::STEP );
				statement& entry = state.statements [ static_cast < size_t > ( made ) ];

				entry.item.kind = current.exit == exit_kind::RETURN ? step_kind::RETURN : step_kind::THROW;
				entry.item.value = current.value;
				entry.item.address = address;
				entry.address = address;
				append ( state, list, made );

				return -1;

			}

			default:
				return -1;

		}

	}

	return at == -2 ? follow : -1;

}

bool decompiler::java::build_structure ( method_state& state ) {

	int32_t count = state.blocks.count ( );

	state.emitted.fill ( static_cast < size_t > ( count ), 0 );
	state.labeled.fill ( static_cast < size_t > ( count ), 0 );
	state.open.clear ( );

	for ( int32_t b = 0; b < count; b++ ) {

		const block& item = block_at ( state, b );

		if ( item.absorbed || !item.reachable )
			state.emitted [ static_cast < size_t > ( b ) ] = 1;

	}

	state.body = add_list ( state );
	emit_range ( state, 0, 0, -1, 0, state.body, 0 );
	emit_leftovers ( state, 0, state.body, 0 );

	return true;

}
