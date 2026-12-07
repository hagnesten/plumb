#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/kv3/kv3.h"

namespace assets {

	constexpr int32_t format_float3 = 6;

	constexpr int32_t format_float4 = 2;

	constexpr int32_t format_float2 = 16;

	constexpr int32_t format_half2 = 34;

	constexpr int32_t format_unorm16x2 = 35;

	constexpr int32_t format_snorm16x2 = 37;

	constexpr int32_t format_rgba8_unorm = 28;

	constexpr int32_t format_rgba8_uint = 30;

	constexpr int32_t format_rgba16_uint = 12;

	constexpr int32_t model_bone_limit = 1024;

	struct model_vertex {

		float position [ 3 ] = { };
		float normal [ 3 ] = { };
		float uv [ 2 ] = { };
		uint16_t bones [ 4 ] = { };
		float weights [ 4 ] = { };

	};

	struct model_part {

		uint32_t first_index = 0;
		uint32_t index_count = 0;
		base::text material;
		int32_t mesh = 0;
		uint32_t lod_mask = 1;
		uint64_t group_mask = ~0ull;

	};

	struct model_bone {

		base::text name;
		int32_t parent = -1;
		float position [ 3 ] = { };
		float rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float world [ 16 ] = { };

	};

	struct material_group {

		base::text name;
		base::list < base::text > materials;

	};

	struct model_mesh {

		base::text name;
		base::list < model_vertex > vertices;
		base::list < uint32_t > indices;
		base::list < model_part > parts;
		base::list < base::text > mesh_names;
		base::list < base::text > mesh_groups;
		base::list < material_group > material_groups;
		base::list < model_bone > bones;
		uint64_t default_groups = ~0ull;
		int32_t lod_count = 1;
		bool skinned = false;
		float low [ 3 ] = { };
		float high [ 3 ] = { };

	};

	struct vertex_field {

		int32_t format = 0;
		int32_t offset = -1;

	};

	struct mesh_buffer {

		int32_t count = 0;
		int32_t stride = 0;
		base::list < uint8_t > bytes;
		base::list < uint32_t > values;
		vertex_field position;
		vertex_field texcoord;
		vertex_field blend_indices;
		vertex_field blend_weights;
		bool loaded = false;

	};

	constexpr uint32_t vbib_buffer_bytes = 24;

	constexpr uint32_t vbib_attribute_bytes = 56;

	constexpr uint32_t vbib_semantic_bytes = 32;

	constexpr uint32_t vbib_size_mask = 0x3FFFFFF;

	constexpr uint32_t vbib_zstd_flag = 0x8000000;

	bool resource_block_at ( const uint8_t* data, uint64_t size, int32_t index, uint64_t& offset, uint64_t& length );

	float half_to_float ( uint32_t bits );

	bool read_field ( const uint8_t* vertex, const vertex_field& field, int32_t components, float* out );

	bool load_buffer ( const uint8_t* data, uint64_t size, const kv3_document& control, int32_t buffer, bool indices, base::list < uint8_t >& vertex_bytes, base::list < uint32_t >& index_values, int32_t& count, int32_t& stride );

	void set_vertex_field ( mesh_buffer& buffer, const wchar_t* semantic, int64_t index, const vertex_field& field );

	bool read_vbib ( const uint8_t* data, uint64_t size, int32_t block, base::list < mesh_buffer >& vertices, base::list < mesh_buffer >& indices );

	void smooth_normals ( model_mesh& mesh );

	bool load_vmdl ( const uint8_t* data, uint64_t size, model_mesh& out, base::text& problem );

	bool load_embedded_mesh ( const uint8_t* data, uint64_t size, const kv3_document& control, int32_t embedded, const kv3_document& model, model_mesh& out );

	void read_model_data ( const kv3_document& model, model_mesh& out );

	void build_bone_matrices ( model_mesh& out );

	void quaternion_matrix ( const float* rotation, const float* position, float* matrix );

	void model_bounds ( model_mesh& out, uint32_t lod_mask, uint64_t group_mask );

	bool material_texture ( const uint8_t* data, uint64_t size, base::text& texture );

}