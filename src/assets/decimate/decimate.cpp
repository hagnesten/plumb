#include "assets/decimate/decimate.h"
#include "base/math/math.h"

void assets::quadric_add_plane ( double* quadric, const float* a, const float* b, const float* c ) {

	double u [ 3 ] = { static_cast < double > ( b [ 0 ] ) - a [ 0 ], static_cast < double > ( b [ 1 ] ) - a [ 1 ], static_cast < double > ( b [ 2 ] ) - a [ 2 ] };
	double v [ 3 ] = { static_cast < double > ( c [ 0 ] ) - a [ 0 ], static_cast < double > ( c [ 1 ] ) - a [ 1 ], static_cast < double > ( c [ 2 ] ) - a [ 2 ] };
	double n [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };
	double length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

	if ( length < 1e-12 )
		return;

	double area = length * 0.5;

	for ( double& component : n )
		component /= length;

	double d = -( n [ 0 ] * a [ 0 ] + n [ 1 ] * a [ 1 ] + n [ 2 ] * a [ 2 ] );
	double plane [ 4 ] = { n [ 0 ], n [ 1 ], n [ 2 ], d };
	int32_t at = 0;

	for ( int32_t r = 0; r < 4; r++ )
		for ( int32_t c2 = r; c2 < 4; c2++ )
			quadric [ at++ ] += plane [ r ] * plane [ c2 ] * area;

}

double assets::quadric_cost ( const double* q, const float* p ) {

	double x = p [ 0 ];
	double y = p [ 1 ];
	double z = p [ 2 ];

	return q [ 0 ] * x * x + 2.0 * q [ 1 ] * x * y + 2.0 * q [ 2 ] * x * z + 2.0 * q [ 3 ] * x + q [ 4 ] * y * y + 2.0 * q [ 5 ] * y * z + 2.0 * q [ 6 ] * y + q [ 7 ] * z * z + 2.0 * q [ 8 ] * z + q [ 9 ];

}

void assets::heap_push ( base::list < decimate_entry >& heap, const decimate_entry& entry ) {

	heap.push ( entry );

	int32_t at = heap.count ( ) - 1;

	while ( at > 0 ) {

		int32_t parent = ( at - 1 ) / 2;

		if ( heap [ static_cast < size_t > ( parent ) ].cost <= heap [ static_cast < size_t > ( at ) ].cost )
			break;

		decimate_entry held = heap [ static_cast < size_t > ( parent ) ];

		heap [ static_cast < size_t > ( parent ) ] = heap [ static_cast < size_t > ( at ) ];
		heap [ static_cast < size_t > ( at ) ] = held;
		at = parent;

	}

}

assets::decimate_entry assets::heap_pop ( base::list < decimate_entry >& heap ) {

	decimate_entry top = heap [ 0 ];
	int32_t last = heap.count ( ) - 1;

	heap [ 0 ] = heap [ static_cast < size_t > ( last ) ];
	heap.resize ( last );

	int32_t at = 0;
	int32_t count = heap.count ( );

	while ( true ) {

		int32_t left = at * 2 + 1;
		int32_t right = left + 1;
		int32_t best = at;

		if ( left < count && heap [ static_cast < size_t > ( left ) ].cost < heap [ static_cast < size_t > ( best ) ].cost )
			best = left;

		if ( right < count && heap [ static_cast < size_t > ( right ) ].cost < heap [ static_cast < size_t > ( best ) ].cost )
			best = right;

		if ( best == at )
			break;

		decimate_entry held = heap [ static_cast < size_t > ( best ) ];

		heap [ static_cast < size_t > ( best ) ] = heap [ static_cast < size_t > ( at ) ];
		heap [ static_cast < size_t > ( at ) ] = held;
		at = best;

	}

	return top;

}

int32_t assets::boundary_edge_count ( const base::list < uint32_t >& indices ) {

	int32_t triangles = indices.count ( ) / 3;
	base::list < uint64_t > edges;

	for ( int32_t t = 0; t < triangles; t++ ) {

		uint32_t corner [ 3 ] = { indices [ static_cast < size_t > ( t * 3 ) ], indices [ static_cast < size_t > ( t * 3 + 1 ) ], indices [ static_cast < size_t > ( t * 3 + 2 ) ] };

		if ( corner [ 0 ] == corner [ 1 ] || corner [ 1 ] == corner [ 2 ] || corner [ 0 ] == corner [ 2 ] )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t a = corner [ k ];
			uint32_t b = corner [ ( k + 1 ) % 3 ];

			edges.push ( a < b ? ( static_cast < uint64_t > ( a ) << 32 ) | b : ( static_cast < uint64_t > ( b ) << 32 ) | a );

		}

	}

	int32_t count = edges.count ( );

	for ( int32_t gap = count / 2; gap > 0; gap /= 2 )
		for ( int32_t i = gap; i < count; i++ ) {

			uint64_t value = edges [ static_cast < size_t > ( i ) ];
			int32_t j = i;

			for ( ; j >= gap && edges [ static_cast < size_t > ( j - gap ) ] > value; j -= gap )
				edges [ static_cast < size_t > ( j ) ] = edges [ static_cast < size_t > ( j - gap ) ];

			edges [ static_cast < size_t > ( j ) ] = value;

		}

	int32_t open = 0;

	for ( int32_t i = 0; i < count; ) {

		int32_t j = i;

		while ( j < count && edges [ static_cast < size_t > ( j ) ] == edges [ static_cast < size_t > ( i ) ] )
			j++;

		open += j - i == 1 ? 1 : 0;
		i = j;

	}

	return open;

}

bool assets::decimate_indices ( const float* positions, int32_t vertex_count, base::list < uint32_t >& indices, float keep, decimate_result& out ) {

	out = decimate_result ( );

	int32_t triangles = indices.count ( ) / 3;

	for ( uint32_t index : indices )
		if ( index >= static_cast < uint32_t > ( vertex_count ) )
			return false;

	base::list < bool > alive;
	base::list < double > quadrics;
	base::list < int32_t > stamps;
	base::list < bool > locked;
	base::list < uint32_t > remap;
	base::list < int32_t > first;
	base::list < int32_t > next;
	base::list < int32_t > owner;

	alive.resize ( triangles );
	quadrics.resize ( vertex_count * 10 );
	stamps.resize ( vertex_count );
	locked.resize ( vertex_count );
	remap.resize ( vertex_count );
	first.resize ( vertex_count );

	for ( int32_t v = 0; v < vertex_count; v++ ) {

		stamps [ static_cast < size_t > ( v ) ] = 0;
		locked [ static_cast < size_t > ( v ) ] = false;
		remap [ static_cast < size_t > ( v ) ] = static_cast < uint32_t > ( v );
		first [ static_cast < size_t > ( v ) ] = -1;

		for ( int32_t k = 0; k < 10; k++ )
			quadrics [ static_cast < size_t > ( v * 10 + k ) ] = 0.0;

	}

	auto link = [ & ] ( int32_t vertex, int32_t triangle ) {

		next.push ( first [ static_cast < size_t > ( vertex ) ] );
		owner.push ( triangle );
		first [ static_cast < size_t > ( vertex ) ] = next.count ( ) - 1;

	};

	for ( int32_t t = 0; t < triangles; t++ ) {

		uint32_t a = indices [ static_cast < size_t > ( t * 3 ) ];
		uint32_t b = indices [ static_cast < size_t > ( t * 3 + 1 ) ];
		uint32_t c = indices [ static_cast < size_t > ( t * 3 + 2 ) ];
		bool live = a != b && b != c && a != c;

		alive [ static_cast < size_t > ( t ) ] = live;

		if ( !live )
			continue;

		out.triangles_before++;

		double plane [ 10 ] = { };

		quadric_add_plane ( plane, positions + a * 3, positions + b * 3, positions + c * 3 );

		const uint32_t corners [ 3 ] = { a, b, c };

		for ( uint32_t corner : corners ) {

			for ( int32_t k = 0; k < 10; k++ )
				quadrics [ static_cast < size_t > ( corner * 10 + k ) ] += plane [ k ];

			link ( static_cast < int32_t > ( corner ), t );

		}

	}

	base::list < uint64_t > edges;

	for ( int32_t t = 0; t < triangles; t++ ) {

		if ( !alive [ static_cast < size_t > ( t ) ] )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t a = indices [ static_cast < size_t > ( t * 3 + k ) ];
			uint32_t b = indices [ static_cast < size_t > ( t * 3 + ( k + 1 ) % 3 ) ];

			edges.push ( a < b ? ( static_cast < uint64_t > ( a ) << 32 ) | b : ( static_cast < uint64_t > ( b ) << 32 ) | a );

		}

	}

	int32_t edge_total = edges.count ( );

	for ( int32_t gap = edge_total / 2; gap > 0; gap /= 2 )
		for ( int32_t i = gap; i < edge_total; i++ ) {

			uint64_t value = edges [ static_cast < size_t > ( i ) ];
			int32_t j = i;

			for ( ; j >= gap && edges [ static_cast < size_t > ( j - gap ) ] > value; j -= gap )
				edges [ static_cast < size_t > ( j ) ] = edges [ static_cast < size_t > ( j - gap ) ];

			edges [ static_cast < size_t > ( j ) ] = value;

		}

	for ( int32_t i = 0; i < edge_total; ) {

		int32_t j = i;

		while ( j < edge_total && edges [ static_cast < size_t > ( j ) ] == edges [ static_cast < size_t > ( i ) ] )
			j++;

		if ( j - i != 2 ) {

			locked [ static_cast < size_t > ( edges [ static_cast < size_t > ( i ) ] >> 32 ) ] = true;
			locked [ static_cast < size_t > ( edges [ static_cast < size_t > ( i ) ] & 0xFFFFFFFFull ) ] = true;

		}

		i = j;

	}

	for ( int32_t v = 0; v < vertex_count; v++ )
		out.locked += locked [ static_cast < size_t > ( v ) ] && first [ static_cast < size_t > ( v ) ] >= 0 ? 1 : 0;

	base::list < decimate_entry > heap;

	auto offer = [ & ] ( int32_t from ) {

		if ( locked [ static_cast < size_t > ( from ) ] )
			return;

		for ( int32_t at = first [ static_cast < size_t > ( from ) ]; at >= 0; at = next [ static_cast < size_t > ( at ) ] ) {

			int32_t t = owner [ static_cast < size_t > ( at ) ];

			if ( !alive [ static_cast < size_t > ( t ) ] )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t to = static_cast < int32_t > ( indices [ static_cast < size_t > ( t * 3 + k ) ] );

				if ( to == from )
					continue;

				double sum [ 10 ] = { };

				for ( int32_t q = 0; q < 10; q++ )
					sum [ q ] = quadrics [ static_cast < size_t > ( from * 10 + q ) ] + quadrics [ static_cast < size_t > ( to * 10 + q ) ];

				decimate_entry entry;

				entry.cost = quadric_cost ( sum, positions + to * 3 );
				entry.cost = entry.cost < 0.0 ? 0.0 : entry.cost;
				entry.from = from;
				entry.to = to;
				entry.stamp = stamps [ static_cast < size_t > ( from ) ];
				heap_push ( heap, entry );

			}

		}

	};

	for ( int32_t v = 0; v < vertex_count; v++ )
		if ( first [ static_cast < size_t > ( v ) ] >= 0 )
			offer ( v );

	int32_t target = static_cast < int32_t > ( static_cast < float > ( out.triangles_before ) * keep );
	int32_t live = out.triangles_before;
	double error_sum = 0.0;

	while ( live > target && !heap.empty ( ) ) {

		decimate_entry entry = heap_pop ( heap );
		int32_t from = entry.from;
		int32_t to = entry.to;

		if ( entry.stamp != stamps [ static_cast < size_t > ( from ) ] || remap [ static_cast < size_t > ( from ) ] != static_cast < uint32_t > ( from ) || remap [ static_cast < size_t > ( to ) ] != static_cast < uint32_t > ( to ) || locked [ static_cast < size_t > ( from ) ] )
			continue;

		bool adjacent = false;
		bool flips = false;

		for ( int32_t at = first [ static_cast < size_t > ( from ) ]; at >= 0 && !flips; at = next [ static_cast < size_t > ( at ) ] ) {

			int32_t t = owner [ static_cast < size_t > ( at ) ];

			if ( !alive [ static_cast < size_t > ( t ) ] )
				continue;

			uint32_t corner [ 3 ] = { indices [ static_cast < size_t > ( t * 3 ) ], indices [ static_cast < size_t > ( t * 3 + 1 ) ], indices [ static_cast < size_t > ( t * 3 + 2 ) ] };
			bool has_to = corner [ 0 ] == static_cast < uint32_t > ( to ) || corner [ 1 ] == static_cast < uint32_t > ( to ) || corner [ 2 ] == static_cast < uint32_t > ( to );

			if ( has_to ) {

				adjacent = true;

				continue;

			}

			float before [ 3 ] [ 3 ] = { };
			float after [ 3 ] [ 3 ] = { };

			for ( int32_t k = 0; k < 3; k++ )
				for ( int32_t d = 0; d < 3; d++ ) {

					before [ k ] [ d ] = positions [ corner [ k ] * 3 + d ];
					after [ k ] [ d ] = positions [ ( corner [ k ] == static_cast < uint32_t > ( from ) ? static_cast < uint32_t > ( to ) : corner [ k ] ) * 3 + d ];

				}

			auto normal = [ ] ( float points [ 3 ] [ 3 ], float* n ) {

				float u [ 3 ] = { points [ 1 ] [ 0 ] - points [ 0 ] [ 0 ], points [ 1 ] [ 1 ] - points [ 0 ] [ 1 ], points [ 1 ] [ 2 ] - points [ 0 ] [ 2 ] };
				float v [ 3 ] = { points [ 2 ] [ 0 ] - points [ 0 ] [ 0 ], points [ 2 ] [ 1 ] - points [ 0 ] [ 1 ], points [ 2 ] [ 2 ] - points [ 0 ] [ 2 ] };

				n [ 0 ] = u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ];
				n [ 1 ] = u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ];
				n [ 2 ] = u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ];

				return math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

			};

			float n0 [ 3 ] = { };
			float n1 [ 3 ] = { };
			float l0 = normal ( before, n0 );
			float l1 = normal ( after, n1 );

			flips = l1 <= 1e-12f || ( l0 > 1e-12f && ( n0 [ 0 ] * n1 [ 0 ] + n0 [ 1 ] * n1 [ 1 ] + n0 [ 2 ] * n1 [ 2 ] ) < 0.2f * l0 * l1 );

		}

		if ( adjacent && !flips ) {

			base::list < int32_t > around_from;
			int32_t shared_triangles = 0;
			int32_t common = 0;

			for ( int32_t at = first [ static_cast < size_t > ( from ) ]; at >= 0; at = next [ static_cast < size_t > ( at ) ] ) {

				int32_t t = owner [ static_cast < size_t > ( at ) ];

				if ( !alive [ static_cast < size_t > ( t ) ] )
					continue;

				bool has_to = false;

				for ( int32_t k = 0; k < 3; k++ ) {

					int32_t corner = static_cast < int32_t > ( indices [ static_cast < size_t > ( t * 3 + k ) ] );
					bool seen = false;

					has_to = has_to || corner == to;

					for ( int32_t item : around_from )
						seen = seen || item == corner;

					if ( !seen && corner != from )
						around_from.push ( corner );

				}

				shared_triangles += has_to ? 1 : 0;

			}

			base::list < int32_t > around_to;

			for ( int32_t at = first [ static_cast < size_t > ( to ) ]; at >= 0; at = next [ static_cast < size_t > ( at ) ] ) {

				int32_t t = owner [ static_cast < size_t > ( at ) ];

				if ( !alive [ static_cast < size_t > ( t ) ] )
					continue;

				for ( int32_t k = 0; k < 3; k++ ) {

					int32_t corner = static_cast < int32_t > ( indices [ static_cast < size_t > ( t * 3 + k ) ] );
					bool seen = false;

					for ( int32_t item : around_to )
						seen = seen || item == corner;

					if ( !seen && corner != to )
						around_to.push ( corner );

				}

			}

			for ( int32_t a : around_from )
				for ( int32_t b : around_to )
					common += a == b ? 1 : 0;

			flips = shared_triangles != 2 || common != 2;

		}

		if ( adjacent && !flips ) {

			base::list < uint64_t > edges_before;
			base::list < uint64_t > edges_after;

			auto gather = [ & ] ( int32_t vertex, bool simulate, base::list < uint64_t >& list ) {

				for ( int32_t at = first [ static_cast < size_t > ( vertex ) ]; at >= 0; at = next [ static_cast < size_t > ( at ) ] ) {

					int32_t t = owner [ static_cast < size_t > ( at ) ];

					if ( !alive [ static_cast < size_t > ( t ) ] )
						continue;

					uint32_t corner [ 3 ] = { indices [ static_cast < size_t > ( t * 3 ) ], indices [ static_cast < size_t > ( t * 3 + 1 ) ], indices [ static_cast < size_t > ( t * 3 + 2 ) ] };
					bool touches_from = false;
					bool touches_to = false;

					for ( uint32_t c : corner ) {

						touches_from = touches_from || c == static_cast < uint32_t > ( from );
						touches_to = touches_to || c == static_cast < uint32_t > ( to );

					}

					if ( vertex == to && touches_from )
						continue;

					if ( simulate ) {

						if ( touches_from && touches_to )
							continue;

						for ( uint32_t& c : corner )
							c = c == static_cast < uint32_t > ( from ) ? static_cast < uint32_t > ( to ) : c;

					}

					for ( int32_t k = 0; k < 3; k++ ) {

						uint32_t a = corner [ k ];
						uint32_t b = corner [ ( k + 1 ) % 3 ];
						bool wanted = a == static_cast < uint32_t > ( from ) || b == static_cast < uint32_t > ( from ) || a == static_cast < uint32_t > ( to ) || b == static_cast < uint32_t > ( to );

						if ( wanted )
							list.push ( a < b ? ( static_cast < uint64_t > ( a ) << 32 ) | b : ( static_cast < uint64_t > ( b ) << 32 ) | a );

					}

				}

			};

			auto open_count = [ ] ( base::list < uint64_t >& list ) {

				int32_t open = 0;

				for ( int32_t i = 0; i < list.count ( ); i++ ) {

					int32_t uses = 0;
					bool earlier = false;

					for ( int32_t j = 0; j < list.count ( ); j++ ) {

						uses += list [ static_cast < size_t > ( j ) ] == list [ static_cast < size_t > ( i ) ] ? 1 : 0;
						earlier = earlier || ( j < i && list [ static_cast < size_t > ( j ) ] == list [ static_cast < size_t > ( i ) ] );

					}

					open += !earlier && uses == 1 ? 1 : 0;

				}

				return open;

			};

			gather ( from, false, edges_before );
			gather ( to, false, edges_before );
			gather ( from, true, edges_after );
			gather ( to, true, edges_after );

			flips = open_count ( edges_before ) != open_count ( edges_after );

		}

		if ( !adjacent || flips ) {

			out.rejected_flips += flips ? 1 : 0;

			continue;

		}

		double error = 0.0;

		for ( int32_t at = first [ static_cast < size_t > ( from ) ]; at >= 0; at = next [ static_cast < size_t > ( at ) ] ) {

			int32_t t = owner [ static_cast < size_t > ( at ) ];

			if ( !alive [ static_cast < size_t > ( t ) ] )
				continue;

			bool has_to = false;
			uint32_t corner [ 3 ] = { };

			for ( int32_t k = 0; k < 3; k++ ) {

				corner [ k ] = indices [ static_cast < size_t > ( t * 3 + k ) ];
				corner [ k ] = corner [ k ] == static_cast < uint32_t > ( from ) ? static_cast < uint32_t > ( to ) : corner [ k ];

			}

			if ( corner [ 0 ] != corner [ 1 ] && corner [ 1 ] != corner [ 2 ] && corner [ 0 ] != corner [ 2 ] ) {

				const float* a = positions + corner [ 0 ] * 3;
				const float* b = positions + corner [ 1 ] * 3;
				const float* c = positions + corner [ 2 ] * 3;
				double u [ 3 ] = { static_cast < double > ( b [ 0 ] ) - a [ 0 ], static_cast < double > ( b [ 1 ] ) - a [ 1 ], static_cast < double > ( b [ 2 ] ) - a [ 2 ] };
				double w [ 3 ] = { static_cast < double > ( c [ 0 ] ) - a [ 0 ], static_cast < double > ( c [ 1 ] ) - a [ 1 ], static_cast < double > ( c [ 2 ] ) - a [ 2 ] };
				double n [ 3 ] = { u [ 1 ] * w [ 2 ] - u [ 2 ] * w [ 1 ], u [ 2 ] * w [ 0 ] - u [ 0 ] * w [ 2 ], u [ 0 ] * w [ 1 ] - u [ 1 ] * w [ 0 ] };
				double length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );
				const float* p = positions + from * 3;

				if ( length > 1e-12 ) {

					double distance = ( n [ 0 ] * ( p [ 0 ] - a [ 0 ] ) + n [ 1 ] * ( p [ 1 ] - a [ 1 ] ) + n [ 2 ] * ( p [ 2 ] - a [ 2 ] ) ) / length;

					distance = distance < 0.0 ? -distance : distance;
					error = error > distance ? error : distance;

				}

			}

			for ( int32_t k = 0; k < 3; k++ )
				has_to = has_to || indices [ static_cast < size_t > ( t * 3 + k ) ] == static_cast < uint32_t > ( to );

			if ( has_to ) {

				alive [ static_cast < size_t > ( t ) ] = false;
				live--;

				continue;

			}

			for ( int32_t k = 0; k < 3; k++ )
				if ( indices [ static_cast < size_t > ( t * 3 + k ) ] == static_cast < uint32_t > ( from ) )
					indices [ static_cast < size_t > ( t * 3 + k ) ] = static_cast < uint32_t > ( to );

			link ( to, t );

		}

		for ( int32_t q = 0; q < 10; q++ )
			quadrics [ static_cast < size_t > ( to * 10 + q ) ] += quadrics [ static_cast < size_t > ( from * 10 + q ) ];

		remap [ static_cast < size_t > ( from ) ] = static_cast < uint32_t > ( to );
		first [ static_cast < size_t > ( from ) ] = -1;
		out.collapses++;

		out.max_error = out.max_error > error ? out.max_error : error;
		error_sum += error;

		stamps [ static_cast < size_t > ( to ) ]++;
		offer ( to );

		for ( int32_t at = first [ static_cast < size_t > ( to ) ]; at >= 0; at = next [ static_cast < size_t > ( at ) ] ) {

			int32_t t = owner [ static_cast < size_t > ( at ) ];

			if ( !alive [ static_cast < size_t > ( t ) ] )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t around = static_cast < int32_t > ( indices [ static_cast < size_t > ( t * 3 + k ) ] );

				if ( around != to && !locked [ static_cast < size_t > ( around ) ] ) {

					stamps [ static_cast < size_t > ( around ) ]++;
					offer ( around );

				}

			}

		}

		if ( heap.count ( ) > 8 * edge_total + 1024 ) {

			base::list < decimate_entry > kept;

			for ( const decimate_entry& item : heap )
				if ( item.stamp == stamps [ static_cast < size_t > ( item.from ) ] && remap [ static_cast < size_t > ( item.from ) ] == static_cast < uint32_t > ( item.from ) )
					heap_push ( kept, item );

			heap = static_cast < base::list < decimate_entry >&& > ( kept );

		}

	}

	for ( int32_t t = 0; t < triangles; t++ )
		if ( !alive [ static_cast < size_t > ( t ) ] ) {

			uint32_t a = indices [ static_cast < size_t > ( t * 3 ) ];

			indices [ static_cast < size_t > ( t * 3 + 1 ) ] = a;
			indices [ static_cast < size_t > ( t * 3 + 2 ) ] = a;

		}

	out.triangles_after = live;
	out.mean_error = out.collapses ? error_sum / out.collapses : 0.0;

	return true;

}