#pragma once

#include "ui/core/app/app.h"

namespace ui {

	struct menu_spec {

		const wchar_t* title;
		command items [ 25 ];
		int32_t count;

	};

	extern const menu_spec menus [ ];

	extern const menu_spec code_menu;

	bool menu_seen_item ( const menu_spec& spec, int32_t before );

	constexpr int32_t menu_count = 10;

	constexpr float menu_text_inset = 28.0f;

	constexpr float menu_right_inset = 22.0f;

	constexpr float menu_keys_gap = 40.0f;

	extern float menu_x [ menu_count ];

	extern float menu_w [ menu_count ];

}