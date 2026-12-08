#include "assets/mesh_ops/mesh_ops.h"
#include "base/sort/sort.h"
#include "base/math/math.h"

void assets::canonical_vertices ( const topology_mesh& mesh, base::list < int32_t >& out ) {

	out.clear ( );

	base::list < int32_t > order;

	for ( int32_t v = 0; v < mesh.vertex_count; v++ ) {

		order.push ( v );
		out.push ( v );

	}

	const float* p = mesh.positions.data ( );

	base::sort ( order.data ( ), order.count ( ), [ p ] ( int32_t a, int32_t b ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			float x = p [ a * 3 + k ];
			float y = p [ b * 3 + k ];

			if ( x != y )
				return x < y;

		}

		return a < b;

	} );

	for ( int32_t i = 1; i < order.count ( ); i++ ) {

		int32_t a = order [ static_cast < size_t > ( i - 1 ) ];
		int32_t b = order [ static_cast < size_t > ( i ) ];
		bool same = p [ a * 3 ] == p [ b * 3 ] && p [ a * 3 + 1 ] == p [ b * 3 + 1 ] && p [ a * 3 + 2 ] == p [ b * 3 + 2 ];

		if ( same )
			out [ static_cast < size_t > ( b ) ] = out [ static_cast < size_t > ( a ) ];

	}

}

uint64_t assets::edge_key ( int32_t a, int32_t b ) {

	uint32_t low = static_cast < uint32_t > ( a < b ? a : b );
	uint32_t high = static_cast < uint32_t > ( a < b ? b : a );

	return ( static_cast < uint64_t > ( low ) << 32 ) | high;

}

void assets::count_edges ( const base::list < int32_t >& canon, const topology_mesh& mesh, const base::list < uint8_t >& faces, base::list < edge_count >& out ) {

	out.clear ( );

	base::list < uint64_t > keys;
	int32_t face_count = mesh.triangles.count ( ) / 3;

	for ( int32_t f = 0; f < face_count && f < faces.count ( ); f++ ) {

		if ( !faces [ static_cast < size_t > ( f ) ] )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t a = canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ] ) ];
			int32_t b = canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + ( k + 1 ) % 3 ) ] ) ];

			if ( a != b )
				keys.push ( edge_key ( a, b ) );

		}

	}

	base::sort ( keys.data ( ), keys.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	for ( uint64_t key : keys ) {

		if ( !out.empty ( ) && out.back ( ).key == key )
			out.back ( ).count++;
		else {

			edge_count& made = out.emplace ( );

			made.key = key;
			made.count = 1;

		}

	}

}

int32_t assets::edge_uses ( const base::list < edge_count >& counts, uint64_t key ) {

	int32_t low = 0;
	int32_t high = counts.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t value = counts [ static_cast < size_t > ( middle ) ].key;

		if ( value == key )
			return counts [ static_cast < size_t > ( middle ) ].count;

		if ( value < key )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return 0;

}

void assets::face_normal ( const topology_mesh& mesh, int32_t face, float* out ) {

	const float* a = mesh.positions.data ( ) + static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( face * 3 ) ] ) * 3;
	const float* b = mesh.positions.data ( ) + static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( face * 3 + 1 ) ] ) * 3;
	const float* c = mesh.positions.data ( ) + static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( face * 3 + 2 ) ] ) * 3;
	float u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float v [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };

	out [ 0 ] = u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ];
	out [ 1 ] = u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ];
	out [ 2 ] = u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ];

}

float assets::outward_sign ( const topology_mesh& mesh ) {

	int32_t face_count = mesh.triangles.count ( ) / 3;
	double center [ 3 ] = { };
	double total = 0.0;

	for ( int32_t f = 0; f < face_count; f++ )
		for ( int32_t k = 0; k < 3; k++ )
			for ( int32_t axis = 0; axis < 3; axis++ )
				center [ axis ] += mesh.positions [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ] ) * 3 + axis ];

	for ( int32_t axis = 0; axis < 3 && face_count; axis++ )
		center [ axis ] /= static_cast < double > ( face_count * 3 );

	for ( int32_t f = 0; f < face_count; f++ ) {

		float normal [ 3 ] = { };
		double middle [ 3 ] = { };

		face_normal ( mesh, f, normal );

		for ( int32_t k = 0; k < 3; k++ )
			for ( int32_t axis = 0; axis < 3; axis++ )
				middle [ axis ] += mesh.positions [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ] ) * 3 + axis ] / 3.0;

		for ( int32_t axis = 0; axis < 3; axis++ )
			total += normal [ axis ] * ( middle [ axis ] - center [ axis ] );

	}

	return total < 0.0 ? -1.0f : 1.0f;

}

int32_t assets::extrude_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, float distance, float inset, bool walls, topology_edit& out ) {

	out = topology_edit ( );

	int32_t face_count = mesh.triangles.count ( ) / 3;
	base::list < int32_t > canon;
	base::list < edge_count > counts;
	base::list < float > normals;
	base::list < float > middles;
	base::list < int32_t > middle_counts;
	base::list < int32_t > copies;
	base::list < uint8_t > boundary;
	float sign = outward_sign ( mesh );
	int32_t selected = 0;

	canonical_vertices ( mesh, canon );
	count_edges ( canon, mesh, faces, counts );
	normals.fill ( static_cast < size_t > ( mesh.vertex_count ) * 3, 0.0f );
	middles.fill ( static_cast < size_t > ( mesh.vertex_count ) * 3, 0.0f );
	middle_counts.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );
	copies.fill ( static_cast < size_t > ( mesh.vertex_count ), -1 );
	boundary.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );

	for ( int32_t f = 0; f < face_count && f < faces.count ( ); f++ ) {

		if ( !faces [ static_cast < size_t > ( f ) ] )
			continue;

		float normal [ 3 ] = { };
		float middle [ 3 ] = { };

		selected++;
		face_normal ( mesh, f, normal );

		float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			for ( int32_t axis = 0; axis < 3; axis++ )
				middle [ axis ] += mesh.positions [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ] ) * 3 + axis ] / 3.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t c = canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ] ) ];

			for ( int32_t axis = 0; axis < 3; axis++ ) {

				normals [ static_cast < size_t > ( c ) * 3 + axis ] += length > 0.0f ? normal [ axis ] / length * sign : 0.0f;
				middles [ static_cast < size_t > ( c ) * 3 + axis ] += middle [ axis ];

			}

			middle_counts [ static_cast < size_t > ( c ) ]++;

			int32_t a = c;
			int32_t b = canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + ( k + 1 ) % 3 ) ] ) ];

			if ( a != b && edge_uses ( counts, edge_key ( a, b ) ) == 1 ) {

				boundary [ static_cast < size_t > ( a ) ] = 1;
				boundary [ static_cast < size_t > ( b ) ] = 1;

			}

		}

	}

	if ( !selected )
		return 0;

	for ( int32_t f = 0; f < face_count && f < faces.count ( ); f++ ) {

		if ( !faces [ static_cast < size_t > ( f ) ] )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t v = static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ] );

			if ( copies [ static_cast < size_t > ( v ) ] >= 0 )
				continue;

			int32_t c = canon [ static_cast < size_t > ( v ) ];
			const float* n = normals.data ( ) + static_cast < size_t > ( c ) * 3;
			float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );
			float position [ 3 ] = { };

			for ( int32_t axis = 0; axis < 3; axis++ ) {

				float p = mesh.positions [ static_cast < size_t > ( v ) * 3 + axis ];
				float toward = middle_counts [ static_cast < size_t > ( c ) ] ? middles [ static_cast < size_t > ( c ) * 3 + axis ] / static_cast < float > ( middle_counts [ static_cast < size_t > ( c ) ] ) - p : 0.0f;

				position [ axis ] = p + ( length > 0.0f ? n [ axis ] / length * distance : 0.0f ) + ( boundary [ static_cast < size_t > ( c ) ] ? toward * inset : 0.0f );

			}

			copies [ static_cast < size_t > ( v ) ] = mesh.vertex_count + out.sources.count ( );
			out.sources.push ( v );

			for ( int32_t axis = 0; axis < 3; axis++ )
				out.positions.push ( position [ axis ] );

		}

	}

	for ( int32_t f = 0; f < face_count; f++ ) {

		bool picked = f < faces.count ( ) && faces [ static_cast < size_t > ( f ) ];

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t v = mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ];

			out.triangles.push ( picked ? static_cast < uint32_t > ( copies [ static_cast < size_t > ( v ) ] ) : v );

		}

	}

	int32_t made = 0;

	for ( int32_t f = 0; walls && f < face_count && f < faces.count ( ); f++ ) {

		if ( !faces [ static_cast < size_t > ( f ) ] )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t a = mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ];
			uint32_t b = mesh.triangles [ static_cast < size_t > ( f * 3 + ( k + 1 ) % 3 ) ];
			int32_t ca = canon [ static_cast < size_t > ( a ) ];
			int32_t cb = canon [ static_cast < size_t > ( b ) ];

			if ( ca == cb || edge_uses ( counts, edge_key ( ca, cb ) ) != 1 )
				continue;

			uint32_t a2 = static_cast < uint32_t > ( copies [ static_cast < size_t > ( a ) ] );
			uint32_t b2 = static_cast < uint32_t > ( copies [ static_cast < size_t > ( b ) ] );
			uint32_t quad [ 6 ] = { a, b, b2, a, b2, a2 };

			for ( uint32_t corner : quad )
				out.triangles.push ( corner );

			made += 2;

		}

	}

	return selected + made;

}

int32_t assets::weld_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, float distance, topology_edit& out ) {

	out = topology_edit ( );

	float cell = distance > 1e-6f ? distance : 1e-6f;
	base::list < cell_vertex > cells;
	base::list < int32_t > target;

	for ( int32_t v = 0; v < mesh.vertex_count; v++ )
		target.push ( v );

	auto cell_of = [ & ] ( int32_t v, int32_t dx, int32_t dy, int32_t dz ) {

		int64_t x = static_cast < int64_t > ( math::floor ( mesh.positions [ static_cast < size_t > ( v ) * 3 ] / cell ) ) + dx;
		int64_t y = static_cast < int64_t > ( math::floor ( mesh.positions [ static_cast < size_t > ( v ) * 3 + 1 ] / cell ) ) + dy;
		int64_t z = static_cast < int64_t > ( math::floor ( mesh.positions [ static_cast < size_t > ( v ) * 3 + 2 ] / cell ) ) + dz;

		return ( static_cast < uint64_t > ( x & 0x1FFFFF ) << 42 ) | ( static_cast < uint64_t > ( y & 0x1FFFFF ) << 21 ) | static_cast < uint64_t > ( z & 0x1FFFFF );

	};

	for ( int32_t v = 0; v < mesh.vertex_count && v < vertices.count ( ); v++ ) {

		if ( !vertices [ static_cast < size_t > ( v ) ] )
			continue;

		cell_vertex& made = cells.emplace ( );

		made.cell = cell_of ( v, 0, 0, 0 );
		made.vertex = v;

	}

	base::sort ( cells.data ( ), cells.count ( ), [ ] ( const cell_vertex& a, const cell_vertex& b ) { return a.cell != b.cell ? a.cell < b.cell : a.vertex < b.vertex; } );

	int32_t welded = 0;
	float limit = distance * distance;

	for ( const cell_vertex& item : cells ) {

		int32_t v = item.vertex;
		int32_t best = -1;

		for ( int32_t d = 0; d < 27 && best < 0; d++ ) {

			uint64_t key = cell_of ( v, d % 3 - 1, d / 3 % 3 - 1, d / 9 - 1 );
			int32_t low = 0;
			int32_t high = cells.count ( );

			while ( low < high ) {

				int32_t middle = ( low + high ) / 2;

				if ( cells [ static_cast < size_t > ( middle ) ].cell < key )
					low = middle + 1;
				else
					high = middle;

			}

			for ( int32_t i = low; i < cells.count ( ) && cells [ static_cast < size_t > ( i ) ].cell == key; i++ ) {

				int32_t other = cells [ static_cast < size_t > ( i ) ].vertex;

				if ( other >= v || target [ static_cast < size_t > ( other ) ] != other )
					continue;

				float dx = mesh.positions [ static_cast < size_t > ( v ) * 3 ] - mesh.positions [ static_cast < size_t > ( other ) * 3 ];
				float dy = mesh.positions [ static_cast < size_t > ( v ) * 3 + 1 ] - mesh.positions [ static_cast < size_t > ( other ) * 3 + 1 ];
				float dz = mesh.positions [ static_cast < size_t > ( v ) * 3 + 2 ] - mesh.positions [ static_cast < size_t > ( other ) * 3 + 2 ];

				if ( dx * dx + dy * dy + dz * dz <= limit && ( best < 0 || other < best ) )
					best = other;

			}

		}

		if ( best >= 0 ) {

			target [ static_cast < size_t > ( v ) ] = best;
			welded++;

		}

	}

	if ( !welded )
		return 0;

	int32_t face_count = mesh.triangles.count ( ) / 3;

	for ( int32_t f = 0; f < face_count; f++ ) {

		uint32_t corners [ 3 ] = { };
		bool was_degenerate = mesh.triangles [ static_cast < size_t > ( f * 3 ) ] == mesh.triangles [ static_cast < size_t > ( f * 3 + 1 ) ] || mesh.triangles [ static_cast < size_t > ( f * 3 + 1 ) ] == mesh.triangles [ static_cast < size_t > ( f * 3 + 2 ) ] || mesh.triangles [ static_cast < size_t > ( f * 3 ) ] == mesh.triangles [ static_cast < size_t > ( f * 3 + 2 ) ];

		for ( int32_t k = 0; k < 3; k++ )
			corners [ k ] = static_cast < uint32_t > ( target [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ] ) ] );

		bool degenerate = corners [ 0 ] == corners [ 1 ] || corners [ 1 ] == corners [ 2 ] || corners [ 0 ] == corners [ 2 ];

		if ( degenerate && !was_degenerate )
			continue;

		for ( uint32_t corner : corners )
			out.triangles.push ( corner );

	}

	return welded;

}

int32_t assets::mirror_faces ( const topology_mesh& mesh, int32_t axis, topology_edit& out ) {

	out = topology_edit ( );

	if ( axis < 0 || axis > 2 )
		return 0;

	base::list < int32_t > copies;

	copies.fill ( static_cast < size_t > ( mesh.vertex_count ), -1 );

	for ( uint32_t corner : mesh.triangles ) {

		if ( copies [ static_cast < size_t > ( corner ) ] >= 0 )
			continue;

		copies [ static_cast < size_t > ( corner ) ] = mesh.vertex_count + out.sources.count ( );
		out.sources.push ( static_cast < int32_t > ( corner ) );

		for ( int32_t k = 0; k < 3; k++ ) {

			float p = mesh.positions [ static_cast < size_t > ( corner ) * 3 + k ];

			out.positions.push ( k == axis ? -p : p );

		}

	}

	for ( uint32_t corner : mesh.triangles )
		out.triangles.push ( corner );

	int32_t face_count = mesh.triangles.count ( ) / 3;

	for ( int32_t f = 0; f < face_count; f++ ) {

		out.triangles.push ( static_cast < uint32_t > ( copies [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 ) ] ) ] ) );
		out.triangles.push ( static_cast < uint32_t > ( copies [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + 2 ) ] ) ] ) );
		out.triangles.push ( static_cast < uint32_t > ( copies [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + 1 ) ] ) ] ) );

	}

	return face_count;

}

int32_t assets::flip_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, topology_edit& out ) {

	out = topology_edit ( );

	int32_t face_count = mesh.triangles.count ( ) / 3;
	int32_t flipped = 0;

	for ( int32_t f = 0; f < face_count; f++ ) {

		bool picked = f < faces.count ( ) && faces [ static_cast < size_t > ( f ) ];

		out.triangles.push ( mesh.triangles [ static_cast < size_t > ( f * 3 ) ] );
		out.triangles.push ( mesh.triangles [ static_cast < size_t > ( f * 3 + ( picked ? 2 : 1 ) ) ] );
		out.triangles.push ( mesh.triangles [ static_cast < size_t > ( f * 3 + ( picked ? 1 : 2 ) ) ] );
		flipped += picked ? 1 : 0;

	}

	return flipped;

}

bool assets::boundary_loop ( const topology_mesh& mesh, const base::list < int32_t >& canon, const base::list < uint8_t >& faces, base::list < int32_t >& loop ) {

	loop.clear ( );

	base::list < edge_count > counts;
	base::list < uint32_t > from;
	base::list < uint32_t > to;
	int32_t face_count = mesh.triangles.count ( ) / 3;

	count_edges ( canon, mesh, faces, counts );

	for ( int32_t f = 0; f < face_count && f < faces.count ( ); f++ ) {

		if ( !faces [ static_cast < size_t > ( f ) ] )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t a = mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ];
			uint32_t b = mesh.triangles [ static_cast < size_t > ( f * 3 + ( k + 1 ) % 3 ) ];
			int32_t ca = canon [ static_cast < size_t > ( a ) ];
			int32_t cb = canon [ static_cast < size_t > ( b ) ];

			if ( ca != cb && edge_uses ( counts, edge_key ( ca, cb ) ) == 1 ) {

				from.push ( a );
				to.push ( b );

			}

		}

	}

	if ( from.count ( ) < 3 )
		return false;

	base::list < uint8_t > used;

	used.fill ( static_cast < size_t > ( from.count ( ) ), 0 );

	int32_t edge = 0;

	for ( int32_t step = 0; step < from.count ( ); step++ ) {

		used [ static_cast < size_t > ( edge ) ] = 1;
		loop.push ( static_cast < int32_t > ( from [ static_cast < size_t > ( edge ) ] ) );

		int32_t end = canon [ static_cast < size_t > ( to [ static_cast < size_t > ( edge ) ] ) ];
		int32_t next = -1;

		for ( int32_t e = 0; e < from.count ( ) && next < 0; e++ )
			if ( !used [ static_cast < size_t > ( e ) ] && canon [ static_cast < size_t > ( from [ static_cast < size_t > ( e ) ] ) ] == end )
				next = e;

		if ( next < 0 )
			break;

		edge = next;

	}

	return loop.count ( ) == from.count ( ) && canon [ static_cast < size_t > ( to [ static_cast < size_t > ( edge ) ] ) ] == canon [ static_cast < size_t > ( loop [ 0 ] ) ];

}

int32_t assets::bridge_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	int32_t face_count = mesh.triangles.count ( ) / 3;
	base::list < int32_t > canon;
	base::list < int32_t > group;
	base::list < edge_count > counts;

	canonical_vertices ( mesh, canon );
	group.fill ( static_cast < size_t > ( face_count ), -1 );

	int32_t groups = 0;

	for ( int32_t seed = 0; seed < face_count && seed < faces.count ( ); seed++ ) {

		if ( !faces [ static_cast < size_t > ( seed ) ] || group [ static_cast < size_t > ( seed ) ] >= 0 )
			continue;

		base::list < int32_t > stack;

		stack.push ( seed );
		group [ static_cast < size_t > ( seed ) ] = groups;

		while ( !stack.empty ( ) ) {

			int32_t f = stack.back ( );

			stack.resize ( static_cast < size_t > ( stack.count ( ) - 1 ) );

			for ( int32_t g = 0; g < face_count && g < faces.count ( ); g++ ) {

				if ( !faces [ static_cast < size_t > ( g ) ] || group [ static_cast < size_t > ( g ) ] >= 0 )
					continue;

				int32_t shared = 0;

				for ( int32_t i = 0; i < 3; i++ )
					for ( int32_t j = 0; j < 3; j++ )
						shared += canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + i ) ] ) ] == canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( g * 3 + j ) ] ) ] ? 1 : 0;

				if ( shared >= 2 ) {

					group [ static_cast < size_t > ( g ) ] = groups;
					stack.push ( g );

				}

			}

		}

		groups++;

	}

	if ( groups != 2 ) {

		problem = base::text ( L"bridge needs exactly two separate groups of selected faces" );

		return 0;

	}

	base::list < int32_t > loops [ 2 ];

	for ( int32_t g = 0; g < 2; g++ ) {

		base::list < uint8_t > part;

		for ( int32_t f = 0; f < face_count; f++ )
			part.push ( group [ static_cast < size_t > ( f ) ] == g ? 1 : 0 );

		if ( !boundary_loop ( mesh, canon, part, loops [ g ] ) ) {

			problem = base::text ( L"each group of faces must have a single closed border" );

			return 0;

		}

	}

	int32_t n = loops [ 0 ].count ( );

	if ( n != loops [ 1 ].count ( ) ) {

		problem = base::text ( L"the two borders need the same number of edges" );

		return 0;

	}

	auto distance = [ & ] ( int32_t a, int32_t b ) {

		float total = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			float d = mesh.positions [ static_cast < size_t > ( a ) * 3 + k ] - mesh.positions [ static_cast < size_t > ( b ) * 3 + k ];

			total += d * d;

		}

		return math::sqrt ( total );

	};

	int32_t best = 0;
	float best_total = 1e30f;

	for ( int32_t s = 0; s < n; s++ ) {

		float total = 0.0f;

		for ( int32_t i = 0; i < n; i++ )
			total += distance ( loops [ 0 ] [ static_cast < size_t > ( i ) ], loops [ 1 ] [ static_cast < size_t > ( ( ( s - i ) % n + n ) % n ) ] );

		if ( total < best_total ) {

			best_total = total;
			best = s;

		}

	}

	for ( int32_t f = 0; f < face_count; f++ ) {

		if ( f < faces.count ( ) && faces [ static_cast < size_t > ( f ) ] )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			out.triangles.push ( mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ] );

	}

	for ( int32_t i = 0; i < n; i++ ) {

		uint32_t a0 = static_cast < uint32_t > ( loops [ 0 ] [ static_cast < size_t > ( i ) ] );
		uint32_t a1 = static_cast < uint32_t > ( loops [ 0 ] [ static_cast < size_t > ( ( i + 1 ) % n ) ] );
		uint32_t b0 = static_cast < uint32_t > ( loops [ 1 ] [ static_cast < size_t > ( ( ( best - i ) % n + n ) % n ) ] );
		uint32_t b1 = static_cast < uint32_t > ( loops [ 1 ] [ static_cast < size_t > ( ( ( best - i - 1 ) % n + n ) % n ) ] );
		uint32_t quad [ 6 ] = { a0, a1, b1, a0, b1, b0 };

		for ( uint32_t corner : quad )
			out.triangles.push ( corner );

	}

	return n * 2;

}