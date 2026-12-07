#pragma once

#include "plugins/models/core/core.h"
#include "assets/phys_edit/phys_edit.h"

namespace models {

	bool invert_affine ( const float* matrix, float* out );

	void source_to_view ( const float* source, float* out );

	void view_to_source ( const float* view, float* out );

	int32_t dominant_bone ( const assets::model_vertex& vertex );

	void fit_capsule ( const float* low, const float* high, float* a, float* b, float& radius );

}