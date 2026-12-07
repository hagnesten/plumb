#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr int32_t editor_system_limit = 64;

	constexpr uint64_t editor_merge_base = 0x5045000000000000ull;

	constexpr int32_t editor_frame_samples = 20;

	constexpr float editor_frame_spacing = 0.1f;

	constexpr double editor_frame_sigma = 1.5;

	constexpr float editor_frame_least = 8.0f;

	void default_system ( assets::kv3_tree& tree );

}