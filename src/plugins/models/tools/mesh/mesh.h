#pragma once

#include "plugins/models/core/core.h"
#include "assets/mesh_edit/mesh_edit.h"

namespace models {

	bool transform_mesh_doc ( assets::editable_doc& doc, int32_t mesh, const float* offset, float scale, doc_history::doc_step* step );

}