#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr int32_t paint_default_size = 2048;

	void paint_bones_from_mesh ( const assets::model_mesh& mesh, base::list < assets::paint_bone >& out );

	void model_trace_bind ( const assets::model_mesh& mesh, render::trace_scene& out );

	bool paint_self_test ( base::writer& report );

}