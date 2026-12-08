#pragma once

#include "plugins/models/core/core.h"
#include "assets/phys_mesh/phys_mesh.h"

namespace models {

	int32_t selected_triangles ( const assets::model_mesh& mesh, const base::list < int32_t >& selection, base::list < uint32_t >& out );

}