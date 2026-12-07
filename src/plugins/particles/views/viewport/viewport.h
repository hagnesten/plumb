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

	constexpr int32_t editor_overlay_count = 5;

	extern const wchar_t* const editor_overlay_names [ editor_overlay_count ];

	constexpr int32_t editor_stand_in_count = 4;

	extern const wchar_t* const editor_stand_in_names [ editor_stand_in_count ];

	extern const wchar_t* const editor_stand_in_paths [ editor_stand_in_count ];

	constexpr int32_t editor_overlay_limit = 1500;

	constexpr int32_t editor_id_limit = 80;

	constexpr int32_t editor_highlight_limit = 300;

	constexpr double editor_highlight_hold = 1.4;

	constexpr float editor_gizmo_crowd = 44.0f;

	constexpr float editor_velocity_scale = 0.08f;

	void overlay_line ( base::list < float >& lines, const float* a, const float* b, render::color tint );

	void source_to_render ( const float* source, float* out );

	void render_to_source ( const float* render_point, float* out );

}