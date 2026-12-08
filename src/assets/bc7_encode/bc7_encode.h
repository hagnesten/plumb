#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t bc7_encode_most_partitions = 4;

	struct bc7_encode_settings {

		int32_t partitions = 2;
		int32_t refine = 2;
		int32_t jitter = 0;
		bool partitioned = true;
		bool three_subsets = true;
		bool separate_alpha = true;

	};

	struct bc7_fit {

		int32_t mode = 0;
		int32_t partition = 0;
		int32_t rotation = 0;
		int32_t selector = 0;
		int32_t endpoints [ 6 ] [ 4 ] = { };
		int32_t pbits [ 6 ] = { };
		int32_t primary [ 16 ] = { };
		int32_t secondary [ 16 ] = { };
		uint32_t error = 0xFFFFFFFFu;

	};

	struct bc7_part {

		int32_t first = 0;
		int32_t last = 3;
		int32_t bits = 0;
		int32_t pbit_kind = 0;
		int32_t index_bits = 2;

	};

	struct bc7_bit_writer {

		uint8_t* data = nullptr;
		int32_t at = 0;

	};

	struct bc7_image_job {

		const uint8_t* rgba = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		int32_t blocks_x = 0;
		int32_t blocks_y = 0;
		const bc7_encode_settings* settings = nullptr;
		uint8_t* out = nullptr;
		long next_row = 0;

	};

	void write_bits ( bc7_bit_writer& writer, uint32_t value, int32_t count );

	int32_t bc7_expand ( int32_t value, int32_t bits, int32_t pbit );

	const uint8_t* bc7_weight_table ( int32_t bits );

	uint32_t bc7_fit_part ( const int32_t pixels [ 16 ] [ 4 ], const int32_t* members, int32_t count, const bc7_part& part, const float* low, const float* high, int32_t* end_a, int32_t* end_b, int32_t& pbit_a, int32_t& pbit_b, int32_t* indices );

	void bc7_principal_line ( const int32_t pixels [ 16 ] [ 4 ], const int32_t* members, int32_t count, int32_t first, int32_t last, float* low, float* high );

	void bc7_least_squares ( const int32_t pixels [ 16 ] [ 4 ], const int32_t* members, int32_t count, int32_t first, int32_t last, const int32_t* indices, int32_t index_bits, float* low, float* high );

	uint32_t bc7_line_residual ( const int32_t pixels [ 16 ] [ 4 ], const int32_t* members, int32_t count, int32_t channels );

	void bc7_best_partitions ( const int32_t pixels [ 16 ] [ 4 ], int32_t subsets, int32_t partitions, int32_t channels, int32_t wanted, int32_t* out, int32_t& found );

	bool bc7_try_mode ( const int32_t pixels [ 16 ] [ 4 ], int32_t mode, int32_t partition, int32_t rotation, int32_t selector, const bc7_encode_settings& settings, bc7_fit& out );

	bool bc7_solid_pair ( int32_t value, int32_t bits, int32_t pbit_a, int32_t pbit_b, int32_t weight, int32_t& end_a, int32_t& end_b );

	bool bc7_solid ( const int32_t* color, bc7_fit& out );

	void bc7_fix_anchors ( bc7_fit& fit );

	void bc7_pack ( const bc7_fit& fit, uint8_t* block );

	uint32_t bc7_block_error ( const uint8_t* rgba, const uint8_t* block );

	void encode_bc7_block ( const uint8_t* rgba, const bc7_encode_settings& settings, uint8_t* block );

	void bc7_encode_rows ( bc7_image_job& job );

	uint32_t bc7_encode_worker ( void* argument );

	void encode_bc7_image ( const uint8_t* rgba, int32_t width, int32_t height, const bc7_encode_settings& settings, base::list < uint8_t >& out );

}