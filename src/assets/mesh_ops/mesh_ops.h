#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	struct edge_count {

		uint64_t key = 0;
		int32_t count = 0;

	};

	struct cell_vertex {

		uint64_t cell = 0;
		int32_t vertex = 0;

	};

	void canonical_vertices ( const topology_mesh& mesh, base::list < int32_t >& out );

	uint64_t edge_key ( int32_t a, int32_t b );

	void count_edges ( const base::list < int32_t >& canon, const topology_mesh& mesh, const base::list < uint8_t >& faces, base::list < edge_count >& out );

	int32_t edge_uses ( const base::list < edge_count >& counts, uint64_t key );

	float outward_sign ( const topology_mesh& mesh );

	void face_normal ( const topology_mesh& mesh, int32_t face, float* out );

	int32_t extrude_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, float distance, float inset, bool walls, topology_edit& out );

	int32_t weld_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, float distance, topology_edit& out );

	int32_t mirror_faces ( const topology_mesh& mesh, int32_t axis, topology_edit& out );

	int32_t flip_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, topology_edit& out );

	bool boundary_loop ( const topology_mesh& mesh, const base::list < int32_t >& canon, const base::list < uint8_t >& faces, base::list < int32_t >& loop );

	int32_t bridge_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, topology_edit& out, base::text& problem );

}