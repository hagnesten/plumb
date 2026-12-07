#pragma once

#include "plugins/materials/core/core.h"

namespace materials {

	constexpr int32_t param_section_count = 5;

	extern const int32_t param_section_order [ param_section_count ];

	bool param_visible ( const assets::material_row& row, const wchar_t* filter );

}