#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace loader {

	struct picture {

		int32_t width = 0;
		int32_t height = 0;
		base::list < uint8_t > bgra;

	};

	bool is_png ( const uint8_t* data, uint64_t size );

	bool decode_png ( const uint8_t* data, uint64_t size, picture& out );

	bool decode_dib ( const uint8_t* data, uint64_t size, bool icon, picture& out );

	bool decode_icon_image ( const uint8_t* data, uint64_t size, picture& out );

	bool decode_icon_file ( const uint8_t* data, uint64_t size, int32_t want, picture& out );

	void premultiply ( picture& image );

	void scale_square ( const picture& source, int32_t edge, picture& out );

	uint32_t png_paeth ( int32_t a, int32_t b, int32_t c );

}