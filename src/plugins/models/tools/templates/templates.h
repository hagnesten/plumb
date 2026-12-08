#pragma once

#include "plugins/models/core/core.h"

namespace models {

	struct model_template {

		const wchar_t* kind;
		const wchar_t* first;
		const wchar_t* second;
		const wchar_t* about;

	};

	constexpr int32_t model_template_count = 6;

	extern const model_template model_templates [ model_template_count ];

	int32_t find_template_entry ( const assets::asset_archive& archive, const model_template& wanted );

}