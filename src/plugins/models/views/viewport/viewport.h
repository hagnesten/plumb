#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr float viewport_drag_speed = 0.006f;

	constexpr float viewport_zoom_step = 0.18f;

	constexpr float viewport_toggle_size = 24.0f;

	constexpr float timeline_height = 36.0f;

	constexpr float viewmodel_fov = 68.0f;

	constexpr float viewmodel_eye_distance = 10.0f;

	void push_overlay_line ( base::list < float >& lines, const float* a, const float* b, render::color tint );

}