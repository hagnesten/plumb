#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr int32_t editor_system_limit = 64;

	constexpr uint64_t editor_merge_base = 0x5045000000000000ull;

	void default_system ( assets::kv3_tree& tree );

}