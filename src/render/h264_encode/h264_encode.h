#pragma once

#include "render/h264/h264.h"

namespace render {

	struct h264_motion {

		int32_t x = 0;
		int32_t y = 0;

	};

	struct h264_neighbour {

		bool available = false;
		int32_t reference = -1;
		h264_motion motion;

	};

	struct h264_block {

		uint8_t source [ 256 ];
		uint8_t source_chroma [ 2 ] [ 64 ];
		uint8_t predicted [ 256 ];
		uint8_t predicted_chroma [ 2 ] [ 64 ];
		uint8_t rebuilt [ 256 ];
		uint8_t rebuilt_chroma [ 2 ] [ 64 ];
		int32_t luma [ 16 ] [ 16 ];
		int32_t luma_dc [ 16 ];
		int32_t chroma_dc [ 2 ] [ 4 ];
		int32_t chroma_ac [ 2 ] [ 4 ] [ 16 ];
		int32_t luma_pattern = 0;
		int32_t chroma_pattern = 0;
		int32_t luma_mode = 0;
		int32_t chroma_mode = 0;
		bool intra = true;
		h264_motion motion;

	};

	struct h264_encoder {

		int32_t columns = 0;
		int32_t rows = 0;
		int32_t qp = 22;
		int32_t key_interval = 60;
		int32_t frames = 0;
		int32_t frame_num = 0;
		int32_t idr_count = 0;
		int32_t frame_num_bits = 8;
		int32_t lambda = 1;
		base::list < uint8_t > picture_luma;
		base::list < uint8_t > picture_blue;
		base::list < uint8_t > picture_red;
		base::list < uint8_t > reference_luma;
		base::list < uint8_t > reference_blue;
		base::list < uint8_t > reference_red;
		base::list < uint8_t > intra_map;
		base::list < h264_motion > motion_map;
		base::list < uint8_t > luma_counts;
		base::list < uint8_t > blue_counts;
		base::list < uint8_t > red_counts;

	};

	constexpr int32_t h264_default_qp = 22;

	constexpr int32_t h264_key_interval = 60;

	constexpr int32_t h264_search_range = 64;

	void h264_encoder_begin ( h264_encoder& encoder, int32_t padded_width, int32_t padded_height );

	void h264_parameter_sets ( const h264_encoder& encoder, int32_t width, int32_t height, base::list < uint8_t >& sps, base::list < uint8_t >& pps );

	int32_t h264_lambda ( int32_t qp );

	bool h264_encode_frame ( h264_encoder& encoder, const uint8_t* luma, const uint8_t* blue, const uint8_t* red, base::list < uint8_t >& nal );

	void h264_load_block ( const h264_encoder& encoder, const uint8_t* luma, const uint8_t* blue, const uint8_t* red, int32_t mbx, int32_t mby, h264_block& block );

	bool h264_luma_mode_allowed ( int32_t mbx, int32_t mby, int32_t mode );

	bool h264_chroma_mode_allowed ( int32_t mbx, int32_t mby, int32_t mode );

	void h264_intra_luma ( const uint8_t* plane, int32_t stride, int32_t mbx, int32_t mby, int32_t mode, uint8_t* out );

	void h264_intra_chroma ( const uint8_t* plane, int32_t stride, int32_t mbx, int32_t mby, int32_t mode, uint8_t* out );

	void h264_fetch_luma ( const h264_encoder& encoder, int32_t mbx, int32_t mby, int32_t dx, int32_t dy, uint8_t* out );

	void h264_predict_inter ( const h264_encoder& encoder, int32_t mbx, int32_t mby, h264_motion motion, h264_block& block );

	h264_neighbour h264_motion_neighbour ( const h264_encoder& encoder, int32_t mbx, int32_t mby );

	h264_motion h264_predict_motion ( const h264_encoder& encoder, int32_t mbx, int32_t mby );

	h264_motion h264_skip_motion ( const h264_encoder& encoder, int32_t mbx, int32_t mby );

	int32_t h264_sad_16x16 ( const uint8_t* a, const uint8_t* b );

	int32_t h264_satd_16x16 ( const uint8_t* source, const uint8_t* predicted );

	h264_motion h264_search_motion ( const h264_encoder& encoder, int32_t mbx, int32_t mby, const h264_block& block, h264_motion predicted, h264_motion skip );

	int32_t h264_choose_intra ( const h264_encoder& encoder, int32_t mbx, int32_t mby, h264_block& block );

	int32_t h264_decimate_score ( const int32_t* levels, int32_t first );

	void h264_code_luma_intra ( const h264_encoder& encoder, h264_block& block );

	void h264_code_luma_inter ( const h264_encoder& encoder, h264_block& block );

	void h264_code_chroma ( const h264_encoder& encoder, h264_block& block );

	int32_t h264_count_context ( const uint8_t* counts, int32_t stride, int32_t x, int32_t y );

	void h264_write_macroblock ( h264_encoder& encoder, bit_writer& out, const h264_block& block, int32_t mbx, int32_t mby, bool predicted_slice );

	void h264_store_block ( h264_encoder& encoder, const h264_block& block, int32_t mbx, int32_t mby );

	void h264_clear_counts ( h264_encoder& encoder, int32_t mbx, int32_t mby );

}