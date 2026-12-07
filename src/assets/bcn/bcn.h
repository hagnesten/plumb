#pragma once

#include "base/types/types.h"

namespace assets {

	extern const uint16_t bc7_partition_two [ 64 ];

	extern const uint8_t bc7_partition_three [ 64 ] [ 16 ];

	extern const uint8_t bc7_anchor_two [ 64 ];

	extern const uint8_t bc7_anchor_three_second [ 64 ];

	extern const uint8_t bc7_anchor_three_third [ 64 ];

	extern const uint8_t bc7_weights_two [ 4 ];

	extern const uint8_t bc7_weights_three [ 8 ];

	extern const uint8_t bc7_weights_four [ 16 ];

	struct bc7_mode {

		int32_t subsets;
		int32_t partition_bits;
		int32_t rotation_bits;
		int32_t selector_bits;
		int32_t color_bits;
		int32_t alpha_bits;
		int32_t endpoint_pbits;
		int32_t shared_pbits;
		int32_t index_bits;
		int32_t second_index_bits;

	};

	extern const bc7_mode bc7_modes [ 8 ];

	struct bit_reader {

		const uint8_t* data = nullptr;
		int32_t at = 0;

	};

	uint32_t read_bits ( bit_reader& reader, int32_t count );

	void decode_bc1_block ( const uint8_t* block, uint8_t* rgba, bool punch );

	void decode_bc3_alpha ( const uint8_t* block, uint8_t* rgba, int32_t channel );

	void decode_bc4_block ( const uint8_t* block, uint8_t* values, bool is_signed );

	void decode_bc7_block ( const uint8_t* block, uint8_t* rgba );

	int32_t bc7_subset_of ( int32_t subsets, int32_t partition, int32_t pixel );

	bool bc7_is_anchor ( int32_t subsets, int32_t partition, int32_t pixel );

	uint8_t bc7_interpolate ( int32_t a, int32_t b, int32_t weight );

}