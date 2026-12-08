#include "assets/mesh_import/mesh_import.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "assets/weights/weights.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

void assets::view_to_source ( const float* view, float* out ) {

	float x = view [ 0 ];
	float y = view [ 1 ];
	float z = view [ 2 ];

	out [ 0 ] = x;
	out [ 1 ] = -z;
	out [ 2 ] = y;

}

int32_t assets::import_vertex_count ( const import_mesh& mesh ) {

	return mesh.positions.count ( ) / 3;

}

bool assets::import_from_obj ( const obj_scene& scene, import_mesh& out ) {

	out = import_mesh ( );

	base::list < import_key > keys;
	int32_t corners = scene.triangles.count ( );

	for ( int32_t c = 0; c < corners; c++ ) {

		import_key& key = keys.emplace ( );

		key.position = scene.triangles [ static_cast < size_t > ( c ) ];
		key.normal = c < scene.triangle_normals.count ( ) ? scene.triangle_normals [ static_cast < size_t > ( c ) ] : -1;
		key.uv = c < scene.triangle_uvs.count ( ) ? scene.triangle_uvs [ static_cast < size_t > ( c ) ] : -1;
		key.vertex = c;

	}

	base::list < import_key > sorted = keys;

	base::sort ( sorted.data ( ), sorted.count ( ), [ ] ( const import_key& a, const import_key& b ) {

		if ( a.position != b.position )
			return a.position < b.position;

		if ( a.normal != b.normal )
			return a.normal < b.normal;

		if ( a.uv != b.uv )
			return a.uv < b.uv;

		return a.vertex < b.vertex;

	} );

	base::list < int32_t > corner_vertex;
	bool any_normal = false;

	corner_vertex.fill ( static_cast < size_t > ( corners ), -1 );

	for ( int32_t i = 0; i < sorted.count ( ); i++ ) {

		const import_key& key = sorted [ static_cast < size_t > ( i ) ];
		bool same = i > 0 && sorted [ static_cast < size_t > ( i - 1 ) ].position == key.position && sorted [ static_cast < size_t > ( i - 1 ) ].normal == key.normal && sorted [ static_cast < size_t > ( i - 1 ) ].uv == key.uv;

		if ( same ) {

			corner_vertex [ static_cast < size_t > ( key.vertex ) ] = corner_vertex [ static_cast < size_t > ( sorted [ static_cast < size_t > ( i - 1 ) ].vertex ) ];

			continue;

		}

		if ( key.position < 0 || key.position * 3 + 2 >= scene.positions.count ( ) )
			return false;

		float source [ 3 ] = { };

		view_to_source ( scene.positions.data ( ) + static_cast < size_t > ( key.position ) * 3, source );
		corner_vertex [ static_cast < size_t > ( key.vertex ) ] = import_vertex_count ( out );

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( source [ k ] );

		float normal [ 3 ] = { };

		if ( key.normal >= 0 && key.normal * 3 + 2 < scene.normals.count ( ) ) {

			view_to_source ( scene.normals.data ( ) + static_cast < size_t > ( key.normal ) * 3, normal );
			any_normal = true;

		}

		for ( int32_t k = 0; k < 3; k++ )
			out.normals.push ( normal [ k ] );

		bool has_uv = key.uv >= 0 && key.uv * 2 + 1 < scene.uvs.count ( );

		out.uvs.push ( has_uv ? scene.uvs [ static_cast < size_t > ( key.uv ) * 2 ] : 0.0f );
		out.uvs.push ( has_uv ? scene.uvs [ static_cast < size_t > ( key.uv ) * 2 + 1 ] : 0.0f );

	}

	if ( !any_normal )
		out.normals.clear ( );

	for ( int32_t c = 0; c + 2 < corners; c += 3 )
		for ( int32_t k = 0; k < 3; k++ )
			out.triangles.push ( static_cast < uint32_t > ( corner_vertex [ static_cast < size_t > ( c + k ) ] ) );

	return !out.triangles.empty ( );

}

bool assets::import_from_smd ( const smd_scene& scene, import_mesh& out ) {

	out = import_mesh ( );

	base::list < float > worlds;

	smd_bone_worlds ( scene, worlds );

	for ( int32_t b = 0; b < scene.bones.count ( ); b++ ) {

		const smd_bone& bone = scene.bones [ static_cast < size_t > ( b ) ];
		float view [ 3 ] = { };
		float source [ 3 ] = { };

		out.bone_names.push ( bone.name );
		out.bone_parents.push ( bone.parent );

		if ( static_cast < int32_t > ( b * 12 + 11 ) < worlds.count ( ) ) {

			float smd [ 3 ] = { worlds [ static_cast < size_t > ( b * 12 + 3 ) ], worlds [ static_cast < size_t > ( b * 12 + 7 ) ], worlds [ static_cast < size_t > ( b * 12 + 11 ) ] };

			smd_to_view ( smd, view );

		}

		view_to_source ( view, source );

		for ( int32_t k = 0; k < 3; k++ )
			out.bone_positions.push ( source [ k ] );

	}

	for ( const smd_corner& corner : scene.corners ) {

		float view [ 3 ] = { };
		float source [ 3 ] = { };

		smd_to_view ( corner.position, view );
		view_to_source ( view, source );

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( source [ k ] );

		smd_to_view ( corner.normal, view );
		view_to_source ( view, source );

		for ( int32_t k = 0; k < 3; k++ )
			out.normals.push ( source [ k ] );

		out.uvs.push ( corner.uv [ 0 ] );
		out.uvs.push ( corner.uv [ 1 ] );

		for ( int32_t k = 0; k < 4; k++ ) {

			bool linked = corner.links > 0 ? k < corner.links : k == 0;
			int32_t bone = corner.links > 0 ? corner.bones [ k ] : corner.parent;

			out.joints.push ( linked ? bone : -1 );
			out.weights.push ( linked ? ( corner.links > 0 ? corner.weights [ k ] : 1.0f ) : 0.0f );

		}

		out.triangles.push ( static_cast < uint32_t > ( out.triangles.count ( ) ) );

	}

	return !out.triangles.empty ( ) && out.triangles.count ( ) % 3 == 0;

}

bool assets::import_from_gltf ( const gltf_scene& scene, import_mesh& out ) {

	out = import_mesh ( );

	int32_t count = scene.positions.count ( ) / 3;

	for ( int32_t v = 0; v < count; v++ ) {

		float source [ 3 ] = { };

		view_to_source ( scene.positions.data ( ) + static_cast < size_t > ( v ) * 3, source );

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( source [ k ] );

		if ( scene.normals.count ( ) == count * 3 ) {

			view_to_source ( scene.normals.data ( ) + static_cast < size_t > ( v ) * 3, source );

			for ( int32_t k = 0; k < 3; k++ )
				out.normals.push ( source [ k ] );

		}

		out.uvs.push ( scene.uvs.count ( ) == count * 2 ? scene.uvs [ static_cast < size_t > ( v ) * 2 ] : 0.0f );
		out.uvs.push ( scene.uvs.count ( ) == count * 2 ? scene.uvs [ static_cast < size_t > ( v ) * 2 + 1 ] : 0.0f );

		if ( scene.joints.count ( ) == count * 4 && scene.weights.count ( ) == count * 4 && !scene.skin_joints.empty ( ) ) {

			for ( int32_t k = 0; k < 4; k++ ) {

				int32_t joint = scene.joints [ static_cast < size_t > ( v ) * 4 + k ];
				float weight = scene.weights [ static_cast < size_t > ( v ) * 4 + k ];

				out.joints.push ( weight > 0.0f && joint < scene.skin_joints.count ( ) ? joint : -1 );
				out.weights.push ( weight > 0.0f && joint < scene.skin_joints.count ( ) ? weight : 0.0f );

			}

		}

	}

	for ( int32_t joint : scene.skin_joints ) {

		int32_t parent_node = joint >= 0 && joint < scene.node_parents.count ( ) ? scene.node_parents [ static_cast < size_t > ( joint ) ] : -1;
		int32_t parent = -1;

		for ( int32_t k = 0; k < scene.skin_joints.count ( ); k++ )
			if ( scene.skin_joints [ static_cast < size_t > ( k ) ] == parent_node )
				parent = k;

		out.bone_names.push ( joint >= 0 && joint < scene.node_names.count ( ) ? scene.node_names [ static_cast < size_t > ( joint ) ] : base::text ( L"" ) );
		out.bone_parents.push ( parent );

		for ( int32_t k = 0; k < 3; k++ )
			out.bone_positions.push ( 0.0f );

	}

	for ( uint32_t index : scene.indices )
		if ( index < static_cast < uint32_t > ( count ) )
			out.triangles.push ( index );

	out.triangles.resize ( static_cast < size_t > ( out.triangles.count ( ) / 3 * 3 ) );

	return !out.triangles.empty ( );

}

bool assets::apply_import ( editable_doc& doc, const topology_call& call, const import_mesh& mesh, const base::list < int32_t >& bone_map, import_result& result, base::text& problem ) {

	result = import_result ( );

	int32_t count = import_vertex_count ( mesh );

	if ( count <= 0 || mesh.triangles.empty ( ) ) {

		problem = base::text ( L"the file has no triangles" );

		return false;

	}

	topology_mesh current;

	if ( !read_topology_mesh ( doc, call, current ) ) {

		problem = base::text ( L"the draw call cannot be read" );

		return false;

	}

	int32_t template_vertex = current.triangles.empty ( ) ? static_cast < int32_t > ( call.base_vertex ) : static_cast < int32_t > ( current.triangles [ 0 ] );
	topology_edit edit;
	base::list < int32_t > touched;

	for ( int32_t v = 0; v < count; v++ ) {

		edit.sources.push ( template_vertex );

		for ( int32_t k = 0; k < 3; k++ )
			edit.positions.push ( mesh.positions [ static_cast < size_t > ( v ) * 3 + k ] );

	}

	for ( uint32_t corner : mesh.triangles )
		edit.triangles.push ( static_cast < uint32_t > ( current.vertex_count ) + corner );

	if ( !apply_topology ( doc, call, edit, touched, problem ) )
		return false;

	base::list < mesh_vertex_data > vertex_list;

	if ( !read_mesh_vertices ( doc, call.mesh, vertex_list ) ) {

		problem = base::text ( L"the grown vertex buffer cannot be read back" );

		return false;

	}

	mesh_vertex_data* data = nullptr;

	for ( mesh_vertex_data& candidate : vertex_list )
		if ( candidate.buffer == call.vertex_buffer )
			data = &candidate;

	if ( !data ) {

		problem = base::text ( L"the draw call's vertex buffer is gone" );

		return false;

	}

	int32_t mesh_index = embedded_mesh_index ( doc, call.mesh );
	bool skinned = mesh.joints.count ( ) == count * 4 && data->index_offset >= 0;

	for ( int32_t v = 0; v < count; v++ ) {

		uint8_t* vertex = data->bytes.data ( ) + static_cast < size_t > ( current.vertex_count + v ) * data->stride;

		if ( data->uv_offset >= 0 && mesh.uvs.count ( ) == count * 2 )
			write_field ( vertex, data->uv_offset, data->uv_format, 2, mesh.uvs.data ( ) + static_cast < size_t > ( v ) * 2 );

		if ( data->normal_offset >= 0 && mesh.normals.count ( ) == count * 3 ) {

			float normal [ 3 ] = { mesh.normals [ static_cast < size_t > ( v ) * 3 ], mesh.normals [ static_cast < size_t > ( v ) * 3 + 1 ], mesh.normals [ static_cast < size_t > ( v ) * 3 + 2 ] };
			float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );
			float first [ 3 ] = { };
			float second [ 3 ] = { };

			if ( length > 1e-6f ) {

				for ( int32_t k = 0; k < 3; k++ )
					normal [ k ] /= length;

				tangent_basis ( normal, first, second );
				encode_vertex_normal ( vertex, data->normal_offset, data->normal_format, normal, first, 1.0f );

			}

		}

		if ( !skinned )
			continue;

		base::list < weight_entry > entries;

		for ( int32_t k = 0; k < 4; k++ ) {

			int32_t joint = mesh.joints [ static_cast < size_t > ( v ) * 4 + k ];
			float weight = mesh.weights [ static_cast < size_t > ( v ) * 4 + k ];

			if ( joint < 0 || joint >= bone_map.count ( ) || weight <= 0.0f || bone_map [ static_cast < size_t > ( joint ) ] < 0 )
				continue;

			weight_entry& entry = entries.emplace ( );

			entry.bone = bone_map [ static_cast < size_t > ( joint ) ];
			entry.weight = weight;

		}

		if ( entries.empty ( ) ) {

			result.unbound++;

			continue;

		}

		vertex_weights value;
		int32_t indices [ weight_slots ] = { };
		float weights [ weight_slots ] = { };
		bool ok = true;
		int32_t first_local = -1;

		keep_strongest ( entries, value );

		if ( data->weight_offset < 0 ) {

			for ( int32_t k = 1; k < weight_slots; k++ ) {

				value.bones [ k ] = -1;
				value.weights [ k ] = 0.0f;

			}

			value.weights [ 0 ] = 1.0f;

		} else
			quantize_weights ( value );

		for ( int32_t k = 0; k < weight_slots && ok; k++ ) {

			if ( value.bones [ k ] < 0 )
				continue;

			indices [ k ] = ensure_remapped_bone ( doc, mesh_index, value.bones [ k ] );
			weights [ k ] = value.weights [ k ];
			ok = indices [ k ] >= 0;

			if ( first_local < 0 )
				first_local = indices [ k ];

		}

		for ( int32_t k = 0; k < weight_slots && ok; k++ )
			if ( value.bones [ k ] < 0 ) {

				indices [ k ] = first_local;
				weights [ k ] = 0.0f;

			}

		if ( ok && write_blend ( *data, current.vertex_count + v, indices, weights ) )
			result.skinned++;
		else
			result.unbound++;

	}

	store_mesh_vertices ( doc, *data );

	if ( mesh.normals.count ( ) != count * 3 && data->normal_offset >= 0 ) {

		base::list < topology_call > calls;
		base::list < uint8_t > which;

		which.fill ( static_cast < size_t > ( current.vertex_count + count ), 0 );

		for ( int32_t v = current.vertex_count; v < which.count ( ); v++ )
			which [ static_cast < size_t > ( v ) ] = 1;

		if ( read_topology_calls ( doc, call.mesh, calls ) )
			for ( const topology_call& fresh : calls )
				if ( fresh.node == call.node )
					recompute_normals ( doc, fresh, which );

	}

	result.vertices = count;
	result.triangles = mesh.triangles.count ( ) / 3;

	return true;

}