#pragma once

#include "base/types/types.h"

namespace assets {

	constexpr int32_t bc6h_segment_limit = 24;

	struct bc6h_segment {

		uint8_t field;
		uint8_t first;
		uint8_t last;

	};

	struct bc6h_mode {

		uint32_t code;
		int32_t regions;
		bool transformed;
		int32_t endpoint_bits;
		int32_t delta_bits [ 3 ];
		int32_t segment_count;
		bc6h_segment segments [ bc6h_segment_limit ];

	};

	extern const bc6h_mode bc6h_modes [ 14 ];

	int32_t bc6h_sign_extend ( int32_t value, int32_t bits );

	int32_t bc6h_unquantize ( int32_t value, int32_t bits, bool is_signed );

	float bc6h_finish ( int32_t value, bool is_signed );

	void decode_bc6h_block ( const uint8_t* block, float* rgba, bool is_signed );

}