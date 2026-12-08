#pragma once

#include "plugins/models/core/core.h"
#include "assets/decimate/decimate.h"
#include "assets/mesh_topology/mesh_topology.h"

namespace models {

	struct decimate_totals {

		int32_t buffers = 0;
		int32_t before = 0;
		int32_t after = 0;
		int32_t locked = 0;
		int32_t boundary_before = 0;
		int32_t boundary_after = 0;
		double max_error = 0.0;
		double mean_error = 0.0;
		int32_t collapses = 0;
		int32_t compacted = 0;
		int32_t compacted_calls = 0;
		int64_t normals = 0;
		base::list < int32_t > changed_meshes;
		base::list < int32_t > changed_buffers;

	};

	bool decimate_doc ( assets::editable_doc& doc, int32_t mesh, float keep, doc_history::doc_step* step, decimate_totals& out );

}