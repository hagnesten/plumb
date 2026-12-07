#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t mesh_group = 16;

	constexpr int32_t mesh_block_bytes = 8192;

	constexpr int32_t mesh_block_limit = 256;

	constexpr int32_t mesh_tail_v0 = 32;

	constexpr int32_t mesh_tail_v1 = 24;

	constexpr uint8_t mesh_vertex_header = 0xA0;

	constexpr uint8_t mesh_index_header = 0xE0;

	extern const int32_t mesh_bits_v0 [ 4 ];

	extern const int32_t mesh_bits_v1 [ 5 ];

	struct edge_ring {

		uint32_t a [ 16 ];
		uint32_t b [ 16 ];
		uint32_t offset = 0;

	};

	struct vertex_ring {

		uint32_t value [ 16 ];
		uint32_t offset = 0;

	};

	int32_t mesh_block_size ( int32_t vertex_size );

	const uint8_t* unpack_group ( const uint8_t* data, const uint8_t* end, uint8_t* out, int32_t bits );

	const uint8_t* unpack_bytes ( const uint8_t* data, const uint8_t* end, uint8_t* out, int32_t count, const int32_t* bits );

	void apply_deltas ( const uint8_t* deltas, uint8_t* vertices, int32_t count, int32_t vertex_size, const uint8_t* last, int32_t width, bool use_xor, int32_t rotation );

	bool decode_vertices ( const uint8_t* data, uint64_t size, int32_t vertex_count, int32_t vertex_size, base::list < uint8_t >& out );

	uint32_t read_vbyte ( const uint8_t*& data );

	uint32_t read_index_delta ( const uint8_t*& data, uint32_t last );

	void push_vertex ( vertex_ring& ring, uint32_t value, bool advance );

	void push_edge ( edge_ring& ring, uint32_t a, uint32_t b );

	bool decode_indices ( const uint8_t* data, uint64_t size, int32_t index_count, base::list < uint32_t >& out );

}