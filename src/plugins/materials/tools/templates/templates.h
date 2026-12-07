#pragma once

#include "plugins/materials/core/core.h"

namespace materials {

	constexpr int32_t template_setting_limit = 6;

	constexpr int32_t material_template_count = 6;

	struct template_setting {

		const wchar_t* name;
		const wchar_t* value;

	};

	struct material_template {

		const wchar_t* key;
		const wchar_t* title;
		const wchar_t* help;
		const wchar_t* base;
		uint32_t icon;
		template_setting settings [ template_setting_limit ];

	};

	extern const material_template material_templates [ material_template_count ];

	int32_t find_template ( const wchar_t* key );

}