#pragma once

#include "plugins/models/core/core.h"
#include "assets/subdivide/subdivide.h"

namespace models {

	struct subdivide_totals {

		int32_t levels = 0;
		int32_t triangles_before = 0;
		int32_t triangles_after = 0;
		int32_t vertices_added = 0;
		int32_t open_edges = 0;
		int32_t corners = 0;
		int64_t normals = 0;

	};

	bool subdivide_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, int32_t levels, doc_history::doc_step* step, subdivide_totals& out, base::text& problem );

}