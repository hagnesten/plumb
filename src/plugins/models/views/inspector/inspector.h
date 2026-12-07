#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr float inspector_width = 320.0f;

	constexpr float outliner_width = 260.0f;

	constexpr int32_t inspector_row_limit = 400;

	void kv3_value_text ( const assets::kv3_tree& tree, int32_t item, base::writer& out );

}