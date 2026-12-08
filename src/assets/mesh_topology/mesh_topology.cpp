#include "assets/mesh_topology/mesh_topology.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "assets/vmdl/vmdl.h"
#include "base/math/math.h"

bool assets::read_topology_calls ( const editable_doc& doc, int32_t mesh, base::list < topology_call >& out ) {

	out.clear ( );

	int32_t control = control_block ( doc );

	if ( control < 0 || !doc.blocks [ static_cast < size_t > ( control ) ].structured )
		return false;

	const kv3_tree& ctrl = doc.blocks [ static_cast < size_t > ( control ) ].tree;
	int32_t meshes = tree_child ( ctrl, ctrl.root, L"embedded_meshes" );

	if ( meshes < 0 || mesh < 0 || mesh >= ctrl.items [ static_cast < size_t > ( meshes ) ].children.count ( ) )
		return false;

	int32_t embedded = ctrl.items [ static_cast < size_t > ( meshes ) ].children [ static_cast < size_t > ( mesh ) ];
	int32_t data_block = static_cast < int32_t > ( tree_number ( ctrl, embedded, L"m_nDataBlock", tree_number ( ctrl, embedded, L"data_block", -1.0 ) ) );
	bool morphs = tree_number ( ctrl, embedded, L"m_nMorphBlock", tree_number ( ctrl, embedded, L"morph_block", -1.0 ) ) >= 0.0;

	if ( data_block < 0 || data_block >= doc.blocks.count ( ) || !doc.blocks [ static_cast < size_t > ( data_block ) ].structured )
		return false;

	const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( data_block ) ].tree;
	int32_t objects = tree_child ( tree, tree.root, L"m_sceneObjects" );

	for ( int32_t o = 0; objects >= 0 && o < tree.items [ static_cast < size_t > ( objects ) ].children.count ( ); o++ ) {

		int32_t object = tree.items [ static_cast < size_t > ( objects ) ].children [ static_cast < size_t > ( o ) ];
		int32_t calls = tree_child ( tree, object, L"m_drawCalls" );

		for ( int32_t c = 0; calls >= 0 && c < tree.items [ static_cast < size_t > ( calls ) ].children.count ( ); c++ ) {

			int32_t node = tree.items [ static_cast < size_t > ( calls ) ].children [ static_cast < size_t > ( c ) ];
			int32_t vertex_list = tree_child ( tree, node, L"m_vertexBuffers" );
			int32_t index_node = tree_child ( tree, node, L"m_indexBuffer" );
			topology_call& made = out.emplace ( );

			made.mesh = mesh;
			made.data_block = data_block;
			made.object = object;
			made.node = node;
			made.start = static_cast < int64_t > ( tree_number ( tree, node, L"m_nStartIndex", 0.0 ) );
			made.count = static_cast < int64_t > ( tree_number ( tree, node, L"m_nIndexCount", 0.0 ) );
			made.base_vertex = static_cast < int64_t > ( tree_number ( tree, node, L"m_nBaseVertex", 0.0 ) );
			made.vertex_count = static_cast < int64_t > ( tree_number ( tree, node, L"m_nVertexCount", 0.0 ) );
			made.meshlets = tree_number ( tree, node, L"m_nNumMeshlets", 0.0 ) > 0.0;
			made.morphs = morphs;

			if ( vertex_list >= 0 && tree.items [ static_cast < size_t > ( vertex_list ) ].children.count ( ) > 0 )
				made.vertex_buffer = static_cast < int32_t > ( tree_number ( tree, tree.items [ static_cast < size_t > ( vertex_list ) ].children [ 0 ], L"m_hBuffer", 0.0 ) );

			if ( index_node >= 0 )
				made.index_buffer = static_cast < int32_t > ( tree_number ( tree, index_node, L"m_hBuffer", 0.0 ) );

		}

	}

	return true;

}

bool assets::read_topology_mesh ( const editable_doc& doc, const topology_call& call, topology_mesh& out ) {

	out = topology_mesh ( );

	base::list < mesh_vertex_data > vertex_list;
	base::list < mesh_index_data > index_list;

	if ( !read_mesh_vertices ( doc, call.mesh, vertex_list ) || !read_mesh_indices ( doc, call.mesh, index_list ) )
		return false;

	const mesh_vertex_data* vertices = nullptr;
	const mesh_index_data* indices = nullptr;

	for ( const mesh_vertex_data& data : vertex_list )
		if ( data.buffer == call.vertex_buffer )
			vertices = &data;

	for ( const mesh_index_data& data : index_list )
		if ( data.buffer == call.index_buffer )
			indices = &data;

	if ( !vertices || !indices || call.start < 0 || call.start + call.count > indices->values.count ( ) )
		return false;

	out.vertex_count = vertices->count;
	out.positions.resize ( static_cast < size_t > ( vertices->count ) * 3 );

	for ( int32_t v = 0; v < vertices->count; v++ )
		if ( !mesh_position ( *vertices, v, out.positions.data ( ) + static_cast < size_t > ( v ) * 3 ) )
			return false;

	for ( int64_t i = call.start; i + 2 < call.start + call.count; i += 3 )
		for ( int32_t k = 0; k < 3; k++ )
			out.triangles.push ( static_cast < uint32_t > ( indices->values [ static_cast < size_t > ( i + k ) ] + call.base_vertex ) );

	return true;

}

bool assets::read_buffer_topology ( const editable_doc& doc, int32_t mesh, int32_t vertex_buffer, topology_mesh& out ) {

	out = topology_mesh ( );

	base::list < topology_call > calls;
	bool any = false;

	if ( !read_topology_calls ( doc, mesh, calls ) )
		return false;

	for ( const topology_call& call : calls ) {

		topology_mesh part;

		if ( call.vertex_buffer != vertex_buffer || !read_topology_mesh ( doc, call, part ) )
			continue;

		if ( !any ) {

			out.positions = part.positions;
			out.vertex_count = part.vertex_count;
			any = true;

		}

		for ( uint32_t corner : part.triangles )
			out.triangles.push ( corner );

	}

	return any;

}

bool assets::topology_blocks ( const editable_doc& doc, const topology_call& call, base::list < int32_t >& out ) {

	out.clear ( );

	base::list < mesh_vertex_data > vertex_list;
	base::list < mesh_index_data > index_list;

	if ( !read_mesh_vertices ( doc, call.mesh, vertex_list ) || !read_mesh_indices ( doc, call.mesh, index_list ) )
		return false;

	for ( const mesh_vertex_data& data : vertex_list )
		if ( data.buffer == call.vertex_buffer )
			out.push ( data.block );

	for ( const mesh_index_data& data : index_list ) {

		bool seen = false;

		for ( int32_t block : out )
			seen = seen || block == data.block;

		if ( data.buffer == call.index_buffer && !seen )
			out.push ( data.block );

	}

	return out.count ( ) > 0;

}

bool assets::morph_room ( const editable_doc& doc, const topology_call& call, int32_t added, base::text& problem ) {

	int32_t control = control_block ( doc );

	if ( control < 0 )
		return false;

	const kv3_tree& ctrl = doc.blocks [ static_cast < size_t > ( control ) ].tree;
	int32_t meshes = tree_child ( ctrl, ctrl.root, L"embedded_meshes" );

	if ( meshes < 0 || call.mesh < 0 || call.mesh >= ctrl.items [ static_cast < size_t > ( meshes ) ].children.count ( ) )
		return false;

	int32_t embedded = ctrl.items [ static_cast < size_t > ( meshes ) ].children [ static_cast < size_t > ( call.mesh ) ];
	int32_t block = static_cast < int32_t > ( tree_number ( ctrl, embedded, L"m_nMorphBlock", tree_number ( ctrl, embedded, L"morph_block", -1.0 ) ) );

	if ( block < 0 || block >= doc.blocks.count ( ) || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
		return true;

	const kv3_tree& morph = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int64_t cells = static_cast < int64_t > ( tree_number ( morph, morph.root, L"m_nWidth", 0.0 ) ) * static_cast < int64_t > ( tree_number ( morph, morph.root, L"m_nHeight", 0.0 ) );

	if ( cells <= 0 || added <= 0 )
		return true;

	base::list < mesh_vertex_data > vertex_list;

	if ( !read_mesh_vertices ( doc, call.mesh, vertex_list ) )
		return false;

	int64_t total = added;
	int32_t last = -1;

	for ( const mesh_vertex_data& data : vertex_list ) {

		total += data.count;
		last = base::max ( last, data.buffer );

	}

	if ( call.vertex_buffer != last ) {

		problem = base::text ( L"morph targets number vertices across all of this mesh's buffers; only its last buffer can take new vertices" );

		return false;

	}

	if ( total > cells ) {

		problem = base::text ( L"the morph grid has no room for that many new vertices" );

		return false;

	}

	return true;

}

bool assets::apply_topology ( editable_doc& doc, const topology_call& call, const topology_edit& edit, base::list < int32_t >& raw_blocks, base::text& problem ) {

	raw_blocks.clear ( );

	auto fail = [ & ] ( const wchar_t* text ) {

		problem = base::text ( text );

		return false;

	};

	if ( call.meshlets )
		return fail ( L"this draw call is split into meshlets, which topology edits do not rebuild yet" );

	if ( call.morphs && !morph_room ( doc, call, edit.sources.count ( ), problem ) )
		return false;

	if ( edit.positions.count ( ) != edit.sources.count ( ) * 3 || edit.triangles.count ( ) % 3 )
		return fail ( L"the edit is malformed" );

	if ( edit.triangles.empty ( ) )
		return fail ( L"the edit would remove every triangle of the draw call" );

	base::list < mesh_vertex_data > vertex_list;
	base::list < mesh_index_data > index_list;

	if ( !read_mesh_vertices ( doc, call.mesh, vertex_list ) || !read_mesh_indices ( doc, call.mesh, index_list ) )
		return fail ( L"the mesh buffers could not be read" );

	mesh_vertex_data* vertices = nullptr;
	mesh_index_data* indices = nullptr;

	for ( mesh_vertex_data& data : vertex_list )
		if ( data.buffer == call.vertex_buffer )
			vertices = &data;

	for ( mesh_index_data& data : index_list )
		if ( data.buffer == call.index_buffer )
			indices = &data;

	if ( !vertices || !indices || vertices->position_offset < 0 || ( vertices->position_format != format_float3 && vertices->position_format != format_float4 ) )
		return fail ( L"the draw call's buffers have no float positions" );

	if ( call.start < 0 || call.start + call.count > indices->values.count ( ) )
		return fail ( L"the draw call's index range is outside its buffer" );

	int32_t old_count = vertices->count;
	int32_t added = edit.sources.count ( );

	for ( int32_t source : edit.sources )
		if ( source < 0 || source >= old_count )
			return fail ( L"a new vertex copies a vertex that does not exist" );

	if ( added ) {

		vertices->bytes.resize ( static_cast < size_t > ( old_count + added ) * static_cast < size_t > ( vertices->stride ) );

		for ( int32_t k = 0; k < added; k++ ) {

			const uint8_t* from = vertices->bytes.data ( ) + static_cast < size_t > ( edit.sources [ static_cast < size_t > ( k ) ] ) * vertices->stride;
			uint8_t* to = vertices->bytes.data ( ) + static_cast < size_t > ( old_count + k ) * vertices->stride;

			for ( int32_t b = 0; b < vertices->stride; b++ )
				to [ b ] = from [ b ];

		}

		vertices->count = old_count + added;

		for ( int32_t k = 0; k < added; k++ )
			set_mesh_position ( *vertices, old_count + k, edit.positions.data ( ) + static_cast < size_t > ( k ) * 3 );

		bool blends = edit.blend_with.count ( ) == added && edit.blend_weight.count ( ) == added;

		for ( int32_t k = 0; blends && k < added; k++ ) {

			int32_t other = edit.blend_with [ static_cast < size_t > ( k ) ];
			float t = edit.blend_weight [ static_cast < size_t > ( k ) ];
			int32_t first = edit.sources [ static_cast < size_t > ( k ) ];

			if ( other < 0 || other >= old_count || t <= 0.0f )
				continue;

			uint8_t* made = vertices->bytes.data ( ) + static_cast < size_t > ( old_count + k ) * vertices->stride;

			if ( vertices->uv_offset >= 0 ) {

				vertex_field field;
				float a [ 2 ] = { };
				float b [ 2 ] = { };

				field.format = vertices->uv_format;
				field.offset = vertices->uv_offset;

				if ( read_field ( vertices->bytes.data ( ) + static_cast < size_t > ( first ) * vertices->stride, field, 2, a ) && read_field ( vertices->bytes.data ( ) + static_cast < size_t > ( other ) * vertices->stride, field, 2, b ) ) {

					float mixed [ 2 ] = { a [ 0 ] + ( b [ 0 ] - a [ 0 ] ) * t, a [ 1 ] + ( b [ 1 ] - a [ 1 ] ) * t };

					write_field ( made, vertices->uv_offset, vertices->uv_format, 2, mixed );

				}

			}

			int32_t joints [ 2 ] [ 4 ] = { };
			float weights [ 2 ] [ 4 ] = { };

			if ( read_blend ( *vertices, first, joints [ 0 ], weights [ 0 ] ) && read_blend ( *vertices, other, joints [ 1 ], weights [ 1 ] ) ) {

				int32_t merged_joints [ 8 ] = { };
				float merged_weights [ 8 ] = { };
				int32_t merged = 0;

				for ( int32_t side = 0; side < 2; side++ )
					for ( int32_t j = 0; j < 4; j++ ) {

						float w = weights [ side ] [ j ] * ( side ? t : 1.0f - t );

						if ( w <= 0.0f )
							continue;

						int32_t slot = -1;

						for ( int32_t m = 0; m < merged; m++ )
							if ( merged_joints [ m ] == joints [ side ] [ j ] )
								slot = m;

						if ( slot < 0 ) {

							slot = merged++;
							merged_joints [ slot ] = joints [ side ] [ j ];

						}

						merged_weights [ slot ] += w;

					}

				for ( int32_t a = 1; a < merged; a++ )
					for ( int32_t b = a; b > 0 && merged_weights [ b - 1 ] < merged_weights [ b ]; b-- ) {

						float w = merged_weights [ b ];
						int32_t j = merged_joints [ b ];

						merged_weights [ b ] = merged_weights [ b - 1 ];
						merged_joints [ b ] = merged_joints [ b - 1 ];
						merged_weights [ b - 1 ] = w;
						merged_joints [ b - 1 ] = j;

					}

				int32_t out_joints [ 4 ] = { };
				float out_weights [ 4 ] = { };
				float total = 0.0f;

				for ( int32_t j = 0; j < 4 && j < merged; j++ ) {

					out_joints [ j ] = merged_joints [ j ];
					out_weights [ j ] = merged_weights [ j ];
					total += merged_weights [ j ];

				}

				for ( int32_t j = 0; j < 4 && total > 0.0f; j++ )
					out_weights [ j ] /= total;

				if ( merged > 0 && total > 0.0f )
					write_blend ( *vertices, old_count + k, out_joints, out_weights );

			}

		}

	}

	base::list < uint32_t > fresh;
	uint32_t highest = 0;

	for ( uint32_t corner : edit.triangles ) {

		if ( static_cast < int64_t > ( corner ) < call.base_vertex || corner >= static_cast < uint32_t > ( vertices->count ) )
			return fail ( L"a triangle uses a vertex outside the draw call" );

		uint32_t value = static_cast < uint32_t > ( corner - call.base_vertex );

		highest = base::max ( highest, value );
		fresh.push ( value );

	}

	if ( highest > 0xFFFF && indices->stride == 2 )
		indices->stride = 4;

	base::list < uint32_t > values;
	int64_t end = call.start + call.count;

	for ( int64_t i = 0; i < call.start; i++ )
		values.push ( indices->values [ static_cast < size_t > ( i ) ] );

	for ( uint32_t value : fresh )
		values.push ( value );

	for ( int64_t i = end; i < indices->values.count ( ); i++ )
		values.push ( indices->values [ static_cast < size_t > ( i ) ] );

	int64_t delta = static_cast < int64_t > ( fresh.count ( ) ) - call.count;

	indices->values = values;
	indices->count = values.count ( );

	kv3_tree& tree = doc.blocks [ static_cast < size_t > ( call.data_block ) ].tree;
	base::list < topology_call > calls;

	read_topology_calls ( doc, call.mesh, calls );

	for ( const topology_call& other : calls ) {

		if ( other.node == call.node || other.index_buffer != call.index_buffer || other.start < end || !delta )
			continue;

		int32_t item = tree_child ( tree, other.node, L"m_nStartIndex" );

		if ( item >= 0 )
			tree_set_number ( tree, item, static_cast < double > ( other.start + delta ) );

	}

	int32_t count_item = tree_child ( tree, call.node, L"m_nIndexCount" );
	int32_t range_item = tree_child ( tree, call.node, L"m_nVertexCount" );

	if ( count_item >= 0 && delta )
		tree_set_number ( tree, count_item, static_cast < double > ( fresh.count ( ) ) );

	if ( range_item >= 0 && static_cast < int64_t > ( highest ) + 1 > call.vertex_count )
		tree_set_number ( tree, range_item, static_cast < double > ( highest + 1 ) );

	if ( added ) {

		const wchar_t* keys [ 2 ] = { L"m_vMinBounds", L"m_vMaxBounds" };

		for ( int32_t side = 0; side < 2; side++ ) {

			int32_t bound = tree_child ( tree, call.object, keys [ side ] );

			if ( bound < 0 || tree.items [ static_cast < size_t > ( bound ) ].children.count ( ) < 3 )
				continue;

			for ( int32_t axis = 0; axis < 3; axis++ ) {

				int32_t item = tree.items [ static_cast < size_t > ( bound ) ].children [ static_cast < size_t > ( axis ) ];
				double value = tree.items [ static_cast < size_t > ( item ) ].real;
				double wanted = value;

				for ( int32_t k = 0; k < added; k++ ) {

					double p = edit.positions [ static_cast < size_t > ( k ) * 3 + axis ];

					wanted = side == 0 ? base::min ( wanted, p ) : base::max ( wanted, p );

				}

				if ( wanted != value )
					tree_set_number ( tree, item, wanted );

			}

		}

	}

	doc.blocks [ static_cast < size_t > ( call.data_block ) ].changed = true;

	if ( added ) {

		raw_blocks.push ( vertices->block );
		store_mesh_vertices ( doc, *vertices );

	}

	if ( vertices->block != indices->block || !added )
		raw_blocks.push ( indices->block );

	store_mesh_indices ( doc, *indices );

	return true;

}