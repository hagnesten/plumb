#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	uint32_t pack_565 ( float r, float g, float b );

	void unpack_565 ( uint32_t color, int32_t* rgb );

	uint32_t bc1_fit ( const int32_t pixels [ 16 ] [ 4 ], const float* low, const float* high, uint32_t& c0, uint32_t& c1, int32_t* indices );

	void encode_bc1_block ( const uint8_t* rgba, uint8_t* block );

	void encode_bc4_block ( const uint8_t* values, uint8_t* block );

	void encode_bc3_block ( const uint8_t* rgba, uint8_t* block );

	void encode_dxt_image ( const uint8_t* rgba, int32_t width, int32_t height, bool alpha, base::list < uint8_t >& out );

}