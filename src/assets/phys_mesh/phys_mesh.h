#pragma once

#include "assets/kv3_edit/kv3_edit.h"

namespace assets {

	constexpr int32_t phys_node_bytes = 32;

	constexpr uint32_t phys_leaf_type = 3;

	constexpr int32_t phys_leaf_limit = 4;

	struct phys_node {

		float low [ 3 ] = { };
		float high [ 3 ] = { };
		uint32_t children = 0;
		uint32_t offset = 0;

	};

	struct phys_mesh {

		base::list < float > vertices;
		base::list < uint32_t > triangles;
		base::list < phys_node > nodes;
		float low [ 3 ] = { };
		float high [ 3 ] = { };
		float areas [ 3 ] = { };

	};

	struct phys_mesh_check {

		int32_t leaves = 0;
		int32_t covered = 0;
		int32_t depth = 0;
		bool ok = false;

	};

	bool read_phys_mesh ( const kv3_tree& tree, int32_t mesh_node, phys_mesh& out );

	void write_phys_mesh ( kv3_tree& tree, int32_t mesh_node, const phys_mesh& mesh );

	void phys_mesh_bounds ( phys_mesh& mesh );

	constexpr int32_t phys_area_grid = 9;

	void phys_mesh_coverage ( const phys_mesh& mesh, int32_t mode, float* out );

	void build_phys_bvh ( phys_mesh& mesh );

	bool check_phys_bvh ( const phys_mesh& mesh, phys_mesh_check& out );

	int32_t phys_mesh_node ( const kv3_tree& tree, int32_t part, int32_t index );

}