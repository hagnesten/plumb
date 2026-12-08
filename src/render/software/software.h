#pragma once

#include "render/gpu/gpu.h"
#include "render/canvas/canvas.h"
#include "render/typeface/typeface.h"
#include "render/raster/raster.h"
#include "render/symbols/symbols.h"

namespace render {

	constexpr int32_t software_cache_room = 8192;

	constexpr float software_face_weights [ 4 ] = { 400.0f, 600.0f, 400.0f, 700.0f };

	struct software_role_spec {

		int32_t family;
		bool bold;
		float size;
		float tracking;

	};

	extern const software_role_spec software_role_specs [ static_cast < int32_t > ( font::COUNT ) ];

	extern const wchar_t* const software_regular_names [ 8 ];
	extern const wchar_t* const software_bold_names [ 10 ];
	extern const wchar_t* const software_mono_names [ 7 ];
	extern const wchar_t* const software_mono_bold_names [ 7 ];
	extern const wchar_t* const software_icon_names [ 3 ];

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
		base::list < uint8_t > brand;
		int32_t brand_edge = 0;

	};

	bool software_search ( const wchar_t* folder, const wchar_t* name, wchar_t* out, int32_t room, int32_t depth );

	raster_store& software_store_of ( void* state );

	void software_release_layout ( text_layout*& layout );

	bool find_font ( const wchar_t* const* names, int32_t count, wchar_t* out, int32_t room );

	void build_layout ( raster_store& store, const wchar_t* text, int32_t role, float max_width, bool wrap, text_entry& entry );

	const glyph_bitmap* cached_bitmap ( raster_store& store, int32_t face, uint16_t glyph, float pixel_size, float fraction );

	void draw_layout ( raster_store& store, pixel_target& target, const text_item& item );

}