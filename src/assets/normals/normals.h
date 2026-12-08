#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "assets/mesh_topology/mesh_topology.h"
#include "assets/vmdl/vmdl.h"

namespace assets {

	constexpr int32_t format_r32_uint = 42;

	void octahedral_decode ( float x, float y, float* out );

	void octahedral_encode ( const float* normal, float& x, float& y );

	void tangent_basis ( const float* normal, float* first, float* second );

	void decode_packed_frame ( uint32_t value, float* normal, float* tangent, float& sign );

	uint32_t encode_packed_frame ( const float* normal, const float* tangent, float sign );

	void decode_compressed_pair ( uint8_t a, uint8_t b, float* out );

	void encode_compressed_pair ( const float* normal, uint8_t& a, uint8_t& b );

	bool compressed_pair_canonical ( uint8_t a, uint8_t b );

	bool decode_vertex_normal ( const uint8_t* vertex, int32_t offset, int32_t format, float* normal, float* tangent, float& sign );

	bool encode_vertex_normal ( uint8_t* vertex, int32_t offset, int32_t format, const float* normal, const float* tangent, float sign );

	void geometric_normals ( const topology_mesh& mesh, base::list < float >& out );

	int32_t recompute_normals ( editable_doc& doc, const topology_call& call, const base::list < uint8_t >& which );

}