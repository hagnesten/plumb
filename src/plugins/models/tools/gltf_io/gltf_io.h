#pragma once

#include "plugins/models/core/core.h"
#include "assets/gltf/gltf.h"
#include "assets/gltf_read/gltf_read.h"

namespace models {

	void model_gltf_input ( const assets::model_mesh& mesh, const assets::anim_set* anims, const wchar_t* name, assets::gltf_input& out );

	bool set_vertex_positions_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const float* view_positions, int32_t count, doc_history::doc_step* step, int32_t& moved );

}