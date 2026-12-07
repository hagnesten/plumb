#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "assets/meshopt/meshopt.h"

namespace assets {

	extern const uint8_t mesh_code_aux [ 16 ];

	uint64_t measure_group ( const uint8_t* values, int32_t bits );

	void pack_group ( base::list < uint8_t >& out, const uint8_t* values, int32_t bits );

	void pack_bytes ( base::list < uint8_t >& out, const uint8_t* values, int32_t count, const int32_t* bits );

	void delta_lane ( const uint8_t* block, int32_t count, int32_t vertex_size, const uint8_t* last, int32_t byte, int32_t channel, uint8_t* lane );

	int32_t choose_control ( const uint8_t* lane, int32_t count, int32_t aligned );

	int64_t lane_cost ( const uint8_t* lane, int32_t count, int32_t aligned );

	int32_t choose_channel ( const uint8_t* vertices, int32_t vertex_count, int32_t vertex_size, int32_t group );

	void encode_vertices ( const uint8_t* vertices, int32_t vertex_count, int32_t vertex_size, int32_t version, base::list < uint8_t >& out );

	void write_vbyte ( base::list < uint8_t >& out, uint32_t value );

	void write_index_delta ( base::list < uint8_t >& out, uint32_t value, uint32_t last );

	int32_t find_edge ( const edge_ring& ring, uint32_t a, uint32_t b, uint32_t c );

	int32_t find_vertex ( const vertex_ring& ring, uint32_t value );

	void encode_indices ( const uint32_t* indices, int32_t index_count, int32_t version, base::list < uint8_t >& out );

	bool same_triangles ( const uint32_t* a, const uint32_t* b, int32_t index_count );

}