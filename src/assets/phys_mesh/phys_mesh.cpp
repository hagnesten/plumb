#include "assets/phys_mesh/phys_mesh.h"
#include "base/math/math.h"
#include "base/sort/sort.h"

int32_t assets::phys_mesh_node ( const kv3_tree& tree, int32_t part, int32_t index ) {

	int32_t shape = tree_child ( tree, part, L"m_rnShape" );
	int32_t meshes = shape >= 0 ? tree_child ( tree, shape, L"m_meshes" ) : -1;

	if ( meshes < 0 || index < 0 || index >= tree.items [ static_cast < size_t > ( meshes ) ].children.count ( ) )
		return -1;

	return tree_child ( tree, tree.items [ static_cast < size_t > ( meshes ) ].children [ static_cast < size_t > ( index ) ], L"m_Mesh" );

}

bool assets::read_phys_mesh ( const kv3_tree& tree, int32_t mesh_node, phys_mesh& out ) {

	out = phys_mesh ( );

	if ( mesh_node < 0 )
		return false;

	int32_t vertices = tree_child ( tree, mesh_node, L"m_Vertices" );
	int32_t triangles = tree_child ( tree, mesh_node, L"m_Triangles" );
	int32_t nodes = tree_child ( tree, mesh_node, L"m_Nodes" );

	if ( vertices < 0 || triangles < 0 || nodes < 0 )
		return false;

	auto u32 = [ ] ( const base::list < uint8_t >& blob, int32_t at ) {

		return static_cast < uint32_t > ( blob [ static_cast < size_t > ( at ) ] ) | static_cast < uint32_t > ( blob [ static_cast < size_t > ( at + 1 ) ] ) << 8 | static_cast < uint32_t > ( blob [ static_cast < size_t > ( at + 2 ) ] ) << 16 | static_cast < uint32_t > ( blob [ static_cast < size_t > ( at + 3 ) ] ) << 24;

	};

	auto f32 = [ & ] ( const base::list < uint8_t >& blob, int32_t at ) {

		uint32_t bits = u32 ( blob, at );
		float value = 0.0f;

		for ( int32_t b = 0; b < 4; b++ )
			reinterpret_cast < uint8_t* > ( &value ) [ b ] = static_cast < uint8_t > ( bits >> ( b * 8 ) );

		return value;

	};

	const base::list < uint8_t >& vertex_blob = tree.items [ static_cast < size_t > ( vertices ) ].blob;
	const base::list < uint8_t >& triangle_blob = tree.items [ static_cast < size_t > ( triangles ) ].blob;
	const base::list < uint8_t >& node_blob = tree.items [ static_cast < size_t > ( nodes ) ].blob;

	if ( vertex_blob.count ( ) % 12 || triangle_blob.count ( ) % 12 || node_blob.count ( ) % phys_node_bytes )
		return false;

	for ( int32_t at = 0; at < vertex_blob.count ( ); at += 4 )
		out.vertices.push ( f32 ( vertex_blob, at ) );

	for ( int32_t at = 0; at < triangle_blob.count ( ); at += 4 )
		out.triangles.push ( u32 ( triangle_blob, at ) );

	for ( int32_t at = 0; at < node_blob.count ( ); at += phys_node_bytes ) {

		phys_node& node = out.nodes.emplace ( );

		for ( int32_t k = 0; k < 3; k++ ) {

			node.low [ k ] = f32 ( node_blob, at + k * 4 );
			node.high [ k ] = f32 ( node_blob, at + 16 + k * 4 );

		}

		node.children = u32 ( node_blob, at + 12 );
		node.offset = u32 ( node_blob, at + 28 );

	}

	const wchar_t* keys [ 3 ] = { L"m_vMin", L"m_vMax", L"m_vOrthographicAreas" };
	float* targets [ 3 ] = { out.low, out.high, out.areas };

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t item = tree_child ( tree, mesh_node, keys [ k ] );

		for ( int32_t axis = 0; item >= 0 && axis < 3 && axis < tree.items [ static_cast < size_t > ( item ) ].children.count ( ); axis++ )
			targets [ k ] [ axis ] = static_cast < float > ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( item ) ].children [ static_cast < size_t > ( axis ) ] ) ].real );

	}

	for ( uint32_t index : out.triangles )
		if ( index >= static_cast < uint32_t > ( out.vertices.count ( ) / 3 ) )
			return false;

	return true;

}

void assets::write_phys_mesh ( kv3_tree& tree, int32_t mesh_node, const phys_mesh& mesh ) {

	auto put32 = [ ] ( base::list < uint8_t >& blob, uint32_t value ) {

		for ( int32_t b = 0; b < 4; b++ )
			blob.push ( static_cast < uint8_t > ( value >> ( b * 8 ) ) );

	};

	auto put_float = [ & ] ( base::list < uint8_t >& blob, float value ) {

		uint32_t bits = 0;

		for ( int32_t b = 0; b < 4; b++ )
			bits |= static_cast < uint32_t > ( reinterpret_cast < const uint8_t* > ( &value ) [ b ] ) << ( b * 8 );

		put32 ( blob, bits );

	};

	base::list < uint8_t > vertex_blob;
	base::list < uint8_t > triangle_blob;
	base::list < uint8_t > node_blob;

	for ( float value : mesh.vertices )
		put_float ( vertex_blob, value );

	for ( uint32_t value : mesh.triangles )
		put32 ( triangle_blob, value );

	for ( const phys_node& node : mesh.nodes ) {

		for ( int32_t k = 0; k < 3; k++ )
			put_float ( node_blob, node.low [ k ] );

		put32 ( node_blob, node.children );

		for ( int32_t k = 0; k < 3; k++ )
			put_float ( node_blob, node.high [ k ] );

		put32 ( node_blob, node.offset );

	}

	const wchar_t* blobs [ 3 ] = { L"m_Vertices", L"m_Triangles", L"m_Nodes" };
	base::list < uint8_t >* sources [ 3 ] = { &vertex_blob, &triangle_blob, &node_blob };

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t item = tree_child ( tree, mesh_node, blobs [ k ] );

		if ( item >= 0 )
			tree.items [ static_cast < size_t > ( item ) ].blob = *sources [ k ];

	}

	const wchar_t* keys [ 3 ] = { L"m_vMin", L"m_vMax", L"m_vOrthographicAreas" };
	const float* values [ 3 ] = { mesh.low, mesh.high, mesh.areas };

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t item = tree_child ( tree, mesh_node, keys [ k ] );

		for ( int32_t axis = 0; item >= 0 && axis < 3 && axis < tree.items [ static_cast < size_t > ( item ) ].children.count ( ); axis++ ) {

			int32_t child = tree.items [ static_cast < size_t > ( item ) ].children [ static_cast < size_t > ( axis ) ];

			if ( static_cast < float > ( tree.items [ static_cast < size_t > ( child ) ].real ) != values [ k ] [ axis ] )
				tree_set_number ( tree, child, values [ k ] [ axis ] );

		}

	}

}

void assets::phys_mesh_bounds ( phys_mesh& mesh ) {

	for ( int32_t k = 0; k < 3; k++ ) {

		mesh.low [ k ] = 1e30f;
		mesh.high [ k ] = -1e30f;

	}

	for ( uint32_t index : mesh.triangles )
		for ( int32_t k = 0; k < 3; k++ ) {

			float value = mesh.vertices [ static_cast < size_t > ( index ) * 3 + k ];

			mesh.low [ k ] = base::min ( mesh.low [ k ], value );
			mesh.high [ k ] = base::max ( mesh.high [ k ], value );

		}

}

void assets::phys_mesh_coverage ( const phys_mesh& mesh, int32_t mode, float* out ) {

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( uint32_t index : mesh.triangles )
		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], mesh.vertices [ static_cast < size_t > ( index ) * 3 + k ] );
			high [ k ] = base::max ( high [ k ], mesh.vertices [ static_cast < size_t > ( index ) * 3 + k ] );

		}

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		int32_t u = ( axis + 1 ) % 3;
		int32_t v = ( axis + 2 ) % 3;
		float span_u = high [ u ] - low [ u ];
		float span_v = high [ v ] - low [ v ];
		bool cells [ phys_area_grid * phys_area_grid ] = { };
		int32_t covered = 0;

		for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

			float pu [ 3 ] = { };
			float pv [ 3 ] = { };

			for ( int32_t c = 0; c < 3; c++ ) {

				const float* p = mesh.vertices.data ( ) + static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t + c ) ] ) * 3;

				pu [ c ] = span_u > 0.0f ? ( p [ u ] - low [ u ] ) / span_u * phys_area_grid : 0.0f;
				pv [ c ] = span_v > 0.0f ? ( p [ v ] - low [ v ] ) / span_v * phys_area_grid : 0.0f;

			}

			float area = ( pu [ 1 ] - pu [ 0 ] ) * ( pv [ 2 ] - pv [ 0 ] ) - ( pu [ 2 ] - pu [ 0 ] ) * ( pv [ 1 ] - pv [ 0 ] );

			if ( math::abs ( area ) < 1e-9f )
				continue;

			int32_t u0 = base::max ( static_cast < int32_t > ( math::floor ( base::min ( pu [ 0 ], base::min ( pu [ 1 ], pu [ 2 ] ) ) ) ), 0 );
			int32_t u1 = base::min ( static_cast < int32_t > ( math::floor ( base::max ( pu [ 0 ], base::max ( pu [ 1 ], pu [ 2 ] ) ) ) ), phys_area_grid - 1 );
			int32_t v0 = base::max ( static_cast < int32_t > ( math::floor ( base::min ( pv [ 0 ], base::min ( pv [ 1 ], pv [ 2 ] ) ) ) ), 0 );
			int32_t v1 = base::min ( static_cast < int32_t > ( math::floor ( base::max ( pv [ 0 ], base::max ( pv [ 1 ], pv [ 2 ] ) ) ) ), phys_area_grid - 1 );

			for ( int32_t cv = v0; cv <= v1; cv++ ) {

				for ( int32_t cu = u0; cu <= u1; cu++ ) {

					bool hit = false;

					if ( mode == 1 )
						hit = true;
					else if ( mode == 2 ) {

						float box_low [ 2 ] = { static_cast < float > ( cu ), static_cast < float > ( cv ) };
						float box_high [ 2 ] = { static_cast < float > ( cu + 1 ), static_cast < float > ( cv + 1 ) };

						hit = true;

						for ( int32_t e = 0; e < 3 && hit; e++ ) {

							float ex = pu [ ( e + 1 ) % 3 ] - pu [ e ];
							float ey = pv [ ( e + 1 ) % 3 ] - pv [ e ];
							float nx = -ey;
							float ny = ex;
							float tri_low = 1e30f;
							float tri_high = -1e30f;
							float box_min = 1e30f;
							float box_max = -1e30f;

							for ( int32_t c = 0; c < 3; c++ ) {

								float d = pu [ c ] * nx + pv [ c ] * ny;

								tri_low = base::min ( tri_low, d );
								tri_high = base::max ( tri_high, d );

							}

							for ( int32_t corner = 0; corner < 4; corner++ ) {

								float d = ( corner & 1 ? box_high [ 0 ] : box_low [ 0 ] ) * nx + ( corner & 2 ? box_high [ 1 ] : box_low [ 1 ] ) * ny;

								box_min = base::min ( box_min, d );
								box_max = base::max ( box_max, d );

							}

							hit = tri_high > box_min && box_max > tri_low;

						}

						for ( int32_t axis2 = 0; axis2 < 2 && hit; axis2++ ) {

							const float* values = axis2 == 0 ? pu : pv;
							float tri_low = base::min ( values [ 0 ], base::min ( values [ 1 ], values [ 2 ] ) );
							float tri_high = base::max ( values [ 0 ], base::max ( values [ 1 ], values [ 2 ] ) );

							hit = tri_high > box_low [ axis2 ] && box_high [ axis2 ] > tri_low;

						}

					} else {

						float x = static_cast < float > ( cu ) + 0.5f;
						float y = static_cast < float > ( cv ) + 0.5f;
						float d0 = ( pu [ 1 ] - pu [ 0 ] ) * ( y - pv [ 0 ] ) - ( pv [ 1 ] - pv [ 0 ] ) * ( x - pu [ 0 ] );
						float d1 = ( pu [ 2 ] - pu [ 1 ] ) * ( y - pv [ 1 ] ) - ( pv [ 2 ] - pv [ 1 ] ) * ( x - pu [ 1 ] );
						float d2 = ( pu [ 0 ] - pu [ 2 ] ) * ( y - pv [ 2 ] ) - ( pv [ 0 ] - pv [ 2 ] ) * ( x - pu [ 2 ] );

						hit = ( d0 >= 0.0f && d1 >= 0.0f && d2 >= 0.0f ) || ( d0 <= 0.0f && d1 <= 0.0f && d2 <= 0.0f );

					}

					if ( hit && !cells [ cv * phys_area_grid + cu ] ) {

						cells [ cv * phys_area_grid + cu ] = true;
						covered++;

					}

				}

			}

		}

		out [ axis ] = static_cast < float > ( covered ) / static_cast < float > ( phys_area_grid * phys_area_grid );

	}

}

void assets::build_phys_bvh ( phys_mesh& mesh ) {

	int32_t count = mesh.triangles.count ( ) / 3;
	base::list < int32_t > order;
	base::list < float > centers;
	base::list < uint32_t > sorted;

	mesh.nodes.clear ( );

	for ( int32_t t = 0; t < count; t++ ) {

		order.push ( t );

		for ( int32_t k = 0; k < 3; k++ ) {

			float sum = 0.0f;

			for ( int32_t c = 0; c < 3; c++ )
				sum += mesh.vertices [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + c ) ] ) * 3 + k ];

			centers.push ( sum / 3.0f );

		}

	}

	auto build = [ & ] ( auto& self, int32_t first, int32_t total ) -> void {

		int32_t index = mesh.nodes.count ( );
		phys_node node;
		float center_low [ 3 ] = { 1e30f, 1e30f, 1e30f };
		float center_high [ 3 ] = { -1e30f, -1e30f, -1e30f };

		for ( int32_t k = 0; k < 3; k++ ) {

			node.low [ k ] = 1e30f;
			node.high [ k ] = -1e30f;

		}

		for ( int32_t i = first; i < first + total; i++ ) {

			int32_t t = order [ static_cast < size_t > ( i ) ];

			for ( int32_t c = 0; c < 3; c++ )
				for ( int32_t k = 0; k < 3; k++ ) {

					float value = mesh.vertices [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + c ) ] ) * 3 + k ];

					node.low [ k ] = base::min ( node.low [ k ], value );
					node.high [ k ] = base::max ( node.high [ k ], value );

				}

			for ( int32_t k = 0; k < 3; k++ ) {

				center_low [ k ] = base::min ( center_low [ k ], centers [ static_cast < size_t > ( t * 3 + k ) ] );
				center_high [ k ] = base::max ( center_high [ k ], centers [ static_cast < size_t > ( t * 3 + k ) ] );

			}

		}

		mesh.nodes.push ( node );

		if ( total <= phys_leaf_limit ) {

			mesh.nodes [ static_cast < size_t > ( index ) ].children = ( phys_leaf_type << 30 ) | static_cast < uint32_t > ( total );
			mesh.nodes [ static_cast < size_t > ( index ) ].offset = static_cast < uint32_t > ( first );

			return;

		}

		int32_t axis = 0;

		for ( int32_t k = 1; k < 3; k++ )
			if ( center_high [ k ] - center_low [ k ] > center_high [ axis ] - center_low [ axis ] )
				axis = k;

		base::sort ( order.data ( ) + first, total, [ & ] ( int32_t a, int32_t b ) {

			float x = centers [ static_cast < size_t > ( a * 3 + axis ) ];
			float y = centers [ static_cast < size_t > ( b * 3 + axis ) ];

			return x != y ? x < y : a < b;

		} );

		int32_t half = total / 2;

		self ( self, first, half );

		int32_t right = mesh.nodes.count ( );

		self ( self, first + half, total - half );
		mesh.nodes [ static_cast < size_t > ( index ) ].children = ( static_cast < uint32_t > ( axis ) << 30 ) | static_cast < uint32_t > ( right - index );
		mesh.nodes [ static_cast < size_t > ( index ) ].offset = 0;

	};

	if ( count > 0 )
		build ( build, 0, count );

	for ( int32_t t : order )
		for ( int32_t c = 0; c < 3; c++ )
			sorted.push ( mesh.triangles [ static_cast < size_t > ( t * 3 + c ) ] );

	mesh.triangles = static_cast < base::list < uint32_t >&& > ( sorted );
	phys_mesh_bounds ( mesh );

}

bool assets::check_phys_bvh ( const phys_mesh& mesh, phys_mesh_check& out ) {

	out = phys_mesh_check ( );

	int32_t count = mesh.triangles.count ( ) / 3;
	base::list < uint8_t > seen;
	bool ok = !mesh.nodes.empty ( ) || count == 0;

	seen.fill ( static_cast < size_t > ( count ), 0 );

	auto within = [ ] ( const float* low, const float* high, float value, int32_t axis ) {

		float slack = 1e-3f * base::max ( 1.0f, base::max ( math::abs ( low [ axis ] ), math::abs ( high [ axis ] ) ) );

		return value >= low [ axis ] - slack && value <= high [ axis ] + slack;

	};

	auto visit = [ & ] ( auto& self, int32_t index, int32_t depth ) -> void {

		if ( !ok || index < 0 || index >= mesh.nodes.count ( ) || depth > 128 ) {

			ok = false;

			return;

		}

		const phys_node& node = mesh.nodes [ static_cast < size_t > ( index ) ];

		out.depth = base::max ( out.depth, depth );

		if ( ( node.children >> 30 ) == phys_leaf_type ) {

			uint32_t total = node.children & 0x3FFFFFFFu;

			out.leaves++;

			for ( uint32_t t = node.offset; t < node.offset + total && ok; t++ ) {

				if ( t >= static_cast < uint32_t > ( count ) || seen [ t ] ) {

					ok = false;

					break;

				}

				seen [ t ] = 1;
				out.covered++;

				for ( int32_t c = 0; c < 3 && ok; c++ )
					for ( int32_t k = 0; k < 3 && ok; k++ )
						ok = within ( node.low, node.high, mesh.vertices [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + c ) ] ) * 3 + k ], k );

			}

			return;

		}

		int32_t right = index + static_cast < int32_t > ( node.children & 0x3FFFFFFFu );

		if ( right <= index + 1 ) {

			ok = false;

			return;

		}

		int32_t pair [ 2 ] = { index + 1, right };

		for ( int32_t child : pair ) {

			if ( child >= mesh.nodes.count ( ) ) {

				ok = false;

				return;

			}

			const phys_node& inner = mesh.nodes [ static_cast < size_t > ( child ) ];

			for ( int32_t k = 0; k < 3 && ok; k++ )
				ok = within ( node.low, node.high, inner.low [ k ], k ) && within ( node.low, node.high, inner.high [ k ], k );

		}

		self ( self, index + 1, depth + 1 );
		self ( self, right, depth + 1 );

	};

	if ( count > 0 )
		visit ( visit, 0, 0 );

	out.ok = ok && out.covered == count;

	return out.ok;

}