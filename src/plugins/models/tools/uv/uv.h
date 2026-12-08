#pragma once

#include "plugins/models/core/core.h"
#include "assets/uv_unwrap/uv_unwrap.h"
#include "assets/mesh_topology/mesh_topology.h"

namespace models {

	constexpr float uv_pane_height = 240.0f;

	constexpr int32_t uv_pane_triangles = 6000;

	struct uv_totals {

		int32_t triangles = 0;
		int32_t charts = 0;
		int32_t seam_vertices = 0;
		float used_area = 0.0f;

	};

	bool unwrap_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call_index, float margin, doc_history::doc_step* step, uv_totals& out, base::text& problem );

	bool call_uvs ( const assets::editable_doc& doc, const assets::topology_call& call, base::list < float >& uvs );

}