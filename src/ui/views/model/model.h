#pragma once

#include "ui/core/app/app.h"

namespace ui {

	constexpr float model_panel_width = 260.0f;

	constexpr float model_panel_gap = 12.0f;

	constexpr float model_field_min = 0.35f;

	constexpr float model_field_max = 1.9f;

	constexpr float model_field_step = 0.0872665f;

	constexpr float model_fly_fast = 4.0f;

	constexpr float model_fly_rate = 1.25f;

	constexpr int32_t model_view_limit = 12;

	extern const wchar_t* const model_view_names [ static_cast < int32_t > ( render::scene_view::COUNT ) ];

}