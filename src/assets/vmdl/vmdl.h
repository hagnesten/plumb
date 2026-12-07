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

	struct model_vertex {

		float position [ 3 ] = { };
		float normal [ 3 ] = { };
		float uv [ 2 ] = { };

	};

	struct model_part {

		uint32_t first_index = 0;
		uint32_t index_count = 0;
		base::text material;

	};

	struct model_mesh {

		base::text name;
		base::list < model_vertex > vertices;
		base::list < uint32_t > indices;
		base::list < model_part > parts;
		float low [ 3 ] = { };
		float high [ 3 ] = { };

	};

	struct vertex_field {

		int32_t format = 0;
		int32_t offset = -1;

	};

	bool resource_block_at ( const uint8_t* data, uint64_t size, int32_t index, uint64_t& offset, uint64_t& length );

	float half_to_float ( uint32_t bits );

	bool read_field ( const uint8_t* vertex, const vertex_field& field, int32_t components, float* out );

	bool load_buffer ( const uint8_t* data, uint64_t size, const kv3_document& control, int32_t buffer, bool indices, base::list < uint8_t >& vertex_bytes, base::list < uint32_t >& index_values, int32_t& count, int32_t& stride );

	void smooth_normals ( model_mesh& mesh );

	bool load_vmdl ( const uint8_t* data, uint64_t size, model_mesh& out, base::text& problem );

	bool material_texture ( const uint8_t* data, uint64_t size, base::text& texture );

}