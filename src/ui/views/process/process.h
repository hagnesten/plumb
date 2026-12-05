#pragma once

#include "ui/core/app/app.h"

namespace ui {

	struct process_column {

		const wchar_t* title;
		float width;
		bool mono;

	};

	struct process_layout {

		int32_t count;
		process_column columns [ 8 ];

	};

	extern const wchar_t* const process_tab_names [ 7 ];

	extern const process_layout process_layouts [ 7 ];

	constexpr int32_t process_icon_slots = 512;

	constexpr int32_t process_icon_edge = 32;

	constexpr int32_t process_icons_per_frame = 6;

	constexpr int32_t process_cells = 8;

	bool text_has ( const wchar_t* text, const wchar_t* needle );

}
