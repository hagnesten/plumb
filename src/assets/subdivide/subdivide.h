#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	constexpr int32_t subdivide_level_limit = 3;

	struct subdivide_report {

		int32_t triangles_before = 0;
		int32_t triangles_after = 0;
		int32_t vertices_added = 0;
		int32_t open_edges = 0;
		int32_t crease_edges = 0;
		int32_t corners = 0;

	};

	bool loop_subdivide ( const topology_mesh& mesh, topology_edit& out, subdivide_report& report, base::text& problem );

}