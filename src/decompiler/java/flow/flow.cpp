#include "decompiler/java/flow/flow.h"

bool decompiler::java::is_exit ( const block& item ) {

	return item.exit == exit_kind::RETURN || item.exit == exit_kind::THROW;

}

int32_t decompiler::java::live_blocks ( const method_state& state ) {

	int32_t total = 0;

	for ( const block& item : state.blocks )
		total += item.absorbed || !item.reachable ? 0 : 1;

	return total;

}

void decompiler::java::build_edges ( method_state& state ) {

	int32_t count = state.blocks.count ( );

	state.succs.clear ( );
	state.preds.clear ( );
	state.normal_succs.clear ( );
	state.guards.clear ( );
	state.succs.resize ( static_cast < size_t > ( count ) );
	state.preds.resize ( static_cast < size_t > ( count ) );
	state.normal_succs.resize ( static_cast < size_t > ( count ) );
	state.guards.resize ( static_cast < size_t > ( count ) );

	auto link = [ & ] ( int32_t from, int32_t to, bool normal ) {

		if ( to < 0 || to >= count || block_at ( state, to ).absorbed )
			return;

		base::list < int32_t >& out = state.succs [ static_cast < size_t > ( from ) ];

		if ( normal ) {

			base::list < int32_t >& plain = state.normal_succs [ static_cast < size_t > ( from ) ];
			bool listed = false;

			for ( int32_t have : plain )
				listed = listed || have == to;

			if ( !listed )
				plain.push ( to );

		}

		for ( int32_t have : out ) {

			if ( have == to )
				return;

		}

		out.push ( to );
		state.preds [ static_cast < size_t > ( to ) ].push ( from );

	};

	for ( int32_t b = 0; b < count; b++ ) {

		const block& item = block_at ( state, b );

		if ( item.absorbed )
			continue;

		switch ( item.exit ) {

			case exit_kind::FALL:
			case exit_kind::JUMP:
				link ( b, item.taken, true );
				break;

			case exit_kind::BRANCH:
				link ( b, item.taken, true );
				link ( b, item.fall, true );
				break;

			case exit_kind::SWITCH:

				for ( int32_t target : item.cases )
					link ( b, target, true );

				link ( b, item.fall, true );

				break;

			default:
				break;

		}

	}

	for ( int32_t h = 0; h < state.handlers.count ( ); h++ ) {

		const catch_entry& entry = state.handlers [ static_cast < size_t > ( h ) ];

		if ( entry.block < 0 )
			continue;

		for ( int32_t b = 0; b < count; b++ ) {

			const block& item = block_at ( state, b );

			if ( item.absorbed || item.start < entry.start || item.start >= entry.end )
				continue;

			state.guards [ static_cast < size_t > ( b ) ].push ( h );
			link ( b, entry.block, false );

		}

	}

}

void decompiler::java::solve_dominators ( const base::list < base::list < int32_t > >& forward, const base::list < base::list < int32_t > >& backward, int32_t entry, base::list < int32_t >& idom, base::list < int32_t >& rank ) {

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

			int32_t item = order [ static_cast < size_t > ( i ) ];

			if ( item == entry )
				continue;

			int32_t chosen = -1;

			for ( int32_t pred : backward [ static_cast < size_t > ( item ) ] ) {

				if ( rank [ static_cast < size_t > ( pred ) ] < 0 || idom [ static_cast < size_t > ( pred ) ] < 0 )
					continue;

				chosen = chosen < 0 ? pred : intersect ( pred, chosen );

			}

			if ( chosen >= 0 && idom [ static_cast < size_t > ( item ) ] != chosen ) {

				idom [ static_cast < size_t > ( item ) ] = chosen;
				changed = true;

			}

		}

	}

}

void decompiler::java::compute_dominators ( method_state& state ) {

	solve_dominators ( state.succs, state.preds, 0, state.idom, state.rank );

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ )
		block_at ( state, b ).reachable = state.rank [ static_cast < size_t > ( b ) ] >= 0 && !block_at ( state, b ).absorbed;

}

void decompiler::java::compute_post_dominators ( method_state& state ) {

	int32_t count = state.blocks.count ( );
	base::list < base::list < int32_t > > forward;
	base::list < base::list < int32_t > > backward;
	base::list < int32_t > rank;

	forward.resize ( static_cast < size_t > ( count + 1 ) );
	backward.resize ( static_cast < size_t > ( count + 1 ) );

	for ( int32_t b = 0; b < count; b++ ) {

		const block& item = block_at ( state, b );

		if ( item.absorbed || !item.reachable )
			continue;

		for ( int32_t succ : state.normal_succs [ static_cast < size_t > ( b ) ] ) {

			forward [ static_cast < size_t > ( succ ) ].push ( b );
			backward [ static_cast < size_t > ( b ) ].push ( succ );

		}

		if ( is_exit ( item ) || state.normal_succs [ static_cast < size_t > ( b ) ].empty ( ) ) {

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

bool decompiler::java::dominates ( const method_state& state, int32_t a, int32_t b ) {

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

bool decompiler::java::scope_within ( const method_state& state, int32_t scope, int32_t outer ) {

	for ( int32_t at = scope; at >= 0; at = state.scopes [ static_cast < size_t > ( at ) ].parent ) {

		if ( at == outer )
			return true;

	}

	return false;

}

int32_t decompiler::java::child_scope ( const method_state& state, int32_t scope, int32_t outer ) {

	for ( int32_t at = scope; at >= 0; at = state.scopes [ static_cast < size_t > ( at ) ].parent ) {

		if ( state.scopes [ static_cast < size_t > ( at ) ].parent == outer )
			return at;

	}

	return -1;

}

int32_t decompiler::java::common_scope ( const method_state& state, int32_t a, int32_t b ) {

	for ( int32_t at = a; at >= 0; at = state.scopes [ static_cast < size_t > ( at ) ].parent ) {

		if ( scope_within ( state, b, at ) )
			return at;

	}

	return 0;

}

void decompiler::java::find_loops ( method_state& state ) {

	int32_t count = state.blocks.count ( );

	state.loops.clear ( );
	state.loop_of.fill ( static_cast < size_t > ( count ), -1 );
	state.loop_open.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t h = 0; h < count; h++ ) {

		if ( !block_at ( state, h ).reachable )
			continue;

		base::list < int32_t > latches;

		for ( int32_t pred : state.preds [ static_cast < size_t > ( h ) ] ) {

			bool normal = false;

			for ( int32_t succ : state.normal_succs [ static_cast < size_t > ( pred ) ] )
				normal = normal || succ == h;

			if ( normal && dominates ( state, h, pred ) )
				latches.push ( pred );

		}

		if ( latches.empty ( ) )
			continue;

		loop_info& loop = state.loops.emplace ( );
		base::list < int32_t > work;

		loop.header = h;
		loop.body.fill ( static_cast < size_t > ( count ), 0 );
		loop.body [ static_cast < size_t > ( h ) ] = 1;
		loop.scope = block_at ( state, h ).scope;
		loop.latch = latches.count ( ) == 1 ? latches [ 0 ] : -1;

		for ( int32_t latch : latches ) {

			loop.scope = common_scope ( state, loop.scope, block_at ( state, latch ).scope );

			if ( !loop.body [ static_cast < size_t > ( latch ) ] ) {

				loop.body [ static_cast < size_t > ( latch ) ] = 1;
				work.push ( latch );

			}

		}

		while ( !work.empty ( ) ) {

			int32_t item = work.back ( );

			work.pop ( );

			for ( int32_t pred : state.preds [ static_cast < size_t > ( item ) ] ) {

				if ( !loop.body [ static_cast < size_t > ( pred ) ] && block_at ( state, pred ).reachable && dominates ( state, h, pred ) ) {

					loop.body [ static_cast < size_t > ( pred ) ] = 1;
					work.push ( pred );

				}

			}

		}

		state.loop_of [ static_cast < size_t > ( h ) ] = state.loops.count ( ) - 1;

	}

	for ( int32_t l = 0; l < state.loops.count ( ); l++ ) {

		loop_info& loop = state.loops [ static_cast < size_t > ( l ) ];
		int32_t h = loop.header;
		int32_t enclosing = -1;
		int32_t smallest = count + 1;

		for ( int32_t o = 0; o < state.loops.count ( ); o++ ) {

			if ( o == l || !state.loops [ static_cast < size_t > ( o ) ].body [ static_cast < size_t > ( h ) ] )
				continue;

			int32_t size = 0;

			for ( uint8_t value : state.loops [ static_cast < size_t > ( o ) ].body )
				size += value;

			if ( size < smallest ) {

				smallest = size;
				enclosing = o;

			}

		}

		base::list < int32_t > exits;
		base::list < int32_t > weights;

		for ( int32_t b = 0; b < count; b++ ) {

			if ( !loop.body [ static_cast < size_t > ( b ) ] )
				continue;

			for ( int32_t succ : state.normal_succs [ static_cast < size_t > ( b ) ] ) {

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

			for ( int32_t succ : state.normal_succs [ static_cast < size_t > ( h ) ] ) {

				for ( int32_t exit : exits ) {

					if ( exit == succ && follow < 0 && !is_exit ( block_at ( state, exit ) ) )
						follow = exit;

				}

			}

		}

		if ( follow < 0 ) {

			int32_t best = -1;

			for ( int32_t k = 0; k < exits.count ( ); k++ ) {

				int32_t exit = exits [ static_cast < size_t > ( k ) ];
				const block& item = block_at ( state, exit );

				if ( is_exit ( item ) && exits.count ( ) > 1 )
					continue;

				if ( best < 0 || weights [ static_cast < size_t > ( k ) ] > weights [ static_cast < size_t > ( best ) ] || ( weights [ static_cast < size_t > ( k ) ] == weights [ static_cast < size_t > ( best ) ] && item.start > block_at ( state, exits [ static_cast < size_t > ( best ) ] ).start ) )
					best = k;

			}

			follow = best >= 0 ? exits [ static_cast < size_t > ( best ) ] : -1;

		}

		if ( enclosing >= 0 && follow >= 0 && !state.loops [ static_cast < size_t > ( enclosing ) ].body [ static_cast < size_t > ( follow ) ] ) {

			int32_t best = -1;

			for ( int32_t k = 0; k < exits.count ( ); k++ ) {

				int32_t exit = exits [ static_cast < size_t > ( k ) ];

				if ( !state.loops [ static_cast < size_t > ( enclosing ) ].body [ static_cast < size_t > ( exit ) ] || is_exit ( block_at ( state, exit ) ) )
					continue;

				if ( best < 0 || weights [ static_cast < size_t > ( k ) ] > weights [ static_cast < size_t > ( best ) ] )
					best = k;

			}

			if ( best >= 0 )
				follow = exits [ static_cast < size_t > ( best ) ];

		}

		if ( follow >= 0 && !scope_within ( state, block_at ( state, follow ).scope, loop.scope ) ) {

			int32_t outer = -1;

			for ( int32_t exit : exits ) {

				if ( outer < 0 && scope_within ( state, block_at ( state, exit ).scope, loop.scope ) && !is_exit ( block_at ( state, exit ) ) )
					outer = exit;

			}

			follow = outer;

		}

		loop.follow = follow;

		if ( loop.latch >= 0 && loop.latch != h ) {

			const block& tail = block_at ( state, loop.latch );
			bool simple = tail.exit == exit_kind::JUMP || tail.exit == exit_kind::FALL;

			for ( const step& item : tail.steps )
				simple = simple && item.kind == step_kind::STORE;

			loop.update = simple && !tail.steps.empty ( ) && state.preds [ static_cast < size_t > ( loop.latch ) ].count ( ) > 1 && tail.scope == loop.scope;

		}

	}

}

int32_t decompiler::java::reach_count ( const method_state& state, int32_t from, int32_t to, int32_t scope, int32_t avoid, bool& found ) {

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

		int32_t item = work.back ( );

		work.pop ( );
		total++;

		if ( item == to ) {

			found = true;

			continue;

		}

		for ( int32_t succ : state.normal_succs [ static_cast < size_t > ( item ) ] ) {

			if ( seen [ static_cast < size_t > ( succ ) ] )
				continue;

			seen [ static_cast < size_t > ( succ ) ] = 1;

			if ( succ == to ) {

				found = true;

				continue;

			}

			if ( succ == avoid || !scope_within ( state, block_at ( state, succ ).scope, scope ) )
				continue;

			work.push ( succ );

		}

	}

	return total;

}
