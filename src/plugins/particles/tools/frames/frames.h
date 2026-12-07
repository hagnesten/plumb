#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr int32_t export_width = 640;

	constexpr int32_t export_height = 360;

	constexpr int32_t export_fps = 30;

	constexpr int32_t export_frame_limit = 900;

	enum class export_kind : int32_t {

		PNG,
		MP4,

	};

}