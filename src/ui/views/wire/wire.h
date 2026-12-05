#pragma once

#include "ui/core/app/app.h"

namespace ui {

	constexpr float wire_list_share = 0.52f;

	constexpr float wire_list_most = 0.64f;

	constexpr float wire_column_gap = 14.0f;

	float wire_chip_width ( render::canvas& c, const wchar_t* label );

}