#pragma once

#include "base/list/list.h"
#include "render/variation/variation.h"

namespace render {

	struct outline_point {

		float x = 0.0f;
		float y = 0.0f;
		bool on = true;

	};

	struct outline {

		base::list < outline_point > points;
		base::list < int32_t > ends;

	};

	struct glyph_bitmap {

		int32_t width = 0;
		int32_t height = 0;
		int32_t left = 0;
		int32_t top = 0;
		base::list < uint8_t > alpha;

	};

	struct kern_pair {

		uint32_t key = 0;
		int16_t value = 0;

	};

	class typeface {

	public:

		bool load ( const wchar_t* path );

		bool loaded ( ) const;

		uint16_t glyph_index ( uint32_t code ) const;

		float advance ( uint16_t glyph ) const;

		float kerning ( uint16_t left, uint16_t right ) const;

		bool glyph_outline ( uint16_t glyph, outline& out ) const;

		bool set_weight ( float weight );

		bool variable ( ) const;

		float units = 2048.0f;
		float ascent = 0.0f;
		float descent = 0.0f;
		float gap = 0.0f;
		float cap = 0.0f;

	private:

		uint16_t u16 ( uint64_t at ) const;

		int16_t s16 ( uint64_t at ) const;

		uint32_t u32 ( uint64_t at ) const;

		uint64_t table ( const char* tag ) const;

		bool glyph_range ( uint16_t glyph, uint64_t& start, uint64_t& end ) const;

		bool append_outline ( uint16_t glyph, float a, float b, float c, float d, float dx, float dy, outline& out, int32_t depth ) const;

		int32_t glyph_points ( uint16_t glyph ) const;

		float base_advance ( uint16_t glyph ) const;

		variation_source varied ( ) const;

		uint64_t fvar = 0;
		uint64_t avar = 0;
		uint64_t gvar = 0;
		variation_source variation;
		base::list < float > varied_advances;

		base::list < uint8_t > bytes;
		uint64_t glyf = 0;
		uint64_t loca = 0;
		uint64_t hmtx = 0;
		uint64_t map = 0;
		uint16_t map_format = 0;
		uint16_t glyphs = 0;
		uint16_t metric_count = 0;
		int16_t index_format = 0;
		base::list < kern_pair > kerns;

	};

	struct typeface_accumulator {

		base::list < float > cells;
		int32_t width = 0;
		int32_t height = 0;

		void line ( float x0, float y0, float x1, float y1 );

		void curve ( float x0, float y0, float cx, float cy, float x1, float y1 );

	};

	void rasterize ( const outline& shape, float scale, float shift_x, glyph_bitmap& out );

}