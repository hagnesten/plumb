#pragma once

#include "plugins/models/core/core.h"
#include "assets/mesh_edit/mesh_edit.h"

namespace models {

	constexpr int32_t selection_draw_limit = 6000;

	bool build_vertex_spans ( const assets::editable_doc& doc, base::list < vertex_span >& out, int32_t& total );

	bool move_vertices_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, const float* offset, float scale, doc_history::doc_step* step );

	int32_t delete_faces_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, doc_history::doc_step* step );

	int32_t count_live_triangles ( const assets::model_mesh& mesh );

	bool transform_mesh_doc ( assets::editable_doc& doc, int32_t mesh, const float* offset, float scale, doc_history::doc_step* step );

}