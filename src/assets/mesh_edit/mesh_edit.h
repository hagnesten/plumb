#pragma once

#include "assets/editable_doc/editable_doc.h"
#include "assets/vmdl/vmdl.h"

namespace assets {

	struct mesh_vertex_data {

		int32_t mesh = -1;
		int32_t buffer = -1;
		int32_t block = -1;
		int32_t node = -1;
		int32_t count = 0;
		int32_t stride = 0;
		int32_t position_offset = -1;
		int32_t position_format = 0;
		int32_t index_offset = -1;
		int32_t index_format = 0;
		int32_t weight_offset = -1;
		int32_t weight_format = 0;
		int32_t normal_offset = -1;
		int32_t normal_format = 0;
		int32_t tangent_offset = -1;
		int32_t tangent_format = 0;
		int32_t uv_offset = -1;
		int32_t uv_format = 0;
		int32_t descriptor = -1;
		bool meshopt = false;
		int32_t version = 1;
		base::list < uint8_t > bytes;

	};

	int32_t embedded_mesh_index ( const editable_doc& doc, int32_t mesh );

	int32_t ensure_remapped_bone ( editable_doc& doc, int32_t mesh_index, int32_t bone );

	void note_vertex_field ( mesh_vertex_data& data, const wchar_t* semantic, int64_t index, int32_t format, int32_t offset );

	bool read_blend ( const mesh_vertex_data& data, int32_t vertex, int32_t* indices, float* weights );

	bool write_blend ( mesh_vertex_data& data, int32_t vertex, const int32_t* indices, const float* weights );

	struct mesh_index_data {

		int32_t mesh = -1;
		int32_t buffer = -1;
		int32_t block = -1;
		int32_t node = -1;
		int32_t descriptor = -1;
		int32_t count = 0;
		int32_t stride = 0;
		bool meshopt = false;
		int32_t version = 1;
		base::list < uint32_t > values;

	};

	bool read_mesh_indices ( const editable_doc& doc, int32_t mesh, base::list < mesh_index_data >& out );

	void store_mesh_indices ( editable_doc& doc, const mesh_index_data& data );

	bool read_vbib_vertices ( const editable_doc& doc, int32_t mesh, int32_t block, base::list < mesh_vertex_data >& out );

	uint32_t raw_u32 ( const base::list < uint8_t >& bytes, uint64_t at );

	void put_u32 ( base::list < uint8_t >& bytes, uint64_t at, uint32_t value );

	int32_t control_block ( const editable_doc& doc );

	int32_t embedded_mesh_count ( const editable_doc& doc );

	bool read_mesh_vertices ( const editable_doc& doc, int32_t mesh, base::list < mesh_vertex_data >& out );

	bool mesh_position ( const mesh_vertex_data& data, int32_t vertex, float* out );

	void set_mesh_position ( mesh_vertex_data& data, int32_t vertex, const float* value );

	void store_mesh_vertices ( editable_doc& doc, const mesh_vertex_data& data );

	void set_element_shape ( kv3_tree& tree, int32_t node, int32_t count, int32_t stride );

	bool write_field ( uint8_t* vertex, int32_t offset, int32_t format, int32_t components, const float* values );

}