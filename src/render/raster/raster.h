#pragma once

#include "render/commands/commands.h"
#include "render/typeface/typeface.h"

namespace render {

	struct pixel_target {

		float* pixels = nullptr;
		int32_t width = 0;
		int32_t height = 0;

	};

	void raster_clear ( pixel_target& target, color fill );

	void raster_quad ( pixel_target& target, const quad& shape );

	void raster_mask ( pixel_target& target, const glyph_bitmap& mask, int32_t x, int32_t y, color tint, const float* clip );

	void raster_bgra ( const pixel_target& target, uint8_t* out, int32_t stride, int32_t width, int32_t height, color underlay, bool straight );

}
