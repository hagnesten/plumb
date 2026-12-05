#pragma once

#include "ui/core/app/app.h"

namespace ui {

	constexpr int32_t debug_tab_count = 6;

	constexpr int32_t debug_source_tab = 2;

	extern const wchar_t* const debug_tab_names [ debug_tab_count ];

	extern const wchar_t* const debug_kind_names [ 4 ];

	struct flag_bit {

		const wchar_t* name;
		int32_t bit;

	};

	extern const flag_bit flag_bits [ 9 ];

}
