#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr int32_t editor_grid_lines = 24;

	constexpr int32_t editor_ring_segments = 48;

	constexpr float editor_control_hit = 9.0f;

	constexpr float editor_pick_radius = 10.0f;

	constexpr float editor_click_slop = 3.0f;

	constexpr double editor_pick_hold = 4.0;

	constexpr int32_t editor_model_boxes = 600;

	extern const wchar_t* const editor_motion_names [ static_cast < int32_t > ( assets::control_motion::COUNT ) ];

	void overlay_line ( base::list < float >& lines, const float* a, const float* b, render::color tint );

	void source_to_render ( const float* source, float* out );

	void render_to_source ( const float* render_point, float* out );

}