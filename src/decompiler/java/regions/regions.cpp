#include "decompiler/java/regions/regions.h"
#include "decompiler/java/flow/flow.h"
#include "decompiler/java/types/types.h"

void decompiler::java::protected_set ( const method_state& state, int32_t handler, base::list < uint8_t >& out ) {

	out.fill ( static_cast < size_t > ( state.blocks.count ( ) ), 0 );

	for ( const catch_entry& entry : state.handlers ) {

		if ( entry.block != handler )
			continue;

		for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

			const block& item = block_at ( state, b );

			if ( !item.absorbed && item.reachable && item.start >= entry.start && item.start < entry.end )
				out [ static_cast < size_t > ( b ) ] = 1;

		}

	}

}

void decompiler::java::group_regions ( method_state& state ) {

	state.regions.clear ( );

	for ( catch_entry& entry : state.handlers ) {

		if ( entry.block >= 0 && block_at ( state, entry.block ).start >= entry.start && block_at ( state, entry.block ).start < entry.end )
			entry.block = -1;

	}

	base::list < int32_t > heads;
	base::list < uint32_t > starts;
	base::list < uint32_t > ends;
	base::list < uint8_t > any;

	for ( const catch_entry& entry : state.handlers ) {

		if ( entry.block < 0 )
			continue;

		int32_t found = -1;

		for ( int32_t k = 0; k < heads.count ( ); k++ ) {

			if ( heads [ static_cast < size_t > ( k ) ] == entry.block )
				found = k;

		}

		if ( found < 0 ) {

			heads.push ( entry.block );
			starts.push ( entry.start );
			ends.push ( entry.end );
			any.push ( entry.any ? 1 : 0 );

			continue;

		}

		if ( entry.start < starts [ static_cast < size_t > ( found ) ] ) {

			starts [ static_cast < size_t > ( found ) ] = entry.start;
			ends [ static_cast < size_t > ( found ) ] = entry.end;

		}

		if ( !entry.any )
			any [ static_cast < size_t > ( found ) ] = 0;

	}

	for ( int32_t k = 0; k < heads.count ( ); k++ ) {

		if ( any [ static_cast < size_t > ( k ) ] )
			continue;

		int32_t found = -1;

		for ( int32_t r = 0; r < state.regions.count ( ); r++ ) {

			if ( state.regions [ static_cast < size_t > ( r ) ].start == starts [ static_cast < size_t > ( k ) ] && state.regions [ static_cast < size_t > ( r ) ].end == ends [ static_cast < size_t > ( k ) ] && !state.regions [ static_cast < size_t > ( r ) ].handlers.empty ( ) )
				found = r;

		}

		if ( found < 0 ) {

			region_info& made = state.regions.emplace ( );

			made.start = starts [ static_cast < size_t > ( k ) ];
			made.end = ends [ static_cast < size_t > ( k ) ];
			found = state.regions.count ( ) - 1;

		}

		state.regions [ static_cast < size_t > ( found ) ].handlers.push ( heads [ static_cast < size_t > ( k ) ] );

	}

	for ( int32_t k = 0; k < heads.count ( ); k++ ) {

		if ( !any [ static_cast < size_t > ( k ) ] )
			continue;

		int32_t head = heads [ static_cast < size_t > ( k ) ];
		int32_t found = -1;

		for ( int32_t r = 0; r < state.regions.count ( ) && found < 0; r++ ) {

			region_info& item = state.regions [ static_cast < size_t > ( r ) ];

			if ( item.finally_block >= 0 || item.handlers.empty ( ) )
				continue;

			for ( int32_t handler : item.handlers ) {

				uint32_t at = block_at ( state, handler ).start;

				for ( const catch_entry& entry : state.handlers ) {

					if ( entry.block == head && at >= entry.start && at < entry.end )
						found = r;

				}

			}

		}

		for ( int32_t r = 0; r < state.regions.count ( ) && found < 0; r++ ) {

			region_info& item = state.regions [ static_cast < size_t > ( r ) ];

			if ( item.finally_block < 0 && !item.handlers.empty ( ) && item.start == starts [ static_cast < size_t > ( k ) ] && item.end == ends [ static_cast < size_t > ( k ) ] )
				found = r;

		}

		if ( found < 0 ) {

			region_info& made = state.regions.emplace ( );

			made.start = starts [ static_cast < size_t > ( k ) ];
			made.end = ends [ static_cast < size_t > ( k ) ];
			found = state.regions.count ( ) - 1;

		}

		state.regions [ static_cast < size_t > ( found ) ].finally_block = head;

	}

}

bool decompiler::java::rethrow_of ( const method_state& state, const block& item, int32_t variable ) {

	if ( item.exit != exit_kind::THROW || item.value < 0 )
		return false;

	const node& value = node_at ( state, item.value );

	return value.kind == node_kind::STORAGE && value.variable == variable;

}

bool decompiler::java::match_copy ( method_state& state, int32_t f, int32_t fi, int32_t x, int32_t xi, int32_t variable, copy_match& match ) {

	if ( f < 0 || x < 0 || match.failed )
		return false;

	if ( fi == 0 && xi == 0 ) {

		int32_t have = match.mapped [ static_cast < size_t > ( f ) ];

		if ( have >= 0 )
			return have == x;

		match.mapped [ static_cast < size_t > ( f ) ] = x;

	}

	const block& from = block_at ( state, f );
	const block& copy = block_at ( state, x );
	int32_t length = from.steps.count ( ) - fi;

	if ( length < 0 || xi + length > copy.steps.count ( ) )
		return false;

	for ( int32_t k = 0; k < length; k++ ) {

		if ( !same_step ( state, from.steps [ static_cast < size_t > ( fi + k ) ], copy.steps [ static_cast < size_t > ( xi + k ) ], true ) )
			return false;

	}

	if ( rethrow_of ( state, from, variable ) ) {

		if ( match.end_block >= 0 && ( match.end_block != x || match.end_step != xi + length ) )
			return false;

		match.end_block = x;
		match.end_step = xi + length;

		return true;

	}

	if ( xi + length != copy.steps.count ( ) || from.exit != copy.exit )
		return false;

	switch ( from.exit ) {

		case exit_kind::FALL:
		case exit_kind::JUMP:
			return match_copy ( state, from.taken, 0, copy.taken, 0, variable, match );

		case exit_kind::BRANCH:

			if ( !same_node ( state, from.condition, copy.condition, true ) )
				return false;

			return match_copy ( state, from.taken, 0, copy.taken, 0, variable, match ) && match_copy ( state, from.fall, 0, copy.fall, 0, variable, match );

		case exit_kind::SWITCH: {

			if ( !same_node ( state, from.value, copy.value, true ) || from.keys.count ( ) != copy.keys.count ( ) )
				return false;

			for ( int32_t k = 0; k < from.keys.count ( ); k++ ) {

				if ( from.keys [ static_cast < size_t > ( k ) ] != copy.keys [ static_cast < size_t > ( k ) ] || !match_copy ( state, from.cases [ static_cast < size_t > ( k ) ], 0, copy.cases [ static_cast < size_t > ( k ) ], 0, variable, match ) )
					return false;

			}

			return match_copy ( state, from.fall, 0, copy.fall, 0, variable, match );

		}

		case exit_kind::RETURN:
		case exit_kind::THROW:
			return same_node ( state, from.value, copy.value, true );

		default:
			return false;

	}

}

bool decompiler::java::strip_finally ( method_state& state, int32_t region ) {

	region_info info = state.regions [ static_cast < size_t > ( region ) ];
	int32_t f = info.finally_block;
	int32_t count = state.blocks.count ( );

	if ( f < 0 || block_at ( state, f ).steps.empty ( ) )
		return false;

	const step& first = block_at ( state, f ).steps [ 0 ];

	if ( first.kind != step_kind::STORE || node_at ( state, first.target ).kind != node_kind::STORAGE || first.value < 0 || node_at ( state, first.value ).kind != node_kind::CAUGHT )
		return false;

	int32_t variable = node_at ( state, first.target ).variable;

	if ( variable < 0 || state.variables [ static_cast < size_t > ( variable ) ].uses < 1 )
		return false;

	base::list < uint8_t > inside;
	base::list < uint8_t > handled;
	base::list < uint8_t > part;

	protected_set ( state, f, inside );
	dominated_set ( state, f, handled );

	for ( int32_t handler : info.handlers ) {

		protected_set ( state, handler, part );

		for ( int32_t b = 0; b < count; b++ )
			inside [ static_cast < size_t > ( b ) ] |= part [ static_cast < size_t > ( b ) ];

	}

	int32_t rethrows = 0;

	for ( int32_t b = 0; b < count; b++ ) {

		if ( handled [ static_cast < size_t > ( b ) ] && rethrow_of ( state, block_at ( state, b ), variable ) )
			rethrows++;

	}

	if ( !rethrows || rethrows != state.variables [ static_cast < size_t > ( variable ) ].uses )
		return false;

	base::list < int32_t > exits;

	for ( int32_t b = 0; b < count; b++ ) {

		const block& item = block_at ( state, b );

		if ( !inside [ static_cast < size_t > ( b ) ] || item.absorbed || !item.reachable )
			continue;

		if ( item.exit == exit_kind::RETURN )
			return false;

		for ( int32_t succ : state.normal_succs [ static_cast < size_t > ( b ) ] ) {

			if ( inside [ static_cast < size_t > ( succ ) ] || handled [ static_cast < size_t > ( succ ) ] )
				continue;

			bool known = false;

			for ( int32_t have : exits )
				known = known || have == succ;

			if ( !known )
				exits.push ( succ );

		}

	}

	base::list < copy_match > matches;
	base::list < int32_t > trailing;
	base::list < int32_t > kept;
	int32_t tail_length = block_at ( state, f ).steps.count ( ) - 1;
	bool single = rethrow_of ( state, block_at ( state, f ), variable );

	for ( int32_t x : exits ) {

		copy_match trial;

		trial.mapped.fill ( static_cast < size_t > ( count ), -1 );

		if ( match_copy ( state, f, 1, x, 0, variable, trial ) && trial.end_block >= 0 ) {

			kept.push ( x );
			matches.push ( trial );

			continue;

		}

		if ( !single || tail_length <= 0 )
			return false;

		for ( int32_t pred : state.preds [ static_cast < size_t > ( x ) ] ) {

			if ( !inside [ static_cast < size_t > ( pred ) ] )
				continue;

			const block& from = block_at ( state, pred );
			int32_t have = from.steps.count ( );

			if ( have < tail_length )
				return false;

			for ( int32_t k = 0; k < tail_length; k++ ) {

				if ( !same_step ( state, block_at ( state, f ).steps [ static_cast < size_t > ( 1 + k ) ], from.steps [ static_cast < size_t > ( have - tail_length + k ) ], true ) )
					return false;

			}

			bool known = false;

			for ( int32_t value : trailing )
				known = known || value == pred;

			if ( !known )
				trailing.push ( pred );

		}

	}

	exits = kept;

	for ( int32_t m = 0; m < matches.count ( ); m++ ) {

		copy_match& match = matches [ static_cast < size_t > ( m ) ];
		int32_t x = exits [ static_cast < size_t > ( m ) ];

		for ( int32_t b = 0; b < count; b++ ) {

			int32_t image = match.mapped [ static_cast < size_t > ( b ) ];

			if ( image < 0 || image == match.end_block )
				continue;

			for ( int32_t pred : state.preds [ static_cast < size_t > ( image ) ] ) {

				bool mapped = false;

				for ( int32_t k = 0; k < count; k++ )
					mapped = mapped || match.mapped [ static_cast < size_t > ( k ) ] == pred;

				if ( !mapped && !( image == x && inside [ static_cast < size_t > ( pred ) ] ) )
					return false;

			}

		}

		if ( match.end_block == x ) {

			for ( int32_t pred : state.preds [ static_cast < size_t > ( x ) ] ) {

				if ( !inside [ static_cast < size_t > ( pred ) ] )
					return false;

			}

		}

	}

	for ( int32_t m = 0; m < matches.count ( ); m++ ) {

		copy_match& match = matches [ static_cast < size_t > ( m ) ];
		int32_t x = exits [ static_cast < size_t > ( m ) ];
		int32_t end = match.end_block;

		block_at ( state, end ).steps.remove_range ( 0, static_cast < size_t > ( match.end_step ) );

		for ( int32_t b = 0; b < count; b++ ) {

			int32_t image = match.mapped [ static_cast < size_t > ( b ) ];

			if ( image >= 0 && image != end ) {

				block_at ( state, image ).absorbed = true;
				block_at ( state, image ).steps.clear ( );

			}

		}

		if ( x != end ) {

			for ( int32_t b = 0; b < count; b++ ) {

				if ( !inside [ static_cast < size_t > ( b ) ] )
					continue;

				block& item = block_at ( state, b );

				if ( item.taken == x )
					item.taken = end;

				if ( item.fall == x )
					item.fall = end;

				for ( int32_t& target : item.cases ) {

					if ( target == x )
						target = end;

				}

			}

		}

	}

	for ( int32_t pred : trailing ) {

		block& item = block_at ( state, pred );

		item.steps.remove_range ( static_cast < size_t > ( item.steps.count ( ) - tail_length ), static_cast < size_t > ( tail_length ) );

	}

	block_at ( state, f ).steps.remove_at ( 0 );

	for ( int32_t b = 0; b < count; b++ ) {

		block& item = block_at ( state, b );

		if ( handled [ static_cast < size_t > ( b ) ] && rethrow_of ( state, item, variable ) ) {

			item.exit = exit_kind::NONE;
			item.value = -1;

		}

	}

	build_edges ( state );

	for ( int32_t m = 0; m < matches.count ( ); m++ ) {

		int32_t end = matches [ static_cast < size_t > ( m ) ].end_block;
		const block& tail = block_at ( state, end );

		if ( tail.absorbed || !is_exit ( tail ) || state.preds [ static_cast < size_t > ( end ) ].count ( ) != 1 )
			continue;

		int32_t pred = state.preds [ static_cast < size_t > ( end ) ] [ 0 ];
		block& head = block_at ( state, pred );

		if ( !inside [ static_cast < size_t > ( pred ) ] || ( head.exit != exit_kind::JUMP && head.exit != exit_kind::FALL ) || head.taken != end )
			continue;

		block moved = tail;

		for ( const step& entry : moved.steps )
			head.steps.push ( entry );

		head.exit = moved.exit;
		head.value = moved.value;
		head.taken = -1;
		head.last_address = moved.last_address;
		block_at ( state, end ).absorbed = true;
		block_at ( state, end ).steps.clear ( );
		build_edges ( state );

	}

	return true;

}

void decompiler::java::process_finally ( method_state& state ) {

	build_edges ( state );
	compute_dominators ( state );

	for ( int32_t r = 0; r < state.regions.count ( ); r++ ) {

		if ( state.regions [ static_cast < size_t > ( r ) ].finally_block < 0 )
			continue;

		bool ok = strip_finally ( state, r );

		state.regions [ static_cast < size_t > ( r ) ].finally_ok = ok;
		build_edges ( state );
		compute_dominators ( state );

	}

}

void decompiler::java::dominated_set ( const method_state& state, int32_t head, base::list < uint8_t >& out ) {

	out.fill ( static_cast < size_t > ( state.blocks.count ( ) ), 0 );

	if ( head < 0 )
		return;

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		const block& item = block_at ( state, b );

		if ( !item.absorbed && item.reachable && dominates ( state, head, b ) )
			out [ static_cast < size_t > ( b ) ] = 1;

	}

}

void decompiler::java::build_scopes ( method_state& state ) {

	int32_t count = state.blocks.count ( );

	state.scopes.clear ( );

	scope_info& root = state.scopes.emplace ( );

	root.kind = scope_kind::METHOD;
	root.member.fill ( static_cast < size_t > ( count ), 1 );
	root.size = count;

	base::list < int32_t > order;
	base::list < int32_t > extent;

	for ( int32_t r = 0; r < state.regions.count ( ); r++ ) {

		const region_info& item = state.regions [ static_cast < size_t > ( r ) ];
		base::list < uint8_t > part;
		int32_t total = 0;

		if ( !item.handlers.empty ( ) ) {

			for ( int32_t handler : item.handlers ) {

				protected_set ( state, handler, part );

				for ( uint8_t value : part )
					total += value;

				dominated_set ( state, handler, part );

				for ( uint8_t value : part )
					total += value;

			}

		} else {

			protected_set ( state, item.finally_block, part );

			for ( uint8_t value : part )
				total += value;

		}

		order.push ( r );
		extent.push ( total );

	}

	for ( int32_t i = 1; i < order.count ( ); i++ ) {

		for ( int32_t k = i; k > 0 && extent [ static_cast < size_t > ( order [ static_cast < size_t > ( k ) ] ) ] > extent [ static_cast < size_t > ( order [ static_cast < size_t > ( k - 1 ) ] ) ]; k-- ) {

			int32_t hold = order [ static_cast < size_t > ( k ) ];

			order [ static_cast < size_t > ( k ) ] = order [ static_cast < size_t > ( k - 1 ) ];
			order [ static_cast < size_t > ( k - 1 ) ] = hold;

		}

	}

	auto size_of = [ & ] ( const base::list < uint8_t >& set ) {

		int32_t total = 0;

		for ( uint8_t value : set )
			total += value;

		return total;

	};

	auto parent_for = [ & ] ( const base::list < uint8_t >& set, int32_t region ) {

		int32_t best = 0;
		int32_t wanted = size_of ( set );

		for ( int32_t s = 1; s < state.scopes.count ( ); s++ ) {

			const scope_info& other = state.scopes [ static_cast < size_t > ( s ) ];

			if ( other.region == region || other.size < wanted )
				continue;

			bool contains = true;

			for ( int32_t b = 0; b < count && contains; b++ ) {

				if ( set [ static_cast < size_t > ( b ) ] && !other.member [ static_cast < size_t > ( b ) ] )
					contains = false;

			}

			if ( contains && ( best == 0 || other.size <= state.scopes [ static_cast < size_t > ( best ) ].size ) )
				best = s;

		}

		return best;

	};

	for ( int32_t r : order ) {

		region_info& item = state.regions [ static_cast < size_t > ( r ) ];
		base::list < uint8_t > tried;
		base::list < uint8_t > part;

		tried.fill ( static_cast < size_t > ( count ), 0 );

		if ( !item.handlers.empty ( ) ) {

			for ( int32_t handler : item.handlers ) {

				protected_set ( state, handler, part );

				for ( int32_t b = 0; b < count; b++ )
					tried [ static_cast < size_t > ( b ) ] |= part [ static_cast < size_t > ( b ) ];

			}

		} else
			protected_set ( state, item.finally_block, tried );

		if ( !size_of ( tried ) )
			continue;

		int32_t parent = parent_for ( tried, r );
		int32_t try_scope = state.scopes.count ( );

		{

			scope_info& made = state.scopes.emplace ( );

			made.kind = scope_kind::TRY;
			made.parent = parent;
			made.region = r;
			made.member = tried;
			made.size = size_of ( tried );

		}

		item.try_scope = try_scope;

		base::list < uint8_t > used = tried;
		base::list < int32_t > heads = item.handlers;

		if ( item.finally_block >= 0 )
			heads.push ( item.finally_block );

		for ( int32_t k = 0; k < heads.count ( ); k++ ) {

			int32_t handler = heads [ static_cast < size_t > ( k ) ];
			bool is_finally = handler == item.finally_block;
			base::list < uint8_t > body;

			dominated_set ( state, handler, body );

			for ( int32_t b = 0; b < count; b++ ) {

				if ( used [ static_cast < size_t > ( b ) ] || ( parent > 0 && !state.scopes [ static_cast < size_t > ( parent ) ].member [ static_cast < size_t > ( b ) ] ) )
					body [ static_cast < size_t > ( b ) ] = 0;

			}

			body [ static_cast < size_t > ( handler ) ] = 1;

			for ( int32_t b = 0; b < count; b++ )
				used [ static_cast < size_t > ( b ) ] |= body [ static_cast < size_t > ( b ) ];

			scope_info& made = state.scopes.emplace ( );

			made.kind = is_finally && item.finally_ok ? scope_kind::FINALLY : scope_kind::CATCH;
			made.parent = parent;
			made.region = r;
			made.entry = handler;
			made.member = body;
			made.size = size_of ( body );

			if ( is_finally && item.finally_ok )
				item.finally_scope = state.scopes.count ( ) - 1;

			if ( is_finally && !item.finally_ok ) {

				java_type thrown;

				thrown.kind = type_kind::OBJECT;
				thrown.name = add_text ( state, L"java.lang.Throwable" );
				state.scopes.back ( ).types.push ( thrown );

			} else {

				for ( const catch_entry& entry : state.handlers ) {

					if ( entry.block != handler || entry.any )
						continue;

					bool known = false;

					for ( const java_type& have : state.scopes.back ( ).types )
						known = known || same_type ( state, have, entry.type );

					if ( !known )
						state.scopes.back ( ).types.push ( entry.type );

				}

			}

		}

	}

	for ( int32_t s = 0; s < state.scopes.count ( ); s++ ) {

		scope_info& item = state.scopes [ static_cast < size_t > ( s ) ];
		int32_t depth = 0;

		for ( int32_t at = item.parent; at >= 0; at = state.scopes [ static_cast < size_t > ( at ) ].parent )
			depth++;

		item.depth = depth;

	}

	for ( int32_t b = 0; b < count; b++ ) {

		int32_t best = 0;

		for ( int32_t s = 1; s < state.scopes.count ( ); s++ ) {

			if ( state.scopes [ static_cast < size_t > ( s ) ].member [ static_cast < size_t > ( b ) ] && state.scopes [ static_cast < size_t > ( s ) ].depth >= state.scopes [ static_cast < size_t > ( best ) ].depth )
				best = s;

		}

		block_at ( state, b ).scope = best;

	}

	for ( int32_t s = 1; s < state.scopes.count ( ); s++ ) {

		scope_info& item = state.scopes [ static_cast < size_t > ( s ) ];

		if ( item.kind != scope_kind::TRY )
			continue;

		int32_t entry = -1;

		for ( int32_t b = 0; b < count; b++ ) {

			if ( !item.member [ static_cast < size_t > ( b ) ] || !scope_within ( state, block_at ( state, b ).scope, s ) )
				continue;

			bool outside = b == 0;

			for ( int32_t pred : state.preds [ static_cast < size_t > ( b ) ] )
				outside = outside || !item.member [ static_cast < size_t > ( pred ) ];

			if ( outside && ( entry < 0 || block_at ( state, b ).start < block_at ( state, entry ).start ) )
				entry = b;

		}

		item.entry = entry;

	}

}
