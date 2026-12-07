#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr float anim_speed_low = 0.05f;

	constexpr float anim_speed_high = 4.0f;

	int32_t clip_frame ( const assets::anim_clip& clip, double seconds );

}