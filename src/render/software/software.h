#pragma once

#include "render/gpu/gpu.h"
#include "render/canvas/canvas.h"
#include "render/typeface/typeface.h"
#include "render/raster/raster.h"
#include "render/symbols/symbols.h"

namespace render {

	struct layout_glyph {

		uint16_t index = 0;
		float x = 0.0f;
		float y = 0.0f;

	};

	struct text_layout {

		base::list < layout_glyph > glyphs;
		int32_t face = 0;
		float size = 0.0f;

	};

	struct role_font {

		int32_t face = 0;
		float size = 12.0f;
		float tracking = 0.0f;

	};

	struct cached_glyph {

		uint64_t key = 0;
		glyph_bitmap bitmap;

	};

	struct raster_store {

		typeface faces [ 5 ];
		bool present [ 5 ] = { };
		role_font roles [ static_cast < int32_t > ( font::COUNT ) ];
		base::list < cached_glyph > cache;
		int32_t cached = 0;
		base::list < float > chrome_pixels;
		base::list < float > scene_pixels;

	};

	bool find_font ( const wchar_t* const* names, int32_t count, wchar_t* out, int32_t room );

	void build_layout ( raster_store& store, const wchar_t* text, int32_t role, float max_width, bool wrap, text_entry& entry );

	const glyph_bitmap* cached_bitmap ( raster_store& store, int32_t face, uint16_t glyph, float pixel_size, float fraction );

	void draw_layout ( raster_store& store, pixel_target& target, const text_item& item );

}
