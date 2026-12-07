#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr float editor_thumb_size = 64.0f;

	constexpr int32_t editor_thumb_limit = 128;

	constexpr int32_t editor_texture_rows_shown = 10;

	constexpr int32_t editor_texture_row_limit = 400;

	bool editor_texture_field ( const assets::kv3_item& node );

}