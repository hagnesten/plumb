#include "assets/hull_write/hull_write.h"
#include "assets/phys_edit/phys_edit.h"
#include "base/math/math.h"

bool assets::corner_collinear ( const float* points, const hull_face& face, int32_t i ) {

	int32_t n = face.corners.count ( );
	const float* a = points + face.corners [ static_cast < size_t > ( ( i + n - 1 ) % n ) ] * 3;
	const float* b = points + face.corners [ static_cast < size_t > ( i ) ] * 3;
	const float* c = points + face.corners [ static_cast < size_t > ( ( i + 1 ) % n ) ] * 3;
	double u [ 3 ] = { static_cast < double > ( b [ 0 ] ) - a [ 0 ], static_cast < double > ( b [ 1 ] ) - a [ 1 ], static_cast < double > ( b [ 2 ] ) - a [ 2 ] };
	double v [ 3 ] = { static_cast < double > ( c [ 0 ] ) - b [ 0 ], static_cast < double > ( c [ 1 ] ) - b [ 1 ], static_cast < double > ( c [ 2 ] ) - b [ 2 ] };
	double cross [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };
	double area = cross [ 0 ] * cross [ 0 ] + cross [ 1 ] * cross [ 1 ] + cross [ 2 ] * cross [ 2 ];
	double lengths = ( u [ 0 ] * u [ 0 ] + u [ 1 ] * u [ 1 ] + u [ 2 ] * u [ 2 ] ) * ( v [ 0 ] * v [ 0 ] + v [ 1 ] * v [ 1 ] + v [ 2 ] * v [ 2 ] );

	return area <= lengths * 1e-10;

}

void assets::drop_collinear ( const float* points, hull_result& hull ) {

	bool changed = true;

	while ( changed ) {

		changed = false;

		base::list < int32_t > candidates;

		for ( const hull_face& face : hull.faces )
			for ( int32_t i = 0; face.corners.count ( ) > 3 && i < face.corners.count ( ); i++ )
				if ( corner_collinear ( points, face, i ) )
					candidates.push ( face.corners [ static_cast < size_t > ( i ) ] );

		for ( int32_t vertex : candidates ) {

			bool everywhere = true;

			for ( const hull_face& face : hull.faces )
				for ( int32_t i = 0; i < face.corners.count ( ) && everywhere; i++ )
					if ( face.corners [ static_cast < size_t > ( i ) ] == vertex )
						everywhere = face.corners.count ( ) > 3 && corner_collinear ( points, face, i );

			if ( !everywhere )
				continue;

			for ( hull_face& face : hull.faces ) {

				for ( int32_t i = 0; i < face.corners.count ( ); i++ ) {

					if ( face.corners [ static_cast < size_t > ( i ) ] != vertex )
						continue;

					for ( int32_t k = i; k + 1 < face.corners.count ( ); k++ )
						face.corners [ static_cast < size_t > ( k ) ] = face.corners [ static_cast < size_t > ( k + 1 ) ];

					face.corners.resize ( face.corners.count ( ) - 1 );
					changed = true;

					break;

				}

			}

			if ( changed )
				break;

		}

	}

	hull.used.clear ( );

	for ( const hull_face& face : hull.faces )
		for ( int32_t corner : face.corners ) {

			bool known = false;

			for ( int32_t used : hull.used )
				known = known || used == corner;

			if ( !known )
				hull.used.push ( corner );

		}

	for ( int32_t i = 1; i < hull.used.count ( ); i++ )
		for ( int32_t j = i; j > 0 && hull.used [ static_cast < size_t > ( j - 1 ) ] > hull.used [ static_cast < size_t > ( j ) ]; j-- ) {

			int32_t swap = hull.used [ static_cast < size_t > ( j ) ];

			hull.used [ static_cast < size_t > ( j ) ] = hull.used [ static_cast < size_t > ( j - 1 ) ];
			hull.used [ static_cast < size_t > ( j - 1 ) ] = swap;

		}

}

void assets::orient_faces ( const float* points, hull_result& hull ) {

	for ( hull_face& face : hull.faces ) {

		int32_t n = face.corners.count ( );
		double newell [ 3 ] = { };

		for ( int32_t i = 0; i < n; i++ ) {

			const float* a = points + face.corners [ static_cast < size_t > ( i ) ] * 3;
			const float* b = points + face.corners [ static_cast < size_t > ( ( i + 1 ) % n ) ] * 3;

			newell [ 0 ] += ( static_cast < double > ( a [ 1 ] ) - b [ 1 ] ) * ( static_cast < double > ( a [ 2 ] ) + b [ 2 ] );
			newell [ 1 ] += ( static_cast < double > ( a [ 2 ] ) - b [ 2 ] ) * ( static_cast < double > ( a [ 0 ] ) + b [ 0 ] );
			newell [ 2 ] += ( static_cast < double > ( a [ 0 ] ) - b [ 0 ] ) * ( static_cast < double > ( a [ 1 ] ) + b [ 1 ] );

		}

		if ( newell [ 0 ] * face.normal [ 0 ] + newell [ 1 ] * face.normal [ 1 ] + newell [ 2 ] * face.normal [ 2 ] >= 0.0 )
			continue;

		for ( int32_t i = 0; i < n / 2; i++ ) {

			int32_t swap = face.corners [ static_cast < size_t > ( i ) ];

			face.corners [ static_cast < size_t > ( i ) ] = face.corners [ static_cast < size_t > ( n - 1 - i ) ];
			face.corners [ static_cast < size_t > ( n - 1 - i ) ] = swap;

		}

	}

}

int32_t assets::orient_by_neighbours ( const float* points, hull_result& hull ) {

	int32_t count = hull.faces.count ( );
	int32_t flipped = 0;
	base::list < uint8_t > seen;
	base::list < double > areas;
	base::list < int32_t > queue;

	for ( const hull_face& face : hull.faces ) {

		int32_t n = face.corners.count ( );
		double newell [ 3 ] = { };

		for ( int32_t i = 0; i < n; i++ ) {

			const float* a = points + face.corners [ static_cast < size_t > ( i ) ] * 3;
			const float* b = points + face.corners [ static_cast < size_t > ( ( i + 1 ) % n ) ] * 3;

			newell [ 0 ] += ( static_cast < double > ( a [ 1 ] ) - b [ 1 ] ) * ( static_cast < double > ( a [ 2 ] ) + b [ 2 ] );
			newell [ 1 ] += ( static_cast < double > ( a [ 2 ] ) - b [ 2 ] ) * ( static_cast < double > ( a [ 0 ] ) + b [ 0 ] );
			newell [ 2 ] += ( static_cast < double > ( a [ 0 ] ) - b [ 0 ] ) * ( static_cast < double > ( a [ 1 ] ) + b [ 1 ] );

		}

		seen.push ( 0 );
		areas.push ( newell [ 0 ] * newell [ 0 ] + newell [ 1 ] * newell [ 1 ] + newell [ 2 ] * newell [ 2 ] );

	}

	auto direction = [ & ] ( const hull_face& face, int32_t a, int32_t b ) {

		int32_t n = face.corners.count ( );

		for ( int32_t i = 0; i < n; i++ ) {

			int32_t u = face.corners [ static_cast < size_t > ( i ) ];
			int32_t w = face.corners [ static_cast < size_t > ( ( i + 1 ) % n ) ];

			if ( u == a && w == b )
				return 1;

			if ( u == b && w == a )
				return -1;

		}

		return 0;

	};

	while ( true ) {

		int32_t seed = -1;

		for ( int32_t f = 0; f < count; f++ )
			if ( !seen [ static_cast < size_t > ( f ) ] && ( seed < 0 || areas [ static_cast < size_t > ( f ) ] > areas [ static_cast < size_t > ( seed ) ] ) )
				seed = f;

		if ( seed < 0 )
			break;

		seen [ static_cast < size_t > ( seed ) ] = 1;
		queue.clear ( );
		queue.push ( seed );

		for ( int32_t at = 0; at < queue.count ( ); at++ ) {

			const hull_face& face = hull.faces [ static_cast < size_t > ( queue [ static_cast < size_t > ( at ) ] ) ];
			int32_t n = face.corners.count ( );

			for ( int32_t i = 0; i < n; i++ ) {

				int32_t u = face.corners [ static_cast < size_t > ( i ) ];
				int32_t w = face.corners [ static_cast < size_t > ( ( i + 1 ) % n ) ];

				for ( int32_t g = 0; g < count; g++ ) {

					if ( seen [ static_cast < size_t > ( g ) ] )
						continue;

					hull_face& other = hull.faces [ static_cast < size_t > ( g ) ];
					int32_t way = direction ( other, u, w );

					if ( !way )
						continue;

					if ( way > 0 ) {

						int32_t m = other.corners.count ( );

						for ( int32_t k = 0; k < m / 2; k++ ) {

							int32_t swap = other.corners [ static_cast < size_t > ( k ) ];

							other.corners [ static_cast < size_t > ( k ) ] = other.corners [ static_cast < size_t > ( m - 1 - k ) ];
							other.corners [ static_cast < size_t > ( m - 1 - k ) ] = swap;

						}

						flipped++;

					}

					seen [ static_cast < size_t > ( g ) ] = 1;
					queue.push ( g );

				}

			}

		}

	}

	return flipped;

}

int32_t assets::close_open_edges ( hull_result& hull ) {

	int32_t inserted = 0;
	base::list < int32_t > from;
	base::list < int32_t > to;
	base::list < int32_t > path;
	base::list < int32_t > found;

	base::list < int32_t > open_from;
	base::list < int32_t > open_to;

	auto rebuild = [ & ] ( ) {

		from.clear ( );
		to.clear ( );
		open_from.clear ( );
		open_to.clear ( );

		for ( const hull_face& face : hull.faces ) {

			int32_t n = face.corners.count ( );

			for ( int32_t i = 0; i < n; i++ ) {

				from.push ( face.corners [ static_cast < size_t > ( i ) ] );
				to.push ( face.corners [ static_cast < size_t > ( ( i + 1 ) % n ) ] );

			}

		}

		for ( int32_t p = 0; p < from.count ( ); p++ ) {

			bool paired = false;

			for ( int32_t q = 0; q < from.count ( ) && !paired; q++ )
				paired = from [ static_cast < size_t > ( q ) ] == to [ static_cast < size_t > ( p ) ] && to [ static_cast < size_t > ( q ) ] == from [ static_cast < size_t > ( p ) ];

			if ( !paired ) {

				open_from.push ( from [ static_cast < size_t > ( p ) ] );
				open_to.push ( to [ static_cast < size_t > ( p ) ] );

			}

		}

	};

	auto open = [ & ] ( int32_t a, int32_t b ) {

		for ( int32_t p = 0; p < open_from.count ( ); p++ )
			if ( open_from [ static_cast < size_t > ( p ) ] == a && open_to [ static_cast < size_t > ( p ) ] == b )
				return true;

		return false;

	};

	auto search = [ & ] ( auto& self, int32_t at, int32_t target ) -> bool {

		if ( at == target && path.count ( ) > 1 ) {

			found = path;

			return true;

		}

		if ( path.count ( ) > 6 )
			return false;

		for ( int32_t p = 0; p < open_from.count ( ); p++ ) {

			int32_t next = open_to [ static_cast < size_t > ( p ) ];

			if ( open_from [ static_cast < size_t > ( p ) ] != at )
				continue;

			bool repeat = false;

			for ( int32_t v : path )
				repeat = repeat || ( v == next && next != target );

			if ( repeat || ( next == target && path.count ( ) < 2 ) )
				continue;

			path.push ( next );

			if ( self ( self, next, target ) )
				return true;

			path.resize ( path.count ( ) - 1 );

		}

		return false;

	};

	for ( int32_t round = 0; round < 256; round++ ) {

		bool changed = false;

		rebuild ( );

		for ( int32_t f = 0; f < hull.faces.count ( ) && !changed; f++ ) {

			hull_face& face = hull.faces [ static_cast < size_t > ( f ) ];
			int32_t n = face.corners.count ( );

			for ( int32_t i = 0; i < n && !changed; i++ ) {

				int32_t u = face.corners [ static_cast < size_t > ( i ) ];
				int32_t w = face.corners [ static_cast < size_t > ( ( i + 1 ) % n ) ];

				if ( !open ( u, w ) )
					continue;

				path.clear ( );
				found.clear ( );
				path.push ( w );

				if ( !search ( search, w, u ) || found.count ( ) < 3 )
					continue;

				int32_t extra = found.count ( ) - 2;

				for ( int32_t k = 0; k < extra; k++ )
					face.corners.push ( 0 );

				for ( int32_t k = face.corners.count ( ) - 1; k > i + extra; k-- )
					face.corners [ static_cast < size_t > ( k ) ] = face.corners [ static_cast < size_t > ( k - extra ) ];

				for ( int32_t k = 0; k < extra; k++ )
					face.corners [ static_cast < size_t > ( i + 1 + k ) ] = found [ static_cast < size_t > ( found.count ( ) - 2 - k ) ];

				inserted += extra;
				changed = true;

			}

		}

		if ( !changed )
			break;

	}

	return inserted;

}

void assets::prepare_hull ( const float* points, hull_result& hull ) {

	drop_collinear ( points, hull );
	insert_t_junctions ( points, hull );
	orient_faces ( points, hull );
	orient_by_neighbours ( points, hull );
	close_open_edges ( hull );

}
int32_t assets::insert_t_junctions ( const float* points, hull_result& hull ) {

	int32_t inserted = 0;

	for ( hull_face& face : hull.faces ) {

		for ( int32_t i = 0; i < face.corners.count ( ); i++ ) {

			int32_t n = face.corners.count ( );
			int32_t u = face.corners [ static_cast < size_t > ( i ) ];
			int32_t w = face.corners [ static_cast < size_t > ( ( i + 1 ) % n ) ];
			const float* a = points + u * 3;
			const float* b = points + w * 3;
			double d [ 3 ] = { static_cast < double > ( b [ 0 ] ) - a [ 0 ], static_cast < double > ( b [ 1 ] ) - a [ 1 ], static_cast < double > ( b [ 2 ] ) - a [ 2 ] };
			double length = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ];
			int32_t best = -1;
			double best_t = 2.0;

			if ( length <= 0.0 )
				continue;

			for ( int32_t v : hull.used ) {

				if ( v == u || v == w )
					continue;

				const float* p = points + v * 3;
				double e [ 3 ] = { static_cast < double > ( p [ 0 ] ) - a [ 0 ], static_cast < double > ( p [ 1 ] ) - a [ 1 ], static_cast < double > ( p [ 2 ] ) - a [ 2 ] };
				double t = ( e [ 0 ] * d [ 0 ] + e [ 1 ] * d [ 1 ] + e [ 2 ] * d [ 2 ] ) / length;

				if ( t <= 1e-6 || t >= 1.0 - 1e-6 || t >= best_t )
					continue;

				double off [ 3 ] = { e [ 0 ] - d [ 0 ] * t, e [ 1 ] - d [ 1 ] * t, e [ 2 ] - d [ 2 ] * t };

				if ( off [ 0 ] * off [ 0 ] + off [ 1 ] * off [ 1 ] + off [ 2 ] * off [ 2 ] > length * 1e-10 )
					continue;

				best = v;
				best_t = t;

			}

			if ( best < 0 )
				continue;

			face.corners.push ( 0 );

			for ( int32_t k = face.corners.count ( ) - 1; k > i + 1; k-- )
				face.corners [ static_cast < size_t > ( k ) ] = face.corners [ static_cast < size_t > ( k - 1 ) ];

			face.corners [ static_cast < size_t > ( i + 1 ) ] = best;
			inserted++;
			i--;

		}

	}

	return inserted;

}

bool assets::build_hull_mesh ( const float* points, const hull_result& hull, hull_mesh& out ) {

	out = hull_mesh ( );

	auto compact = [ & ] ( int32_t original ) {

		for ( int32_t i = 0; i < hull.used.count ( ); i++ )
			if ( hull.used [ static_cast < size_t > ( i ) ] == original )
				return i;

		return -1;

	};

	for ( int32_t original : hull.used )
		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( points [ original * 3 + k ] );

	base::list < int32_t > pair_from;
	base::list < int32_t > pair_to;
	base::list < bool > pair_back;

	for ( int32_t f = 0; f < hull.faces.count ( ); f++ ) {

		const hull_face& face = hull.faces [ static_cast < size_t > ( f ) ];
		int32_t n = face.corners.count ( );
		int32_t first = -1;
		int32_t previous = -1;

		for ( int32_t i = 0; i < n; i++ ) {

			int32_t u = compact ( face.corners [ static_cast < size_t > ( i ) ] );
			int32_t v = compact ( face.corners [ static_cast < size_t > ( ( i + 1 ) % n ) ] );
			int32_t index = -1;

			if ( u < 0 || v < 0 || u == v ) {

				out.problem = 1;

				return false;

			}

			for ( int32_t p = 0; p < pair_from.count ( ) && index < 0; p++ ) {

				if ( pair_from [ static_cast < size_t > ( p ) ] == u && pair_to [ static_cast < size_t > ( p ) ] == v ) {

					out.problem = 2;

					return false;

				}

				if ( pair_from [ static_cast < size_t > ( p ) ] == v && pair_to [ static_cast < size_t > ( p ) ] == u ) {

					if ( pair_back [ static_cast < size_t > ( p ) ] ) {

						out.problem = 3;

						return false;

					}

					pair_back [ static_cast < size_t > ( p ) ] = true;
					index = p * 2 + 1;

				}

			}

			if ( index < 0 ) {

				index = pair_from.count ( ) * 2;
				pair_from.push ( u );
				pair_to.push ( v );
				pair_back.push ( false );

				while ( out.edges.count ( ) < index + 2 )
					out.edges.emplace ( );

			}

			half_edge& edge = out.edges [ static_cast < size_t > ( index ) ];

			edge.origin = u;
			edge.face = f;
			edge.twin = index ^ 1;

			if ( previous >= 0 )
				out.edges [ static_cast < size_t > ( previous ) ].next = index;

			if ( first < 0 )
				first = index;

			previous = index;

		}

		out.edges [ static_cast < size_t > ( previous ) ].next = first;
		out.face_edges.push ( first );

		for ( int32_t k = 0; k < 3; k++ )
			out.planes.push ( static_cast < float > ( face.normal [ k ] ) );

		out.planes.push ( static_cast < float > ( face.offset ) );

	}

	for ( bool back : pair_back )
		if ( !back ) {

			out.problem = 4;

			return false;

		}

	for ( int32_t v = 0; v < hull.used.count ( ); v++ ) {

		int32_t found = -1;

		for ( int32_t e = 0; e < out.edges.count ( ) && found < 0; e++ )
			if ( out.edges [ static_cast < size_t > ( e ) ].origin == v )
				found = e;

		if ( found < 0 ) {

			out.problem = 5;

			return false;

		}

		out.vertex_edges.push ( found );

	}

	out.problem = out.edges.count ( ) > 255 ? 6 : !hull_mesh_valid ( out ) ? 7 : 0;

	return out.problem == 0;

}

void assets::set_vector ( kv3_tree& tree, int32_t node, const double* values, int32_t count ) {

	for ( int32_t k = 0; node >= 0 && k < count && k < tree.items [ static_cast < size_t > ( node ) ].children.count ( ); k++ )
		tree_set_number ( tree, tree.items [ static_cast < size_t > ( node ) ].children [ static_cast < size_t > ( k ) ], values [ k ] );

}

void assets::support_points ( const float* points, int32_t count, int32_t directions, base::list < float >& out ) {

	out.clear ( );

	base::list < int32_t > picked;

	for ( int32_t d = 0; d < directions; d++ ) {

		float z = 1.0f - 2.0f * ( static_cast < float > ( d ) + 0.5f ) / static_cast < float > ( directions );
		float ring = math::sqrt ( base::max ( 0.0f, 1.0f - z * z ) );
		float angle = static_cast < float > ( d ) * 2.39996323f;
		float direction [ 3 ] = { ring * math::cos ( angle ), ring * math::sin ( angle ), z };
		int32_t best = -1;
		float far = -1e30f;

		for ( int32_t i = 0; i < count; i++ ) {

			float reach = points [ i * 3 ] * direction [ 0 ] + points [ i * 3 + 1 ] * direction [ 1 ] + points [ i * 3 + 2 ] * direction [ 2 ];

			if ( reach > far ) {

				far = reach;
				best = i;

			}

		}

		bool known = best < 0;

		for ( int32_t index : picked )
			known = known || index == best;

		if ( known )
			continue;

		picked.push ( best );

		for ( int32_t k = 0; k < 3; k++ )
			out.push ( points [ best * 3 + k ] );

	}

}

bool assets::store_hull ( kv3_tree& tree, int32_t hull_item, const float* points, int32_t count ) {

	if ( write_hull ( tree, hull_item, points, count ) )
		return true;

	base::list < float > reduced;
	int32_t directions = support_directions;

	while ( directions >= 6 ) {

		support_points ( points, count, directions, reduced );

		if ( reduced.count ( ) / 3 < count && write_hull ( tree, hull_item, reduced.data ( ), reduced.count ( ) / 3 ) )
			return true;

		directions = directions * 2 / 3;

	}

	return false;

}

bool assets::write_hull ( kv3_tree& tree, int32_t hull_item, const float* points, int32_t count ) {

	hull_result hull;
	hull_metrics metrics;
	hull_mesh mesh;

	if ( !build_hull ( points, count, hull ) )
		return false;

	prepare_hull ( points, hull );

	if ( !build_hull_mesh ( points, hull, mesh ) )
		return false;

	measure_hull ( points, hull, metrics );

	auto blob_of = [ & ] ( const wchar_t* key ) -> base::list < uint8_t >* {

		int32_t item = tree_child ( tree, hull_item, key );

		return item >= 0 ? &tree.items [ static_cast < size_t > ( item ) ].blob : nullptr;

	};

	base::list < uint8_t >* positions = blob_of ( L"m_VertexPositions" );
	base::list < uint8_t >* vertices = blob_of ( L"m_Vertices" );
	base::list < uint8_t >* edges = blob_of ( L"m_Edges" );
	base::list < uint8_t >* faces = blob_of ( L"m_Faces" );
	base::list < uint8_t >* planes = blob_of ( L"m_Planes" );

	if ( !positions || !vertices || !edges || !faces || !planes )
		return false;

	positions->resize_raw ( static_cast < size_t > ( mesh.positions.count ( ) ) * 4 );

	for ( int32_t k = 0; k < mesh.positions.count ( ); k++ )
		set_blob_float ( *positions, k * 4, mesh.positions [ static_cast < size_t > ( k ) ] );

	vertices->clear ( );

	for ( int32_t e : mesh.vertex_edges )
		vertices->push ( static_cast < uint8_t > ( e ) );

	edges->clear ( );

	for ( const half_edge& edge : mesh.edges ) {

		edges->push ( static_cast < uint8_t > ( edge.next ) );
		edges->push ( static_cast < uint8_t > ( edge.twin ) );
		edges->push ( static_cast < uint8_t > ( edge.origin ) );
		edges->push ( static_cast < uint8_t > ( edge.face ) );

	}

	faces->clear ( );

	for ( int32_t e : mesh.face_edges )
		faces->push ( static_cast < uint8_t > ( e ) );

	planes->resize_raw ( static_cast < size_t > ( mesh.planes.count ( ) ) * 4 );

	for ( int32_t k = 0; k < mesh.planes.count ( ); k++ )
		set_blob_float ( *planes, k * 4, mesh.planes [ static_cast < size_t > ( k ) ] );

	int32_t volume = tree_child ( tree, hull_item, L"m_flVolume" );
	int32_t area = tree_child ( tree, hull_item, L"m_flSurfaceArea" );
	int32_t radius = tree_child ( tree, hull_item, L"m_flMaxAngularRadius" );
	int32_t min_radius = tree_child ( tree, hull_item, L"m_flMinCentroidRadius" );
	int32_t bounds = tree_child ( tree, hull_item, L"m_Bounds" );

	tree_set_number ( tree, volume, metrics.volume );
	tree_set_number ( tree, area, metrics.area );
	tree_set_number ( tree, radius, metrics.max_radius );

	if ( min_radius >= 0 && tree_number ( tree, hull_item, L"m_flMinCentroidRadius", 0.0 ) != 0.0 )
		tree_set_number ( tree, min_radius, metrics.min_radius );

	set_vector ( tree, tree_child ( tree, hull_item, L"m_vCentroid" ), metrics.centroid, 3 );
	set_vector ( tree, tree_child ( tree, bounds, L"m_vMinBounds" ), metrics.low, 3 );
	set_vector ( tree, tree_child ( tree, bounds, L"m_vMaxBounds" ), metrics.high, 3 );

	int32_t region = tree_child ( tree, hull_item, L"m_pRegionSVM" );

	if ( region >= 0 && tree.items [ static_cast < size_t > ( region ) ].kind == kv3_kind::OBJECT ) {

		base::list < int32_t > children = tree.items [ static_cast < size_t > ( region ) ].children;

		for ( int32_t child : children )
			tree_remove ( tree, child );

		tree.items [ static_cast < size_t > ( region ) ].kind = kv3_kind::NONE;

	}

	return true;

}

bool assets::read_hull_mesh ( const kv3_tree& tree, int32_t hull_item, hull_mesh& out ) {

	out = hull_mesh ( );

	auto blob_of = [ & ] ( const wchar_t* key ) -> const base::list < uint8_t >* {

		int32_t item = tree_child ( tree, hull_item, key );

		return item >= 0 ? &tree.items [ static_cast < size_t > ( item ) ].blob : nullptr;

	};

	const base::list < uint8_t >* positions = blob_of ( L"m_VertexPositions" );
	const base::list < uint8_t >* vertices = blob_of ( L"m_Vertices" );
	const base::list < uint8_t >* edges = blob_of ( L"m_Edges" );
	const base::list < uint8_t >* faces = blob_of ( L"m_Faces" );

	if ( !positions || !vertices || !edges || !faces )
		return false;

	for ( int32_t k = 0; k + 4 <= positions->count ( ); k += 4 )
		out.positions.push ( blob_float ( *positions, k ) );

	for ( uint8_t value : *vertices )
		out.vertex_edges.push ( value );

	for ( int32_t k = 0; k + 4 <= edges->count ( ); k += 4 ) {

		half_edge& edge = out.edges.emplace ( );

		edge.next = ( *edges ) [ static_cast < size_t > ( k ) ];
		edge.twin = ( *edges ) [ static_cast < size_t > ( k + 1 ) ];
		edge.origin = ( *edges ) [ static_cast < size_t > ( k + 2 ) ];
		edge.face = ( *edges ) [ static_cast < size_t > ( k + 3 ) ];

	}

	for ( uint8_t value : *faces )
		out.face_edges.push ( value );

	return true;

}

bool assets::hull_mesh_valid ( const hull_mesh& mesh ) {

	int32_t count = mesh.edges.count ( );
	int32_t vertices = mesh.positions.count ( ) / 3;

	for ( int32_t e = 0; e < count; e++ ) {

		const half_edge& edge = mesh.edges [ static_cast < size_t > ( e ) ];

		if ( edge.next < 0 || edge.next >= count || edge.twin < 0 || edge.twin >= count || edge.origin < 0 || edge.origin >= vertices || edge.face < 0 || edge.face >= mesh.face_edges.count ( ) )
			return false;

		if ( mesh.edges [ static_cast < size_t > ( edge.twin ) ].twin != e || mesh.edges [ static_cast < size_t > ( edge.next ) ].face != edge.face || mesh.edges [ static_cast < size_t > ( edge.twin ) ].origin != mesh.edges [ static_cast < size_t > ( edge.next ) ].origin )
			return false;

	}

	for ( int32_t f = 0; f < mesh.face_edges.count ( ); f++ ) {

		int32_t start = mesh.face_edges [ static_cast < size_t > ( f ) ];
		int32_t at = start;
		int32_t steps = 0;

		if ( start < 0 || start >= count || mesh.edges [ static_cast < size_t > ( start ) ].face != f )
			return false;

		do {

			at = mesh.edges [ static_cast < size_t > ( at ) ].next;
			steps++;

		} while ( at != start && steps <= count );

		if ( at != start )
			return false;

	}

	for ( int32_t v = 0; v < mesh.vertex_edges.count ( ); v++ )
		if ( mesh.vertex_edges [ static_cast < size_t > ( v ) ] >= count || mesh.edges [ static_cast < size_t > ( mesh.vertex_edges [ static_cast < size_t > ( v ) ] ) ].origin != v )
			return false;

	return true;

}

double assets::hull_mesh_volume ( const hull_mesh& mesh ) {

	double volume = 0.0;

	for ( int32_t f = 0; f < mesh.face_edges.count ( ); f++ ) {

		int32_t start = mesh.face_edges [ static_cast < size_t > ( f ) ];
		int32_t first = mesh.edges [ static_cast < size_t > ( start ) ].origin;
		int32_t at = mesh.edges [ static_cast < size_t > ( start ) ].next;

		for ( int32_t guard = 0; guard < 256; guard++ ) {

			int32_t next = mesh.edges [ static_cast < size_t > ( at ) ].next;

			if ( next == start )
				break;

			const float* a = mesh.positions.data ( ) + first * 3;
			const float* b = mesh.positions.data ( ) + mesh.edges [ static_cast < size_t > ( at ) ].origin * 3;
			const float* c = mesh.positions.data ( ) + mesh.edges [ static_cast < size_t > ( next ) ].origin * 3;

			volume += ( static_cast < double > ( a [ 0 ] ) * ( static_cast < double > ( b [ 1 ] ) * c [ 2 ] - static_cast < double > ( b [ 2 ] ) * c [ 1 ] ) - static_cast < double > ( a [ 1 ] ) * ( static_cast < double > ( b [ 0 ] ) * c [ 2 ] - static_cast < double > ( b [ 2 ] ) * c [ 0 ] ) + static_cast < double > ( a [ 2 ] ) * ( static_cast < double > ( b [ 0 ] ) * c [ 1 ] - static_cast < double > ( b [ 1 ] ) * c [ 0 ] ) ) / 6.0;
			at = next;

		}

	}

	return volume;

}