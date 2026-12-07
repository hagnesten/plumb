#pragma once

#include "plugins/models/core/core.h"
#include "assets/mesh_edit/mesh_edit.h"

namespace models {

	constexpr int32_t weight_draw_limit = 8000;

	int32_t bind_vertices_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, int32_t bone, doc_history::doc_step* step );

}