#pragma once

#include "plugins/models/core/core.h"
#include "plugins/shared/doc_history/doc_history.h"
#include "assets/mesh_ops/mesh_ops.h"

namespace models {

	constexpr int32_t geometry_op_count = 9;

	constexpr int32_t geometry_normals_op = 8;

	extern const wchar_t* const geometry_op_names [ geometry_op_count ];

	struct geometry_target {

		int32_t mesh = -1;
		int32_t call = -1;
		base::list < uint8_t > vertices;
		base::list < uint8_t > faces;

	};

	struct geometry_added {

		int32_t mesh = -1;
		int32_t buffer = -1;
		int32_t first = 0;
		int32_t count = 0;

	};

	int32_t geometry_op_index ( const wchar_t* name );

	int32_t run_geometry_op ( int32_t op, const assets::topology_mesh& mesh, const geometry_target& target, float amount, float depth, assets::topology_edit& out, base::text& problem );

	int32_t geometry_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, int32_t op, float amount, float depth, doc_history::doc_step* step, base::list < geometry_added >& added, base::text& problem );

}