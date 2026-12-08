#pragma once

#include "assets/mesh_topology/mesh_topology.h"
#include "assets/obj_io/obj_io.h"
#include "assets/smd_io/smd_io.h"
#include "assets/gltf_read/gltf_read.h"

namespace assets {

	struct import_mesh {

		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < int32_t > joints;
		base::list < float > weights;
		base::list < uint32_t > triangles;
		base::list < base::text > bone_names;
		base::list < int32_t > bone_parents;
		base::list < float > bone_positions;

	};

	struct import_key {

		int32_t position = -1;
		int32_t normal = -1;
		int32_t uv = -1;
		int32_t vertex = -1;

	};

	struct import_result {

		int32_t vertices = 0;
		int32_t triangles = 0;
		int32_t skinned = 0;
		int32_t unbound = 0;

	};

	void view_to_source ( const float* view, float* out );

	int32_t import_vertex_count ( const import_mesh& mesh );

	bool import_from_obj ( const obj_scene& scene, import_mesh& out );

	bool import_from_smd ( const smd_scene& scene, import_mesh& out );

	bool import_from_gltf ( const gltf_scene& scene, import_mesh& out );

	bool apply_import ( editable_doc& doc, const topology_call& call, const import_mesh& mesh, const base::list < int32_t >& bone_map, import_result& result, base::text& problem );

}