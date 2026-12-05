#include "analysis/diff/match/match.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

const wchar_t* analysis::match_how_word ( match_how how ) {

	switch ( how ) {

		case match_how::EXACT: return L"identical bytes";
		case match_how::NAME: return L"same name";
		case match_how::STRUCTURE: return L"same structure";
		case match_how::CALLS: return L"call graph";
		case match_how::ORDER: return L"address order";
		case match_how::SIMILAR: return L"similar shape";
		default: return L"";

	}

}

void analysis::pair_functions ( const program_shape& here_shape, const program_shape& there_shape, program_match& out, int32_t i, int32_t j, match_how how ) {

	out.here_match [ static_cast < size_t > ( i ) ] = j;
	out.there_match [ static_cast < size_t > ( j ) ] = i;
	out.how [ static_cast < size_t > ( i ) ] = how;
	out.score [ static_cast < size_t > ( i ) ] = how == match_how::EXACT ? 1.0f : static_cast < float > ( shape_similarity ( here_shape.shapes [ static_cast < size_t > ( i ) ], there_shape.shapes [ static_cast < size_t > ( j ) ] ) );

}

int32_t analysis::pair_unique_keys ( base::list < keyed_slot >& left, base::list < keyed_slot >& right, const program_shape& here_shape, const program_shape& there_shape, program_match& out, match_how how ) {

	auto order = [ ] ( const keyed_slot& a, const keyed_slot& b ) {

		return a.key < b.key || ( a.key == b.key && a.index < b.index );

	};

	base::sort ( left.data ( ), left.count ( ), order );
	base::sort ( right.data ( ), right.count ( ), order );

	int32_t a = 0;
	int32_t b = 0;
	int32_t made = 0;

	while ( a < left.count ( ) && b < right.count ( ) ) {

		uint64_t x = left [ static_cast < size_t > ( a ) ].key;
		uint64_t y = right [ static_cast < size_t > ( b ) ].key;

		if ( x < y ) {

			a++;

			continue;

		}

		if ( y < x ) {

			b++;

			continue;

		}

		int32_t a_end = a;
		int32_t b_end = b;

		while ( a_end < left.count ( ) && left [ static_cast < size_t > ( a_end ) ].key == x )
			a_end++;

		while ( b_end < right.count ( ) && right [ static_cast < size_t > ( b_end ) ].key == x )
			b_end++;

		if ( a_end - a == 1 && b_end - b == 1 ) {

			pair_functions ( here_shape, there_shape, out, left [ static_cast < size_t > ( a ) ].index, right [ static_cast < size_t > ( b ) ].index, how );
			made++;

		}

		a = a_end;
		b = b_end;

	}

	return made;

}

int32_t analysis::pair_through_calls ( const program_shape& here_shape, const program_shape& there_shape, program_match& out ) {

	int32_t made = 0;
	int32_t here_count = here_shape.shapes.count ( );

	for ( int32_t i = 0; i < here_count; i++ ) {

		int32_t j = out.here_match [ static_cast < size_t > ( i ) ];

		if ( j < 0 )
			continue;

		for ( int32_t side = 0; side < 2; side++ ) {

			const base::list < int32_t >& mine = side ? here_shape.callers [ static_cast < size_t > ( i ) ] : here_shape.callees [ static_cast < size_t > ( i ) ];
			const base::list < int32_t >& theirs = side ? there_shape.callers [ static_cast < size_t > ( j ) ] : there_shape.callees [ static_cast < size_t > ( j ) ];

			for ( int32_t c : mine ) {

				if ( out.here_match [ static_cast < size_t > ( c ) ] >= 0 )
					continue;

				int32_t best = -1;
				double best_score = 0.0;

				for ( int32_t d : theirs ) {

					if ( out.there_match [ static_cast < size_t > ( d ) ] >= 0 )
						continue;

					double score = shape_similarity ( here_shape.shapes [ static_cast < size_t > ( c ) ], there_shape.shapes [ static_cast < size_t > ( d ) ] );

					if ( score > best_score ) {

						best_score = score;
						best = d;

					}

				}

				if ( best < 0 || best_score < 0.75 )
					continue;

				bool mutual = true;

				for ( int32_t other : mine ) {

					if ( other == c || out.here_match [ static_cast < size_t > ( other ) ] >= 0 )
						continue;

					if ( shape_similarity ( here_shape.shapes [ static_cast < size_t > ( other ) ], there_shape.shapes [ static_cast < size_t > ( best ) ] ) > best_score )
						mutual = false;

				}

				if ( !mutual )
					continue;

				pair_functions ( here_shape, there_shape, out, c, best, match_how::CALLS );
				made++;

			}

		}

	}

	return made;

}

int32_t analysis::pair_by_order ( const program_shape& here_shape, const program_shape& there_shape, program_match& out ) {

	int32_t here_count = here_shape.shapes.count ( );
	int32_t there_count = there_shape.shapes.count ( );
	int32_t last_here = -1;
	int32_t last_there = -1;
	int32_t made = 0;

	for ( int32_t i = 0; i <= here_count; i++ ) {

		int32_t j = i < here_count ? out.here_match [ static_cast < size_t > ( i ) ] : there_count;

		if ( j < 0 || j <= last_there )
			continue;

		base::list < int32_t > gap_here;
		base::list < int32_t > gap_there;

		for ( int32_t h = last_here + 1; h < i; h++ ) {

			if ( out.here_match [ static_cast < size_t > ( h ) ] < 0 )
				gap_here.push ( h );

		}

		for ( int32_t t = last_there + 1; t < j; t++ ) {

			if ( out.there_match [ static_cast < size_t > ( t ) ] < 0 )
				gap_there.push ( t );

		}

		if ( !gap_here.empty ( ) && gap_here.count ( ) == gap_there.count ( ) ) {

			for ( int32_t k = 0; k < gap_here.count ( ); k++ ) {

				int32_t x = gap_here [ static_cast < size_t > ( k ) ];
				int32_t y = gap_there [ static_cast < size_t > ( k ) ];

				if ( shape_similarity ( here_shape.shapes [ static_cast < size_t > ( x ) ], there_shape.shapes [ static_cast < size_t > ( y ) ] ) < 0.5 )
					continue;

				pair_functions ( here_shape, there_shape, out, x, y, match_how::ORDER );
				made++;

			}

		}

		last_here = i;
		last_there = j;

	}

	return made;

}

int32_t analysis::pair_similar ( const program_shape& here_shape, const program_shape& there_shape, program_match& out ) {

	base::list < keyed_slot > waiting;
	base::list < keyed_slot > candidates;
	int32_t made = 0;

	for ( int32_t i = 0; i < here_shape.shapes.count ( ); i++ ) {

		if ( out.here_match [ static_cast < size_t > ( i ) ] < 0 && here_shape.shapes [ static_cast < size_t > ( i ) ].instructions >= 8 )
			waiting.push ( keyed_slot { here_shape.shapes [ static_cast < size_t > ( i ) ].instructions, i } );

	}

	for ( int32_t j = 0; j < there_shape.shapes.count ( ); j++ ) {

		if ( out.there_match [ static_cast < size_t > ( j ) ] < 0 && there_shape.shapes [ static_cast < size_t > ( j ) ].instructions >= 8 )
			candidates.push ( keyed_slot { there_shape.shapes [ static_cast < size_t > ( j ) ].instructions, j } );

	}

	base::sort ( waiting.data ( ), waiting.count ( ), [ ] ( const keyed_slot& a, const keyed_slot& b ) { return a.key > b.key; } );
	base::sort ( candidates.data ( ), candidates.count ( ), [ ] ( const keyed_slot& a, const keyed_slot& b ) { return a.key < b.key; } );

	for ( const keyed_slot& item : waiting ) {

		uint64_t low = item.key * 3 / 4;
		uint64_t high = item.key * 5 / 4 + 1;
		int32_t first = 0;
		int32_t last = candidates.count ( );

		while ( first < last ) {

			int32_t middle = ( first + last ) / 2;

			if ( candidates [ static_cast < size_t > ( middle ) ].key < low )
				first = middle + 1;
			else
				last = middle;

		}

		int32_t best = -1;
		double best_score = 0.0;

		for ( int32_t k = first; k < candidates.count ( ) && candidates [ static_cast < size_t > ( k ) ].key <= high; k++ ) {

			int32_t j = candidates [ static_cast < size_t > ( k ) ].index;

			if ( out.there_match [ static_cast < size_t > ( j ) ] >= 0 )
				continue;

			double score = shape_similarity ( here_shape.shapes [ static_cast < size_t > ( item.index ) ], there_shape.shapes [ static_cast < size_t > ( j ) ] );

			if ( score > best_score ) {

				best_score = score;
				best = j;

			}

		}

		if ( best >= 0 && best_score >= 0.85 ) {

			pair_functions ( here_shape, there_shape, out, item.index, best, match_how::SIMILAR );
			made++;

		}

	}

	return made;

}

void analysis::count_states ( const program_shape& here_shape, const program_shape& there_shape, program_match& out ) {

	out.same = 0;
	out.changed = 0;
	out.only_here = 0;
	out.only_there = 0;

	for ( int32_t i = 0; i < here_shape.shapes.count ( ); i++ ) {

		int32_t j = out.here_match [ static_cast < size_t > ( i ) ];

		if ( j < 0 ) {

			out.only_here++;

			continue;

		}

		uint64_t left = here_shape.shapes [ static_cast < size_t > ( i ) ].exact;
		uint64_t right = there_shape.shapes [ static_cast < size_t > ( j ) ].exact;

		if ( left && left == right )
			out.same++;
		else
			out.changed++;

	}

	for ( int32_t j = 0; j < there_shape.shapes.count ( ); j++ )
		out.only_there += out.there_match [ static_cast < size_t > ( j ) ] < 0 ? 1 : 0;

}

void analysis::match_programs ( const database& here, const program_shape& here_shape, const database& there, const program_shape& there_shape, program_match& out ) {

	int32_t here_count = here_shape.shapes.count ( );
	int32_t there_count = there_shape.shapes.count ( );

	out.here_match.fill ( static_cast < size_t > ( here_count ), -1 );
	out.there_match.fill ( static_cast < size_t > ( there_count ), -1 );
	out.score.fill ( static_cast < size_t > ( here_count ), 0.0f );
	out.how.fill ( static_cast < size_t > ( here_count ), match_how::NONE );

	{

		base::list < keyed_slot > left;
		base::list < keyed_slot > right;

		for ( int32_t i = 0; i < here_count; i++ ) {

			if ( here_shape.shapes [ static_cast < size_t > ( i ) ].exact )
				left.push ( keyed_slot { here_shape.shapes [ static_cast < size_t > ( i ) ].exact, i } );

		}

		for ( int32_t j = 0; j < there_count; j++ ) {

			if ( there_shape.shapes [ static_cast < size_t > ( j ) ].exact )
				right.push ( keyed_slot { there_shape.shapes [ static_cast < size_t > ( j ) ].exact, j } );

		}

		pair_unique_keys ( left, right, here_shape, there_shape, out, match_how::EXACT );

	}

	{

		auto name_key = [ ] ( const database& db, int32_t index ) -> uint64_t {

			int32_t name = db.functions [ static_cast < size_t > ( index ) ].name;

			if ( name < 0 )
				return 0;

			uint64_t hash = 1469598103934665603ull;

			for ( const wchar_t* at = db.names [ static_cast < size_t > ( name ) ].get ( ); *at; at++ )
				hash = ( hash ^ static_cast < uint64_t > ( *at ) ) * 1099511628211ull;

			return hash ? hash : 1;

		};

		base::list < keyed_slot > left;
		base::list < keyed_slot > right;

		for ( int32_t i = 0; i < here_count; i++ ) {

			uint64_t key = out.here_match [ static_cast < size_t > ( i ) ] < 0 ? name_key ( here, i ) : 0;

			if ( key )
				left.push ( keyed_slot { key, i } );

		}

		for ( int32_t j = 0; j < there_count; j++ ) {

			uint64_t key = out.there_match [ static_cast < size_t > ( j ) ] < 0 ? name_key ( there, j ) : 0;

			if ( key )
				right.push ( keyed_slot { key, j } );

		}

		pair_unique_keys ( left, right, here_shape, there_shape, out, match_how::NAME );

	}

	{

		base::list < keyed_slot > left;
		base::list < keyed_slot > right;

		for ( int32_t i = 0; i < here_count; i++ ) {

			if ( out.here_match [ static_cast < size_t > ( i ) ] < 0 && here_shape.shapes [ static_cast < size_t > ( i ) ].instructions >= 6 )
				left.push ( keyed_slot { structure_key ( here_shape.shapes [ static_cast < size_t > ( i ) ] ), i } );

		}

		for ( int32_t j = 0; j < there_count; j++ ) {

			if ( out.there_match [ static_cast < size_t > ( j ) ] < 0 && there_shape.shapes [ static_cast < size_t > ( j ) ].instructions >= 6 )
				right.push ( keyed_slot { structure_key ( there_shape.shapes [ static_cast < size_t > ( j ) ] ), j } );

		}

		pair_unique_keys ( left, right, here_shape, there_shape, out, match_how::STRUCTURE );

	}

	for ( int32_t round = 0; round < 16; round++ ) {

		if ( !pair_through_calls ( here_shape, there_shape, out ) )
			break;

	}

	pair_by_order ( here_shape, there_shape, out );

	for ( int32_t round = 0; round < 16; round++ ) {

		if ( !pair_through_calls ( here_shape, there_shape, out ) )
			break;

	}

	pair_similar ( here_shape, there_shape, out );
	count_states ( here_shape, there_shape, out );

}
