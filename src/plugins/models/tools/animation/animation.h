#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr float anim_speed_low = 0.05f;

	constexpr float anim_speed_high = 4.0f;

	int32_t clip_frame ( int32_t frames, float fps, bool loops, double seconds );

}