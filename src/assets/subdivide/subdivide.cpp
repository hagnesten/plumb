#include "assets/subdivide/subdivide.h"
#include "base/sort/sort.h"
#include "base/math/math.h"

bool assets::loop_subdivide ( const topology_mesh& mesh, topology_edit& out, subdivide_report& report, base::text& problem ) {

	out = topology_edit ( );
	report = subdivide_report ( );

	int32_t count = mesh.vertex_count;

	if ( count <= 0 || mesh.positions.count ( ) < static_cast < size_t > ( count ) * 3 || mesh.triangles.count ( ) < 3 ) {

		problem = base::text ( L"the draw call has no triangles" );

		return false;

	}

	auto position = [ & ] ( int32_t v ) {

		return mesh.positions.data ( ) + static_cast < size_t > ( v ) * 3;

	};

	base::list < uint8_t > used;
	base::list < int32_t > order;

	used.fill ( static_cast < size_t > ( count ), 0 );

	for ( uint32_t corner : mesh.triangles ) {

		if ( corner >= static_cast < uint32_t > ( count ) ) {

			problem = base::text ( L"a triangle uses a vertex outside the buffer" );

			return false;

		}

		if ( !used [ corner ] )
			order.push ( static_cast < int32_t > ( corner ) );

		used [ corner ] = 1;

	}

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		const float* p = position ( a );
		const float* q = position ( b );

		for ( int32_t k = 0; k < 3; k++ )
			if ( p [ k ] != q [ k ] )
				return p [ k ] < q [ k ];

		return a < b;

	} );

	base::list < int32_t > weld;
	base::list < float > welded;
	int32_t welds = 0;

	weld.fill ( static_cast < size_t > ( count ), -1 );

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		int32_t v = order [ static_cast < size_t > ( i ) ];
		bool same = false;

		if ( i > 0 ) {

			const float* p = position ( v );
			const float* q = position ( order [ static_cast < size_t > ( i - 1 ) ] );

			same = p [ 0 ] == q [ 0 ] && p [ 1 ] == q [ 1 ] && p [ 2 ] == q [ 2 ];

		}

		if ( !same ) {

			for ( int32_t k = 0; k < 3; k++ )
				welded.push ( position ( v ) [ k ] );

			welds++;

		}

		weld [ static_cast < size_t > ( v ) ] = welds - 1;

	}

	base::list < uint64_t > edge_keys;
	base::list < int32_t > edge_opposite;
	base::list < int32_t > record;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		int32_t w [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			w [ k ] = weld [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ];

		if ( w [ 0 ] == w [ 1 ] || w [ 1 ] == w [ 2 ] || w [ 0 ] == w [ 2 ] )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint64_t a = static_cast < uint64_t > ( w [ k ] );
			uint64_t b = static_cast < uint64_t > ( w [ ( k + 1 ) % 3 ] );

			edge_keys.push ( a < b ? ( a << 32 ) | b : ( b << 32 ) | a );
			edge_opposite.push ( w [ ( k + 2 ) % 3 ] );
			record.push ( record.count ( ) );

		}

	}

	base::sort ( record.data ( ), record.count ( ), [ & ] ( int32_t a, int32_t b ) {

		return edge_keys [ static_cast < size_t > ( a ) ] < edge_keys [ static_cast < size_t > ( b ) ];

	} );

	base::list < uint64_t > keys;
	base::list < int32_t > faces;
	base::list < int32_t > opposite_a;
	base::list < int32_t > opposite_b;

	for ( int32_t i = 0; i < record.count ( ); i++ ) {

		int32_t r = record [ static_cast < size_t > ( i ) ];
		uint64_t key = edge_keys [ static_cast < size_t > ( r ) ];

		if ( keys.empty ( ) || keys [ keys.count ( ) - 1 ] != key ) {

			keys.push ( key );
			faces.push ( 0 );
			opposite_a.push ( -1 );
			opposite_b.push ( -1 );

		}

		size_t last = static_cast < size_t > ( keys.count ( ) - 1 );

		if ( faces [ last ] == 0 )
			opposite_a [ last ] = edge_opposite [ static_cast < size_t > ( r ) ];
		else if ( faces [ last ] == 1 )
			opposite_b [ last ] = edge_opposite [ static_cast < size_t > ( r ) ];

		faces [ last ]++;

	}

	auto find_edge = [ & ] ( int32_t a, int32_t b ) {

		uint64_t x = static_cast < uint64_t > ( a < b ? a : b );
		uint64_t y = static_cast < uint64_t > ( a < b ? b : a );
		uint64_t key = ( x << 32 ) | y;
		int32_t low = 0;
		int32_t high = keys.count ( ) - 1;

		while ( low <= high ) {

			int32_t middle = ( low + high ) / 2;
			uint64_t here = keys [ static_cast < size_t > ( middle ) ];

			if ( here == key )
				return middle;

			if ( here < key )
				low = middle + 1;
			else
				high = middle - 1;

		}

		return -1;

	};

	base::list < float > neighbor_sum;
	base::list < int32_t > neighbor_count;
	base::list < float > crease_sum;
	base::list < int32_t > crease_count;

	neighbor_sum.fill ( static_cast < size_t > ( welds ) * 3, 0.0f );
	neighbor_count.fill ( static_cast < size_t > ( welds ), 0 );
	crease_sum.fill ( static_cast < size_t > ( welds ) * 3, 0.0f );
	crease_count.fill ( static_cast < size_t > ( welds ), 0 );

	for ( int32_t e = 0; e < keys.count ( ); e++ ) {

		int32_t a = static_cast < int32_t > ( keys [ static_cast < size_t > ( e ) ] >> 32 );
		int32_t b = static_cast < int32_t > ( keys [ static_cast < size_t > ( e ) ] & 0xFFFFFFFFull );
		bool crease = faces [ static_cast < size_t > ( e ) ] != 2;
		int32_t ends [ 2 ] = { a, b };

		report.open_edges += faces [ static_cast < size_t > ( e ) ] == 1 ? 1 : 0;
		report.crease_edges += faces [ static_cast < size_t > ( e ) ] > 2 ? 1 : 0;

		for ( int32_t side = 0; side < 2; side++ ) {

			int32_t here = ends [ side ];
			int32_t there = ends [ 1 - side ];

			for ( int32_t k = 0; k < 3; k++ )
				neighbor_sum [ static_cast < size_t > ( here ) * 3 + k ] += welded [ static_cast < size_t > ( there ) * 3 + k ];

			neighbor_count [ static_cast < size_t > ( here ) ]++;

			if ( !crease )
				continue;

			for ( int32_t k = 0; k < 3; k++ )
				crease_sum [ static_cast < size_t > ( here ) * 3 + k ] += welded [ static_cast < size_t > ( there ) * 3 + k ];

			crease_count [ static_cast < size_t > ( here ) ]++;

		}

	}

	base::list < float > moved;

	moved.resize ( static_cast < size_t > ( welds ) * 3 );

	for ( int32_t w = 0; w < welds; w++ ) {

		const float* p = welded.data ( ) + static_cast < size_t > ( w ) * 3;
		float* q = moved.data ( ) + static_cast < size_t > ( w ) * 3;
		int32_t creases = crease_count [ static_cast < size_t > ( w ) ];
		int32_t n = neighbor_count [ static_cast < size_t > ( w ) ];

		if ( creases == 2 ) {

			for ( int32_t k = 0; k < 3; k++ )
				q [ k ] = 0.75f * p [ k ] + 0.125f * crease_sum [ static_cast < size_t > ( w ) * 3 + k ];

		} else if ( creases > 0 || n < 3 ) {

			report.corners++;

			for ( int32_t k = 0; k < 3; k++ )
				q [ k ] = p [ k ];

		} else {

			float beta = n == 3 ? 3.0f / 16.0f : 3.0f / ( 8.0f * static_cast < float > ( n ) );

			for ( int32_t k = 0; k < 3; k++ )
				q [ k ] = ( 1.0f - static_cast < float > ( n ) * beta ) * p [ k ] + beta * neighbor_sum [ static_cast < size_t > ( w ) * 3 + k ];

		}

	}

	base::list < int32_t > fresh;

	fresh.fill ( static_cast < size_t > ( count ), -1 );

	for ( int32_t v : order ) {

		fresh [ static_cast < size_t > ( v ) ] = count + out.sources.count ( );
		out.sources.push ( v );
		out.blend_with.push ( -1 );
		out.blend_weight.push ( 0.0f );

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( moved [ static_cast < size_t > ( weld [ static_cast < size_t > ( v ) ] ) * 3 + k ] );

	}

	base::list < uint64_t > mid_keys;
	base::list < int32_t > mid_index;
	base::list < int32_t > mid_order;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			uint64_t a = mesh.triangles [ static_cast < size_t > ( t + k ) ];
			uint64_t b = mesh.triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ];

			mid_keys.push ( a < b ? ( a << 32 ) | b : ( b << 32 ) | a );
			mid_order.push ( mid_order.count ( ) );

		}

	base::sort ( mid_order.data ( ), mid_order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		return mid_keys [ static_cast < size_t > ( a ) ] < mid_keys [ static_cast < size_t > ( b ) ];

	} );

	mid_index.fill ( static_cast < size_t > ( mid_keys.count ( ) ), -1 );

	for ( int32_t i = 0; i < mid_order.count ( ); i++ ) {

		int32_t r = mid_order [ static_cast < size_t > ( i ) ];
		uint64_t key = mid_keys [ static_cast < size_t > ( r ) ];

		if ( i > 0 && mid_keys [ static_cast < size_t > ( mid_order [ static_cast < size_t > ( i - 1 ) ] ) ] == key ) {

			mid_index [ static_cast < size_t > ( r ) ] = mid_index [ static_cast < size_t > ( mid_order [ static_cast < size_t > ( i - 1 ) ] ) ];

			continue;

		}

		int32_t a = static_cast < int32_t > ( key >> 32 );
		int32_t b = static_cast < int32_t > ( key & 0xFFFFFFFFull );
		int32_t wa = weld [ static_cast < size_t > ( a ) ];
		int32_t wb = weld [ static_cast < size_t > ( b ) ];
		int32_t e = wa == wb ? -1 : find_edge ( wa, wb );
		float point [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			float pa = welded [ static_cast < size_t > ( wa ) * 3 + k ];
			float pb = welded [ static_cast < size_t > ( wb ) * 3 + k ];

			if ( e >= 0 && faces [ static_cast < size_t > ( e ) ] == 2 ) {

				float pc = welded [ static_cast < size_t > ( opposite_a [ static_cast < size_t > ( e ) ] ) * 3 + k ];
				float pd = welded [ static_cast < size_t > ( opposite_b [ static_cast < size_t > ( e ) ] ) * 3 + k ];

				point [ k ] = 0.375f * ( pa + pb ) + 0.125f * ( pc + pd );

			} else
				point [ k ] = 0.5f * ( pa + pb );

		}

		mid_index [ static_cast < size_t > ( r ) ] = count + out.sources.count ( );
		out.sources.push ( a );
		out.blend_with.push ( b );
		out.blend_weight.push ( 0.5f );

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( point [ k ] );

	}

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		int32_t c [ 3 ];
		int32_t m [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			c [ k ] = fresh [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ];
			m [ k ] = mid_index [ static_cast < size_t > ( t + k ) ];

		}

		int32_t pieces [ 4 ] [ 3 ] = { { c [ 0 ], m [ 0 ], m [ 2 ] }, { c [ 1 ], m [ 1 ], m [ 0 ] }, { c [ 2 ], m [ 2 ], m [ 1 ] }, { m [ 0 ], m [ 1 ], m [ 2 ] } };

		for ( const int32_t* piece : pieces )
			for ( int32_t k = 0; k < 3; k++ )
				out.triangles.push ( static_cast < uint32_t > ( piece [ k ] ) );

	}

	report.triangles_before = mesh.triangles.count ( ) / 3;
	report.triangles_after = out.triangles.count ( ) / 3;
	report.vertices_added = out.sources.count ( );

	return true;

}