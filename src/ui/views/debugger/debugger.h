#pragma once

#include "ui/core/app/app.h"

namespace ui {

	extern const wchar_t* const debug_tab_names [ 5 ];

	extern const wchar_t* const debug_kind_names [ 4 ];

	struct flag_bit {

		const wchar_t* name;
		int32_t bit;

	};

	extern const flag_bit flag_bits [ 9 ];

}
