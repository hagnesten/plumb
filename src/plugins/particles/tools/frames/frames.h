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
		APNG,

	};

	constexpr int32_t export_clip_scale = 2;

	void export_halve ( const uint8_t* bgra, int32_t width, int32_t height, base::list < uint8_t >& out );

}