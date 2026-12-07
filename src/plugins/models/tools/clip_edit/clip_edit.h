#pragma once

#include "plugins/models/core/core.h"

namespace models {

	void multiply_quaternion ( const float* a, const float* b, float* out );

	bool rotate_part_track ( assets::nm_clip_data& part, int32_t track, const float* axis, float degrees );

}