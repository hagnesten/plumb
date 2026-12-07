#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr int32_t speed_step_count = 8;

	extern const float speed_steps [ speed_step_count ];

	float next_speed ( float speed, int32_t direction );

}