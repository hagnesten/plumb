#pragma once

#include "render/commands/commands.h"
#include "render/typeface/typeface.h"

namespace render {

	constexpr float raster_text_contrast = 1.35f;

	struct pixel_target {

		float* pixels = nullptr;
		int32_t width = 0;
		int32_t height = 0;

	};

	float raster_clampf ( float value, float low, float high );

	float raster_rounded_box ( float px, float py, float hx, float hy, float radius );

	float raster_gaussian ( float x, float sigma );

	float raster_erf_approx ( float x );

	float raster_shadow_x ( float x, float y, float sigma, float corner, float hx, float hy );

	float raster_rounded_box_shadow ( float px, float py, float hx, float hy, float sigma, float corner );

	float raster_polygon_distance ( float px, float py, const float* vx, const float* vy );

	void raster_blend ( float* p, float r, float g, float b, float a );

	void raster_clear ( pixel_target& target, color fill );

	void raster_quad ( pixel_target& target, const quad& shape );

	void raster_image ( pixel_target& target, const quad& shape, const uint8_t* bgra, int32_t width, int32_t height );

	void raster_mask ( pixel_target& target, const glyph_bitmap& mask, int32_t x, int32_t y, color tint, const float* clip );

	void raster_bgra ( const pixel_target& target, uint8_t* out, int32_t stride, int32_t width, int32_t height, color underlay, bool straight );

}