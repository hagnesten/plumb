#pragma once

#include "base/types/types.h"

namespace assets {

	extern const int32_t etc_modifiers [ 8 ] [ 4 ];

	extern const int32_t etc_distances [ 8 ];

	extern const int32_t eac_modifiers [ 16 ] [ 8 ];

	uint64_t read_big64 ( const uint8_t* data );

	uint32_t take_bits ( uint64_t value, int32_t high, int32_t low );

	uint8_t clamp_byte ( int32_t value );

	void decode_etc2_block ( const uint8_t* block, uint8_t* rgba, bool punch );

	void decode_eac_block ( const uint8_t* block, uint8_t* rgba, int32_t channel, bool eleven );

}