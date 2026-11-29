#include "decompiler/managed/flow/flow.h"
#include "decompiler/managed/expressions/expressions.h"
#include "decompiler/managed/body/body.h"

void decompiler::managed::block_targets ( const il_block& item, base::list < int32_t >& out ) {

	out.clear ( );

	auto add = [ & ] ( int32_t target ) {

		if ( target < 0 )
			return;

		for ( int32_t have : out ) {

			if ( have == target )
				return;

		}

		out.push ( target );

	};

	switch ( item.exit ) {

		case exit_kind::FALL:
		case exit_kind::JUMP:
		case exit_kind::LEAVE:
			add ( item.taken );
			break;

		case exit_kind::BRANCH:
			add ( item.taken );
			add ( item.fall );
			break;

		case exit_kind::SWITCH:

			for ( int32_t target : item.cases )
				add ( target );

			add ( item.fall );

			break;

		default:
			break;

	}

}

bool decompiler::managed::is_scope_entry ( const method_state& state, int32_t block ) {

	for ( int32_t i = 1; i < state.scopes.count ( ); i++ ) {

		if ( state.scopes [ static_cast < size_t > ( i ) ].entry == block )
			return true;

	}

	return false;

}

void decompiler::managed::build_edges ( method_state& state ) {

	int32_t count = state.blocks.count ( );
	base::list < int32_t > targets;

	state.succs.clear ( );
	state.preds.clear ( );
	state.succs.resize ( static_cast < size_t > ( count ) );
	state.preds.resize ( static_cast < size_t > ( count ) );

	for ( int32_t b = 0; b < count; b++ ) {

		const il_block& item = state.blocks [ static_cast < size_t > ( b ) ];

		if ( item.absorbed || !item.simulated )
			continue;

		block_targets ( item, targets );

		for ( int32_t target : targets ) {

			state.succs [ static_cast < size_t > ( b ) ].push ( target );
			state.preds [ static_cast < size_t > ( target ) ].push ( b );

		}

	}

	for ( const il_region& region : state.regions ) {

		int32_t entry = state.scopes [ static_cast < size_t > ( region.try_scope ) ].entry;

		if ( entry < 0 )
			continue;

		for ( int32_t handler : region.handlers ) {

			const il_scope& scope = state.scopes [ static_cast < size_t > ( handler ) ];
			int32_t targets_of [ 2 ] = { scope.entry, scope.filter >= 0 ? state.scopes [ static_cast < size_t > ( scope.filter ) ].entry : -1 };

			for ( int32_t target : targets_of ) {

				if ( target < 0 )
					continue;

				state.succs [ static_cast < size_t > ( entry ) ].push ( target );
				state.preds [ static_cast < size_t > ( target ) ].push ( entry );

			}

		}

	}

}

bool decompiler::managed::empty_jump ( const method_state& state, int32_t block ) {

	const il_block& item = state.blocks [ static_cast < size_t > ( block ) ];

	if ( item.absorbed || !item.simulated || !item.steps.empty ( ) || item.entry_depth > 0 || item.entry_value >= 0 )
		return false;

	if ( item.exit != exit_kind::JUMP && item.exit != exit_kind::FALL )
		return false;

	if ( item.taken < 0 || item.taken == block || is_scope_entry ( state, block ) )
		return false;

	return state.blocks [ static_cast < size_t > ( item.taken ) ].scope == item.scope;

}

void decompiler::managed::thread_jumps ( method_state& state ) {

	auto thread = [ & ] ( int32_t target ) {

		for ( int32_t guard = 0; target >= 0 && guard < 32 && empty_jump ( state, target ); guard++ )
			target = state.blocks [ static_cast < size_t > ( target ) ].taken;

		return target;

	};

	for ( il_block& item : state.blocks ) {

		if ( item.absorbed || !item.simulated )
			continue;

		if ( item.exit == exit_kind::JUMP || item.exit == exit_kind::FALL || item.exit == exit_kind::LEAVE || item.exit == exit_kind::BRANCH )
			item.taken = thread ( item.taken );

		if ( item.exit == exit_kind::BRANCH || item.exit == exit_kind::SWITCH )
			item.fall = thread ( item.fall );

		for ( int32_t& target : item.cases )
			target = thread ( target );

	}

}

bool decompiler::managed::merge_conditions ( method_state& state ) {

	bool changed = false;

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		il_block& head = state.blocks [ static_cast < size_t > ( b ) ];

		if ( head.absorbed || !head.simulated || head.exit != exit_kind::BRANCH )
			continue;

		for ( int32_t side = 0; side < 2; side++ ) {

			int32_t inner = side == 0 ? head.fall : head.taken;

			if ( inner < 0 || inner == b )
				continue;

			const il_block& next = state.blocks [ static_cast < size_t > ( inner ) ];

			if ( next.absorbed || next.exit != exit_kind::BRANCH || !next.steps.empty ( ) || next.entry_depth > 0 || next.entry_value >= 0 || next.scope != head.scope || state.preds [ static_cast < size_t > ( inner ) ].count ( ) != 1 || is_scope_entry ( state, inner ) )
				continue;

			int32_t c1 = head.condition;
			int32_t c2 = next.condition;
			int32_t t1 = head.taken;
			int32_t f1 = head.fall;
			int32_t t2 = next.taken;
			int32_t f2 = next.fall;
			int32_t made = -1;
			int32_t taken = -1;
			int32_t fall = -1;

			if ( t2 == inner || f2 == inner || t2 == b || f2 == b )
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

			il_block& fixed = state.blocks [ static_cast < size_t > ( b ) ];

			fixed.condition = made;
			fixed.taken = taken;
			fixed.fall = fall;
			state.blocks [ static_cast < size_t > ( inner ) ].absorbed = true;
			build_edges ( state );
			changed = true;

			break;

		}

	}

	return changed;

}

void decompiler::managed::solve_dominators ( const base::list < base::list < int32_t > >& forward, const base::list < base::list < int32_t > >& backward, int32_t entry, base::list < int32_t >& idom, base::list < int32_t >& rank ) {

	int32_t count = forward.count ( );
	base::list < int32_t > order;
	base::list < int32_t > stack;
	base::list < int32_t > cursor;
	base::list < uint8_t > seen;

	idom.fill ( static_cast < size_t > ( count ), -1 );
	rank.fill ( static_cast < size_t > ( count ), -1 );
	seen.fill ( static_cast < size_t > ( count ), 0 );

	if ( entry < 0 || entry >= count )
		return;

	stack.push ( entry );
	cursor.push ( 0 );
	seen [ static_cast < size_t > ( entry ) ] = 1;

	while ( !stack.empty ( ) ) {

		int32_t top = stack.back ( );
		int32_t& at = cursor.back ( );
		const base::list < int32_t >& next = forward [ static_cast < size_t > ( top ) ];

		if ( at < next.count ( ) ) {

			int32_t target = next [ static_cast < size_t > ( at ) ];

			at++;

			if ( !seen [ static_cast < size_t > ( target ) ] ) {

				seen [ static_cast < size_t > ( target ) ] = 1;
				stack.push ( target );
				cursor.push ( 0 );

			}

			continue;

		}

		order.push ( top );
		stack.pop ( );
		cursor.pop ( );

	}

	for ( int32_t i = 0; i < order.count ( ); i++ )
		rank [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ] = order.count ( ) - 1 - i;

	idom [ static_cast < size_t > ( entry ) ] = entry;

	auto intersect = [ & ] ( int32_t a, int32_t b ) {

		for ( int32_t guard = 0; a != b && guard < 1000000; guard++ ) {

			while ( rank [ static_cast < size_t > ( a ) ] > rank [ static_cast < size_t > ( b ) ] )
				a = idom [ static_cast < size_t > ( a ) ];

			while ( rank [ static_cast < size_t > ( b ) ] > rank [ static_cast < size_t > ( a ) ] )
				b = idom [ static_cast < size_t > ( b ) ];

		}

		return a;

	};

	bool changed = true;

	for ( int32_t round = 0; changed && round < 1000; round++ ) {

		changed = false;

		for ( int32_t i = order.count ( ) - 1; i >= 0; i-- ) {

			int32_t node = order [ static_cast < size_t > ( i ) ];

			if ( node == entry )
				continue;

			int32_t chosen = -1;

			for ( int32_t pred : backward [ static_cast < size_t > ( node ) ] ) {

				if ( rank [ static_cast < size_t > ( pred ) ] < 0 || idom [ static_cast < size_t > ( pred ) ] < 0 )
					continue;

				chosen = chosen < 0 ? pred : intersect ( pred, chosen );

			}

			if ( chosen >= 0 && idom [ static_cast < size_t > ( node ) ] != chosen ) {

				idom [ static_cast < size_t > ( node ) ] = chosen;
				changed = true;

			}

		}

	}

}

void decompiler::managed::compute_dominators ( method_state& state ) {

	solve_dominators ( state.succs, state.preds, 0, state.idom, state.rank );

}

void decompiler::managed::compute_post_dominators ( method_state& state ) {

	int32_t count = state.blocks.count ( );
	base::list < base::list < int32_t > > forward;
	base::list < base::list < int32_t > > backward;
	base::list < int32_t > rank;

	forward.resize ( static_cast < size_t > ( count + 1 ) );
	backward.resize ( static_cast < size_t > ( count + 1 ) );

	base::list < int32_t > targets;

	for ( int32_t b = 0; b < count; b++ ) {

		const il_block& item = state.blocks [ static_cast < size_t > ( b ) ];

		if ( item.absorbed || !item.simulated )
			continue;

		block_targets ( item, targets );

		for ( int32_t succ : targets ) {

			if ( state.blocks [ static_cast < size_t > ( succ ) ].absorbed || !state.blocks [ static_cast < size_t > ( succ ) ].simulated )
				continue;

			backward [ static_cast < size_t > ( b ) ].push ( succ );
			forward [ static_cast < size_t > ( succ ) ].push ( b );

		}

		if ( item.exit == exit_kind::RETURN || item.exit == exit_kind::THROW || item.exit == exit_kind::RETHROW || item.exit == exit_kind::END_FINALLY || item.exit == exit_kind::END_FILTER || backward [ static_cast < size_t > ( b ) ].empty ( ) ) {

			forward [ static_cast < size_t > ( count ) ].push ( b );
			backward [ static_cast < size_t > ( b ) ].push ( count );

		}

	}

	solve_dominators ( forward, backward, count, state.ipdom, rank );

	for ( int32_t& value : state.ipdom ) {

		if ( value == count )
			value = -1;

	}

	state.ipdom.pop ( );

}

bool decompiler::managed::dominates ( const method_state& state, int32_t a, int32_t b ) {

	if ( a < 0 || b < 0 )
		return false;

	for ( int32_t guard = 0; guard < 100000; guard++ ) {

		if ( a == b )
			return true;

		int32_t up = state.idom [ static_cast < size_t > ( b ) ];

		if ( up < 0 || up == b )
			return false;

		b = up;

	}

	return false;

}

int32_t decompiler::managed::common_scope ( const method_state& state, int32_t a, int32_t b ) {

	for ( int32_t at = a; at >= 0; at = state.scopes [ static_cast < size_t > ( at ) ].parent ) {

		if ( scope_within ( state, b, at ) )
			return at;

	}

	return 0;

}

void decompiler::managed::find_loops ( method_state& state ) {

	int32_t count = state.blocks.count ( );

	state.loops.clear ( );
	state.loop_of.fill ( static_cast < size_t > ( count ), -1 );
	state.loop_open.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t h = 0; h < count; h++ ) {

		if ( state.rank [ static_cast < size_t > ( h ) ] < 0 )
			continue;

		base::list < int32_t > latches;

		for ( int32_t pred : state.preds [ static_cast < size_t > ( h ) ] ) {

			if ( dominates ( state, h, pred ) )
				latches.push ( pred );

		}

		if ( latches.empty ( ) )
			continue;

		loop_info& loop = state.loops.emplace ( );
		base::list < int32_t > work;

		loop.header = h;
		loop.body.fill ( static_cast < size_t > ( count ), 0 );
		loop.body [ static_cast < size_t > ( h ) ] = 1;
		loop.scope = state.blocks [ static_cast < size_t > ( h ) ].scope;

		for ( int32_t latch : latches ) {

			loop.scope = common_scope ( state, loop.scope, state.blocks [ static_cast < size_t > ( latch ) ].scope );

			if ( !loop.body [ static_cast < size_t > ( latch ) ] ) {

				loop.body [ static_cast < size_t > ( latch ) ] = 1;
				work.push ( latch );

			}

		}

		while ( !work.empty ( ) ) {

			int32_t node = work.back ( );

			work.pop ( );

			for ( int32_t pred : state.preds [ static_cast < size_t > ( node ) ] ) {

				if ( !loop.body [ static_cast < size_t > ( pred ) ] && state.rank [ static_cast < size_t > ( pred ) ] >= 0 ) {

					loop.body [ static_cast < size_t > ( pred ) ] = 1;
					work.push ( pred );

				}

			}

		}

		base::list < int32_t > exits;
		base::list < int32_t > weights;

		for ( int32_t b = 0; b < count; b++ ) {

			if ( !loop.body [ static_cast < size_t > ( b ) ] )
				continue;

			for ( int32_t succ : state.succs [ static_cast < size_t > ( b ) ] ) {

				if ( loop.body [ static_cast < size_t > ( succ ) ] )
					continue;

				bool known = false;

				for ( int32_t k = 0; k < exits.count ( ); k++ ) {

					if ( exits [ static_cast < size_t > ( k ) ] == succ ) {

						weights [ static_cast < size_t > ( k ) ]++;
						known = true;

					}

				}

				if ( !known ) {

					exits.push ( succ );
					weights.push ( 1 );

				}

			}

		}

		int32_t follow = -1;
		int32_t post = state.ipdom [ static_cast < size_t > ( h ) ];

		for ( int32_t exit : exits ) {

			if ( exit == post )
				follow = exit;

		}

		if ( follow < 0 ) {

			int32_t best = -1;

			for ( int32_t k = 0; k < exits.count ( ); k++ ) {

				int32_t exit = exits [ static_cast < size_t > ( k ) ];
				const il_block& item = state.blocks [ static_cast < size_t > ( exit ) ];
				bool terminal = item.exit == exit_kind::RETURN || item.exit == exit_kind::THROW;

				if ( terminal && exits.count ( ) > 1 )
					continue;

				if ( best < 0 || weights [ static_cast < size_t > ( k ) ] > weights [ static_cast < size_t > ( best ) ] || ( weights [ static_cast < size_t > ( k ) ] == weights [ static_cast < size_t > ( best ) ] && item.start > state.blocks [ static_cast < size_t > ( exits [ static_cast < size_t > ( best ) ] ) ].start ) )
					best = k;

			}

			follow = best >= 0 ? exits [ static_cast < size_t > ( best ) ] : -1;

		}

		if ( follow < 0 ) {

			for ( int32_t succ : state.succs [ static_cast < size_t > ( h ) ] ) {

				for ( int32_t exit : exits ) {

					if ( exit == succ && follow < 0 )
						follow = exit;

				}

			}

		}

		loop.follow = follow;
		state.loop_of [ static_cast < size_t > ( h ) ] = state.loops.count ( ) - 1;

	}

}

int32_t decompiler::managed::reach_count ( const method_state& state, int32_t from, int32_t to, int32_t scope, int32_t avoid, bool& found ) {

	base::list < uint8_t > seen;
	base::list < int32_t > work;
	int32_t total = 0;

	found = false;

	if ( from < 0 )
		return 0;

	seen.fill ( static_cast < size_t > ( state.blocks.count ( ) ), 0 );
	work.push ( from );
	seen [ static_cast < size_t > ( from ) ] = 1;

	while ( !work.empty ( ) ) {

		int32_t node = work.back ( );

		work.pop ( );
		total++;

		if ( node == to ) {

			found = true;

			continue;

		}

		for ( int32_t succ : state.succs [ static_cast < size_t > ( node ) ] ) {

			if ( seen [ static_cast < size_t > ( succ ) ] )
				continue;

			seen [ static_cast < size_t > ( succ ) ] = 1;

			if ( succ == to ) {

				found = true;

				continue;

			}

			if ( succ == avoid || !scope_within ( state, state.blocks [ static_cast < size_t > ( succ ) ].scope, scope ) )
				continue;

			work.push ( succ );

		}

	}

	return total;

}

bool decompiler::managed::analyze_flow ( method_state& state ) {

	build_edges ( state );
	thread_jumps ( state );
	build_edges ( state );

	int32_t rounds = 0;

	while ( rounds++ < 64 && merge_conditions ( state ) )
		build_edges ( state );

	build_edges ( state );
	compute_dominators ( state );

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ )
		state.blocks [ static_cast < size_t > ( b ) ].reachable = state.rank [ static_cast < size_t > ( b ) ] >= 0;

	compute_post_dominators ( state );
	find_loops ( state );

	return true;

}
