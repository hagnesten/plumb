#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/json/json.h"

namespace assets {

	struct gltf_scene {

		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < uint16_t > joints;
		base::list < float > weights;
		base::list < uint32_t > indices;
		base::list < base::text > node_names;
		base::list < int32_t > node_parents;
		base::list < int32_t > skin_joints;
		int32_t primitives = 0;
		int32_t animations = 0;

	};

	struct gltf_source {

		const json::value* root = nullptr;
		const uint8_t* bin = nullptr;
		uint64_t bin_size = 0;

	};

	const json::value* json_array ( const json::value* object, const char* key );

	int32_t json_int ( const json::value* object, const char* key, int32_t fallback );

	int32_t gltf_type_width ( const char* type );

	bool read_accessor ( const gltf_source& source, int32_t accessor, base::list < float >& out, int32_t& width );

	bool read_glb ( const uint8_t* data, uint64_t size, gltf_scene& out, base::text& problem );

}