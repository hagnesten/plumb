#include "assets/phys_edit/phys_edit.h"
#include "base/math/math.h"

float assets::blob_float ( const base::list < uint8_t >& blob, int32_t at ) {

	if ( at < 0 || at + 4 > blob.count ( ) )
		return 0.0f;

	float value = 0.0f;

	for ( int32_t b = 0; b < 4; b++ )
		reinterpret_cast < uint8_t* > ( &value ) [ b ] = blob [ static_cast < size_t > ( at + b ) ];

	return value;

}

void assets::set_blob_float ( base::list < uint8_t >& blob, int32_t at, float value ) {

	if ( at < 0 || at + 4 > blob.count ( ) )
		return;

	for ( int32_t b = 0; b < 4; b++ )
		blob [ static_cast < size_t > ( at + b ) ] = reinterpret_cast < const uint8_t* > ( &value ) [ b ];

}

int32_t assets::physics_part_node ( const kv3_tree& tree, int32_t index ) {

	int32_t parts = tree_child ( tree, tree.root, L"m_parts" );

	if ( parts < 0 || index < 0 || index >= tree.items [ static_cast < size_t > ( parts ) ].children.count ( ) )
		return -1;

	return tree.items [ static_cast < size_t > ( parts ) ].children [ static_cast < size_t > ( index ) ];

}

bool assets::physics_part_center ( const kv3_tree& tree, int32_t part, float* center ) {

	int32_t shape = tree_child ( tree, part, L"m_rnShape" );
	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };
	int32_t seen = 0;

	auto note = [ & ] ( const float* p ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], p [ k ] );
			high [ k ] = base::max ( high [ k ], p [ k ] );

		}

		seen++;

	};

	auto vector_at = [ & ] ( int32_t node, float* out ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			out [ k ] = 0.0f;

			if ( node >= 0 && k < tree.items [ static_cast < size_t > ( node ) ].children.count ( ) ) {

				const kv3_item& part_item = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( node ) ].children [ static_cast < size_t > ( k ) ] ) ];

				out [ k ] = static_cast < float > ( part_item.kind == kv3_kind::REAL ? part_item.real : static_cast < double > ( part_item.integer ) );

			}

		}

	};

	int32_t hulls = tree_child ( tree, shape, L"m_hulls" );
	int32_t spheres = tree_child ( tree, shape, L"m_spheres" );
	int32_t capsules = tree_child ( tree, shape, L"m_capsules" );

	for ( int32_t h = 0; hulls >= 0 && h < tree.items [ static_cast < size_t > ( hulls ) ].children.count ( ); h++ ) {

		int32_t hull = tree_child ( tree, tree.items [ static_cast < size_t > ( hulls ) ].children [ static_cast < size_t > ( h ) ], L"m_Hull" );
		int32_t positions = tree_child ( tree, hull, L"m_VertexPositions" );

		if ( positions < 0 )
			continue;

		const base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( positions ) ].blob;

		for ( int32_t v = 0; v + 12 <= blob.count ( ); v += 12 ) {

			float p [ 3 ] = { blob_float ( blob, v ), blob_float ( blob, v + 4 ), blob_float ( blob, v + 8 ) };

			note ( p );

		}

	}

	for ( int32_t s = 0; spheres >= 0 && s < tree.items [ static_cast < size_t > ( spheres ) ].children.count ( ); s++ ) {

		float p [ 3 ] = { };

		vector_at ( tree_child ( tree, tree_child ( tree, tree.items [ static_cast < size_t > ( spheres ) ].children [ static_cast < size_t > ( s ) ], L"m_Sphere" ), L"m_vCenter" ), p );
		note ( p );

	}

	for ( int32_t c = 0; capsules >= 0 && c < tree.items [ static_cast < size_t > ( capsules ) ].children.count ( ); c++ ) {

		int32_t centers = tree_child ( tree, tree_child ( tree, tree.items [ static_cast < size_t > ( capsules ) ].children [ static_cast < size_t > ( c ) ], L"m_Capsule" ), L"m_vCenter" );

		for ( int32_t e = 0; centers >= 0 && e < tree.items [ static_cast < size_t > ( centers ) ].children.count ( ); e++ ) {

			float p [ 3 ] = { };

			vector_at ( tree.items [ static_cast < size_t > ( centers ) ].children [ static_cast < size_t > ( e ) ], p );
			note ( p );

		}

	}

	int32_t meshes = tree_child ( tree, shape, L"m_meshes" );

	for ( int32_t m = 0; meshes >= 0 && m < tree.items [ static_cast < size_t > ( meshes ) ].children.count ( ); m++ ) {

		int32_t vertices = tree_child ( tree, tree_child ( tree, tree.items [ static_cast < size_t > ( meshes ) ].children [ static_cast < size_t > ( m ) ], L"m_Mesh" ), L"m_Vertices" );

		if ( vertices < 0 )
			continue;

		const base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( vertices ) ].blob;

		for ( int32_t v = 0; v + 12 <= blob.count ( ); v += 12 ) {

			float p [ 3 ] = { blob_float ( blob, v ), blob_float ( blob, v + 4 ), blob_float ( blob, v + 8 ) };

			note ( p );

		}

	}

	if ( !seen )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		center [ k ] = ( low [ k ] + high [ k ] ) * 0.5f;

	return true;

}

bool assets::transform_physics_part ( kv3_tree& tree, int32_t part, const float* offset, float scale ) {

	float center [ 3 ] = { };

	if ( part < 0 || scale <= 0.0f || !physics_part_center ( tree, part, center ) )
		return false;

	float shift [ 3 ] = { };

	for ( int32_t k = 0; k < 3; k++ )
		shift [ k ] = center [ k ] * ( 1.0f - scale ) + offset [ k ];

	auto move_point = [ & ] ( float* p ) {

		for ( int32_t k = 0; k < 3; k++ )
			p [ k ] = p [ k ] * scale + shift [ k ];

	};

	auto move_vector_node = [ & ] ( int32_t node, bool point ) {

		for ( int32_t k = 0; node >= 0 && k < 3 && k < tree.items [ static_cast < size_t > ( node ) ].children.count ( ); k++ ) {

			int32_t item = tree.items [ static_cast < size_t > ( node ) ].children [ static_cast < size_t > ( k ) ];
			double value = tree.items [ static_cast < size_t > ( item ) ].kind == kv3_kind::REAL ? tree.items [ static_cast < size_t > ( item ) ].real : static_cast < double > ( tree.items [ static_cast < size_t > ( item ) ].integer );

			tree_set_number ( tree, item, point ? value * scale + shift [ k ] : value * scale );

		}

	};

	auto scale_number = [ & ] ( int32_t node, const wchar_t* key, double factor ) {

		int32_t item = tree_child ( tree, node, key );

		if ( item >= 0 )
			tree_set_number ( tree, item, tree.items [ static_cast < size_t > ( item ) ].real * factor );

	};

	int32_t shape = tree_child ( tree, part, L"m_rnShape" );
	int32_t hulls = tree_child ( tree, shape, L"m_hulls" );
	int32_t spheres = tree_child ( tree, shape, L"m_spheres" );
	int32_t capsules = tree_child ( tree, shape, L"m_capsules" );

	for ( int32_t h = 0; hulls >= 0 && h < tree.items [ static_cast < size_t > ( hulls ) ].children.count ( ); h++ ) {

		int32_t hull = tree_child ( tree, tree.items [ static_cast < size_t > ( hulls ) ].children [ static_cast < size_t > ( h ) ], L"m_Hull" );
		int32_t positions = tree_child ( tree, hull, L"m_VertexPositions" );
		int32_t planes = tree_child ( tree, hull, L"m_Planes" );
		int32_t bounds = tree_child ( tree, hull, L"m_Bounds" );

		if ( positions >= 0 ) {

			base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( positions ) ].blob;

			for ( int32_t v = 0; v + 12 <= blob.count ( ); v += 12 ) {

				float p [ 3 ] = { blob_float ( blob, v ), blob_float ( blob, v + 4 ), blob_float ( blob, v + 8 ) };

				move_point ( p );

				for ( int32_t k = 0; k < 3; k++ )
					set_blob_float ( blob, v + k * 4, p [ k ] );

			}

		}

		if ( planes >= 0 ) {

			base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( planes ) ].blob;

			for ( int32_t p = 0; p + 16 <= blob.count ( ); p += 16 ) {

				float normal [ 3 ] = { blob_float ( blob, p ), blob_float ( blob, p + 4 ), blob_float ( blob, p + 8 ) };
				float distance = blob_float ( blob, p + 12 );

				set_blob_float ( blob, p + 12, distance * scale + normal [ 0 ] * shift [ 0 ] + normal [ 1 ] * shift [ 1 ] + normal [ 2 ] * shift [ 2 ] );

			}

		}

		move_vector_node ( tree_child ( tree, hull, L"m_vCentroid" ), true );
		move_vector_node ( tree_child ( tree, bounds, L"m_vMinBounds" ), true );
		move_vector_node ( tree_child ( tree, bounds, L"m_vMaxBounds" ), true );
		int32_t areas = tree_child ( tree, hull, L"m_vOrthographicAreas" );

		for ( int32_t k = 0; areas >= 0 && k < tree.items [ static_cast < size_t > ( areas ) ].children.count ( ); k++ ) {

			int32_t item = tree.items [ static_cast < size_t > ( areas ) ].children [ static_cast < size_t > ( k ) ];

			tree_set_number ( tree, item, tree.items [ static_cast < size_t > ( item ) ].real * scale * scale );

		}
		scale_number ( hull, L"m_flMaxAngularRadius", scale );
		scale_number ( hull, L"m_flMinCentroidRadius", scale );
		scale_number ( hull, L"m_flVolume", static_cast < double > ( scale ) * scale * scale );
		scale_number ( hull, L"m_flSurfaceArea", static_cast < double > ( scale ) * scale );

	}

	for ( int32_t s = 0; spheres >= 0 && s < tree.items [ static_cast < size_t > ( spheres ) ].children.count ( ); s++ ) {

		int32_t sphere = tree_child ( tree, tree.items [ static_cast < size_t > ( spheres ) ].children [ static_cast < size_t > ( s ) ], L"m_Sphere" );

		move_vector_node ( tree_child ( tree, sphere, L"m_vCenter" ), true );
		scale_number ( sphere, L"m_flRadius", scale );

	}

	for ( int32_t c = 0; capsules >= 0 && c < tree.items [ static_cast < size_t > ( capsules ) ].children.count ( ); c++ ) {

		int32_t capsule = tree_child ( tree, tree.items [ static_cast < size_t > ( capsules ) ].children [ static_cast < size_t > ( c ) ], L"m_Capsule" );
		int32_t centers = tree_child ( tree, capsule, L"m_vCenter" );

		for ( int32_t e = 0; centers >= 0 && e < tree.items [ static_cast < size_t > ( centers ) ].children.count ( ); e++ )
			move_vector_node ( tree.items [ static_cast < size_t > ( centers ) ].children [ static_cast < size_t > ( e ) ], true );

		scale_number ( capsule, L"m_flRadius", scale );

	}

	int32_t meshes = tree_child ( tree, shape, L"m_meshes" );

	for ( int32_t m = 0; meshes >= 0 && m < tree.items [ static_cast < size_t > ( meshes ) ].children.count ( ); m++ ) {

		int32_t mesh = tree_child ( tree, tree.items [ static_cast < size_t > ( meshes ) ].children [ static_cast < size_t > ( m ) ], L"m_Mesh" );
		int32_t vertices = tree_child ( tree, mesh, L"m_Vertices" );
		int32_t nodes = tree_child ( tree, mesh, L"m_Nodes" );

		if ( vertices >= 0 ) {

			base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( vertices ) ].blob;

			for ( int32_t v = 0; v + 12 <= blob.count ( ); v += 12 ) {

				float p [ 3 ] = { blob_float ( blob, v ), blob_float ( blob, v + 4 ), blob_float ( blob, v + 8 ) };

				move_point ( p );

				for ( int32_t k = 0; k < 3; k++ )
					set_blob_float ( blob, v + k * 4, p [ k ] );

			}

		}

		if ( nodes >= 0 ) {

			base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( nodes ) ].blob;

			for ( int32_t n = 0; n + 32 <= blob.count ( ); n += 32 ) {

				float low [ 3 ] = { blob_float ( blob, n ), blob_float ( blob, n + 4 ), blob_float ( blob, n + 8 ) };
				float high [ 3 ] = { blob_float ( blob, n + 16 ), blob_float ( blob, n + 20 ), blob_float ( blob, n + 24 ) };

				move_point ( low );
				move_point ( high );

				for ( int32_t k = 0; k < 3; k++ ) {

					set_blob_float ( blob, n + k * 4, low [ k ] < high [ k ] ? low [ k ] : high [ k ] );
					set_blob_float ( blob, n + 16 + k * 4, low [ k ] < high [ k ] ? high [ k ] : low [ k ] );

				}

			}

		}

		int32_t low_item = tree_child ( tree, mesh, L"m_vMin" );
		int32_t high_item = tree_child ( tree, mesh, L"m_vMax" );

		move_vector_node ( low_item, true );
		move_vector_node ( high_item, true );

		for ( int32_t k = 0; scale < 0.0f && low_item >= 0 && high_item >= 0 && k < 3; k++ ) {

			int32_t a = tree.items [ static_cast < size_t > ( low_item ) ].children [ static_cast < size_t > ( k ) ];
			int32_t b = tree.items [ static_cast < size_t > ( high_item ) ].children [ static_cast < size_t > ( k ) ];
			double swap = tree.items [ static_cast < size_t > ( a ) ].real;

			tree_set_number ( tree, a, tree.items [ static_cast < size_t > ( b ) ].real );
			tree_set_number ( tree, b, swap );

		}

	}

	return true;

}

float assets::hull_plane_slack ( const kv3_tree& tree, int32_t hull ) {

	int32_t positions = tree_child ( tree, hull, L"m_VertexPositions" );
	int32_t planes = tree_child ( tree, hull, L"m_Planes" );

	if ( positions < 0 || planes < 0 )
		return 0.0f;

	const base::list < uint8_t >& points = tree.items [ static_cast < size_t > ( positions ) ].blob;
	const base::list < uint8_t >& faces = tree.items [ static_cast < size_t > ( planes ) ].blob;
	float worst = -1e30f;

	for ( int32_t p = 0; p + 16 <= faces.count ( ); p += 16 ) {

		float normal [ 3 ] = { blob_float ( faces, p ), blob_float ( faces, p + 4 ), blob_float ( faces, p + 8 ) };
		float distance = blob_float ( faces, p + 12 );

		for ( int32_t v = 0; v + 12 <= points.count ( ); v += 12 )
			worst = base::max ( worst, normal [ 0 ] * blob_float ( points, v ) + normal [ 1 ] * blob_float ( points, v + 4 ) + normal [ 2 ] * blob_float ( points, v + 8 ) - distance );

	}

	return worst;

}