#pragma once

#include "ui/core/app/app.h"

namespace ui {

	constexpr float editor_key_width = 0.56f;

	constexpr int32_t editor_value_depth = 6;

	double editor_step ( double value, bool whole );

}