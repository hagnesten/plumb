#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr int64_t presets_file_room = 8ll * 1024 * 1024;

	constexpr int32_t presets_limit = 64;

	int32_t presets_list ( assets::kv3_tree& tree );

	int32_t presets_entry ( const assets::kv3_tree& tree, int32_t index );

}