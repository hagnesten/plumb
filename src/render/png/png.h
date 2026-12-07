#pragma once

#include "base/list/list.h"

namespace render {

	void encode_png ( const uint8_t* bgra, int32_t width, int32_t height, base::list < uint8_t >& out );

	bool write_png ( const wchar_t* path, const uint8_t* bgra, int32_t width, int32_t height );

	uint32_t png_crc ( const uint8_t* data, size_t size, uint32_t crc );

}