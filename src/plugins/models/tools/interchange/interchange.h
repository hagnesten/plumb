#pragma once

#include "plugins/models/core/core.h"
#include "assets/obj_io/obj_io.h"
#include "assets/smd_io/smd_io.h"

namespace models {

	constexpr float interchange_snap = 1e-4f;

	int32_t snap_positions ( const assets::model_mesh& mesh, base::list < float >& wanted );

	bool smd_positions ( const assets::model_mesh& mesh, const assets::smd_scene& scene, base::list < float >& out );

	int32_t lod_corner_count ( const assets::model_mesh& mesh );

}