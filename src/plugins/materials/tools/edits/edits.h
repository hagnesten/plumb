#pragma once

#include "plugins/materials/core/core.h"

namespace materials {

	constexpr int32_t vector_part_limit = 4;

	int32_t parse_numbers ( const wchar_t* text, double* out, int32_t room );

}