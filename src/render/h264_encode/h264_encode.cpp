#include "render/h264_encode/h264_encode.h"
#include "base/utility/utility.h"

void render::h264_encoder_begin ( h264_encoder& encoder, int32_t padded_width, int32_t padded_height ) {

	size_t luma_size = static_cast < size_t > ( padded_width ) * static_cast < size_t > ( padded_height );
	size_t blocks = static_cast < size_t > ( padded_width / 16 ) * static_cast < size_t > ( padded_height / 16 );

	encoder.columns = padded_width / 16;
	encoder.rows = padded_height / 16;
	encoder.frames = 0;
	encoder.frame_num = 0;
	encoder.idr_count = 0;
	encoder.picture_luma.fill ( luma_size, 0 );
	encoder.picture_blue.fill ( luma_size / 4, 0 );
	encoder.picture_red.fill ( luma_size / 4, 0 );
	encoder.reference_luma.fill ( luma_size, 0 );
	encoder.reference_blue.fill ( luma_size / 4, 0 );
	encoder.reference_red.fill ( luma_size / 4, 0 );
	encoder.intra_map.fill ( blocks, 1 );
	encoder.motion_map.fill ( blocks, h264_motion ( ) );
	encoder.luma_counts.fill ( blocks * 16, 0 );
	encoder.blue_counts.fill ( blocks * 4, 0 );
	encoder.red_counts.fill ( blocks * 4, 0 );

}

void render::h264_parameter_sets ( const h264_encoder& encoder, int32_t width, int32_t height, base::list < uint8_t >& sps, base::list < uint8_t >& pps ) {

	int32_t padded_width = encoder.columns * 16;
	int32_t padded_height = encoder.rows * 16;
	bit_writer sequence;

	bits_put ( sequence, 66, 8 );
	bits_put ( sequence, 0xC0, 8 );
	bits_put ( sequence, 51, 8 );
	bits_ue ( sequence, 0 );
	bits_ue ( sequence, static_cast < uint32_t > ( encoder.frame_num_bits - 4 ) );
	bits_ue ( sequence, 2 );
	bits_ue ( sequence, 1 );
	bits_put ( sequence, 0, 1 );
	bits_ue ( sequence, static_cast < uint32_t > ( encoder.columns - 1 ) );
	bits_ue ( sequence, static_cast < uint32_t > ( encoder.rows - 1 ) );
	bits_put ( sequence, 1, 1 );
	bits_put ( sequence, 1, 1 );

	bool cropped = padded_width != width || padded_height != height;

	bits_put ( sequence, cropped ? 1 : 0, 1 );

	if ( cropped ) {

		bits_ue ( sequence, 0 );
		bits_ue ( sequence, static_cast < uint32_t > ( ( padded_width - width ) / 2 ) );
		bits_ue ( sequence, 0 );
		bits_ue ( sequence, static_cast < uint32_t > ( ( padded_height - height ) / 2 ) );

	}

	bits_put ( sequence, 0, 1 );
	bits_trailing ( sequence );
	nal_escape ( sequence.bytes, 0x67, sps );

	bit_writer picture;

	bits_ue ( picture, 0 );
	bits_ue ( picture, 0 );
	bits_put ( picture, 0, 1 );
	bits_put ( picture, 0, 1 );
	bits_ue ( picture, 0 );
	bits_ue ( picture, 0 );
	bits_ue ( picture, 0 );
	bits_put ( picture, 0, 1 );
	bits_put ( picture, 0, 2 );
	bits_se ( picture, 0 );
	bits_se ( picture, 0 );
	bits_se ( picture, 0 );
	bits_put ( picture, 1, 1 );
	bits_put ( picture, 0, 1 );
	bits_put ( picture, 0, 1 );
	bits_trailing ( picture );
	nal_escape ( picture.bytes, 0x68, pps );

}

int32_t render::h264_lambda ( int32_t qp ) {

	int32_t value = 256;

	for ( int32_t q = 12; q < qp; q++ )
		value = value * 287 >> 8;

	return base::max ( 1, ( value + 128 ) >> 8 );

}

void render::h264_load_block ( const h264_encoder& encoder, const uint8_t* luma, const uint8_t* blue, const uint8_t* red, int32_t mbx, int32_t mby, h264_block& block ) {

	size_t stride = static_cast < size_t > ( encoder.columns ) * 16;
	size_t half = stride / 2;

	for ( int32_t y = 0; y < 16; y++ )
		for ( int32_t x = 0; x < 16; x++ )
			block.source [ y * 16 + x ] = luma [ static_cast < size_t > ( mby * 16 + y ) * stride + static_cast < size_t > ( mbx * 16 + x ) ];

	for ( int32_t c = 0; c < 2; c++ ) {

		const uint8_t* plane = c ? red : blue;

		for ( int32_t y = 0; y < 8; y++ )
			for ( int32_t x = 0; x < 8; x++ )
				block.source_chroma [ c ] [ y * 8 + x ] = plane [ static_cast < size_t > ( mby * 8 + y ) * half + static_cast < size_t > ( mbx * 8 + x ) ];

	}

}

bool render::h264_luma_mode_allowed ( int32_t mbx, int32_t mby, int32_t mode ) {

	if ( mode == 0 )
		return mby > 0;

	if ( mode == 1 )
		return mbx > 0;

	if ( mode == 3 )
		return mbx > 0 && mby > 0;

	return true;

}

bool render::h264_chroma_mode_allowed ( int32_t mbx, int32_t mby, int32_t mode ) {

	if ( mode == 1 )
		return mbx > 0;

	if ( mode == 2 )
		return mby > 0;

	if ( mode == 3 )
		return mbx > 0 && mby > 0;

	return true;

}

void render::h264_intra_luma ( const uint8_t* plane, int32_t stride, int32_t mbx, int32_t mby, int32_t mode, uint8_t* out ) {

	const uint8_t* origin = plane + static_cast < size_t > ( mby * 16 ) * static_cast < size_t > ( stride ) + static_cast < size_t > ( mbx * 16 );

	auto above = [ & ] ( int32_t x ) {

		return static_cast < int32_t > ( origin [ x - stride ] );

	};

	auto beside = [ & ] ( int32_t y ) {

		return static_cast < int32_t > ( origin [ y * stride - 1 ] );

	};

	if ( mode == 0 ) {

		for ( int32_t y = 0; y < 16; y++ )
			for ( int32_t x = 0; x < 16; x++ )
				out [ y * 16 + x ] = static_cast < uint8_t > ( above ( x ) );

		return;

	}

	if ( mode == 1 ) {

		for ( int32_t y = 0; y < 16; y++ )
			for ( int32_t x = 0; x < 16; x++ )
				out [ y * 16 + x ] = static_cast < uint8_t > ( beside ( y ) );

		return;

	}

	if ( mode == 2 ) {

		int32_t top = 0;
		int32_t left = 0;
		int32_t value = 128;

		for ( int32_t i = 0; i < 16; i++ ) {

			top += mby > 0 ? above ( i ) : 0;
			left += mbx > 0 ? beside ( i ) : 0;

		}

		if ( mbx > 0 && mby > 0 )
			value = ( top + left + 16 ) >> 5;
		else if ( mbx > 0 )
			value = ( left + 8 ) >> 4;
		else if ( mby > 0 )
			value = ( top + 8 ) >> 4;

		for ( int32_t i = 0; i < 256; i++ )
			out [ i ] = static_cast < uint8_t > ( value );

		return;

	}

	int32_t horizontal = 0;
	int32_t vertical = 0;

	for ( int32_t i = 0; i < 8; i++ ) {

		horizontal += ( i + 1 ) * ( above ( 8 + i ) - above ( 6 - i ) );
		vertical += ( i + 1 ) * ( beside ( 8 + i ) - beside ( 6 - i ) );

	}

	int32_t a = 16 * ( beside ( 15 ) + above ( 15 ) );
	int32_t b = ( 5 * horizontal + 32 ) >> 6;
	int32_t c = ( 5 * vertical + 32 ) >> 6;

	for ( int32_t y = 0; y < 16; y++ )
		for ( int32_t x = 0; x < 16; x++ )
			out [ y * 16 + x ] = static_cast < uint8_t > ( base::clamp ( ( a + b * ( x - 7 ) + c * ( y - 7 ) + 16 ) >> 5, 0, 255 ) );

}

void render::h264_intra_chroma ( const uint8_t* plane, int32_t stride, int32_t mbx, int32_t mby, int32_t mode, uint8_t* out ) {

	const uint8_t* origin = plane + static_cast < size_t > ( mby * 8 ) * static_cast < size_t > ( stride ) + static_cast < size_t > ( mbx * 8 );
	bool has_top = mby > 0;
	bool has_left = mbx > 0;

	auto above = [ & ] ( int32_t x ) {

		return static_cast < int32_t > ( origin [ x - stride ] );

	};

	auto beside = [ & ] ( int32_t y ) {

		return static_cast < int32_t > ( origin [ y * stride - 1 ] );

	};

	if ( mode == 0 ) {

		for ( int32_t part = 0; part < 4; part++ ) {

			int32_t px = ( part & 1 ) * 4;
			int32_t py = ( part >> 1 ) * 4;
			int32_t top = 0;
			int32_t left = 0;
			int32_t value = 128;

			for ( int32_t i = 0; i < 4; i++ ) {

				top += has_top ? above ( px + i ) : 0;
				left += has_left ? beside ( py + i ) : 0;

			}

			if ( part == 0 || part == 3 ) {

				if ( has_top && has_left )
					value = ( top + left + 4 ) >> 3;
				else if ( has_left )
					value = ( left + 2 ) >> 2;
				else if ( has_top )
					value = ( top + 2 ) >> 2;

			} else if ( part == 1 ) {

				if ( has_top )
					value = ( top + 2 ) >> 2;
				else if ( has_left )
					value = ( left + 2 ) >> 2;

			} else {

				if ( has_left )
					value = ( left + 2 ) >> 2;
				else if ( has_top )
					value = ( top + 2 ) >> 2;

			}

			for ( int32_t y = 0; y < 4; y++ )
				for ( int32_t x = 0; x < 4; x++ )
					out [ ( py + y ) * 8 + px + x ] = static_cast < uint8_t > ( value );

		}

		return;

	}

	if ( mode == 1 ) {

		for ( int32_t y = 0; y < 8; y++ )
			for ( int32_t x = 0; x < 8; x++ )
				out [ y * 8 + x ] = static_cast < uint8_t > ( beside ( y ) );

		return;

	}

	if ( mode == 2 ) {

		for ( int32_t y = 0; y < 8; y++ )
			for ( int32_t x = 0; x < 8; x++ )
				out [ y * 8 + x ] = static_cast < uint8_t > ( above ( x ) );

		return;

	}

	int32_t horizontal = 0;
	int32_t vertical = 0;

	for ( int32_t i = 0; i < 4; i++ ) {

		horizontal += ( i + 1 ) * ( above ( 4 + i ) - above ( 2 - i ) );
		vertical += ( i + 1 ) * ( beside ( 4 + i ) - beside ( 2 - i ) );

	}

	int32_t a = 16 * ( beside ( 7 ) + above ( 7 ) );
	int32_t b = ( 34 * horizontal + 32 ) >> 6;
	int32_t c = ( 34 * vertical + 32 ) >> 6;

	for ( int32_t y = 0; y < 8; y++ )
		for ( int32_t x = 0; x < 8; x++ )
			out [ y * 8 + x ] = static_cast < uint8_t > ( base::clamp ( ( a + b * ( x - 3 ) + c * ( y - 3 ) + 16 ) >> 5, 0, 255 ) );

}

void render::h264_fetch_luma ( const h264_encoder& encoder, int32_t mbx, int32_t mby, int32_t dx, int32_t dy, uint8_t* out ) {

	int32_t width = encoder.columns * 16;
	int32_t height = encoder.rows * 16;
	int32_t left = mbx * 16 + dx;
	int32_t top = mby * 16 + dy;
	const uint8_t* plane = encoder.reference_luma.data ( );

	if ( left >= 0 && top >= 0 && left + 16 <= width && top + 16 <= height ) {

		for ( int32_t y = 0; y < 16; y++ ) {

			const uint8_t* row = plane + static_cast < size_t > ( top + y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( left );

			for ( int32_t x = 0; x < 16; x++ )
				out [ y * 16 + x ] = row [ x ];

		}

		return;

	}

	for ( int32_t y = 0; y < 16; y++ ) {

		int32_t row = base::clamp ( top + y, 0, height - 1 );

		for ( int32_t x = 0; x < 16; x++ )
			out [ y * 16 + x ] = plane [ static_cast < size_t > ( row ) * static_cast < size_t > ( width ) + static_cast < size_t > ( base::clamp ( left + x, 0, width - 1 ) ) ];

	}

}

void render::h264_predict_inter ( const h264_encoder& encoder, int32_t mbx, int32_t mby, h264_motion motion, h264_block& block ) {

	h264_fetch_luma ( encoder, mbx, mby, motion.x >> 2, motion.y >> 2, block.predicted );

	int32_t width = encoder.columns * 8;
	int32_t height = encoder.rows * 8;
	int32_t fraction_x = motion.x & 7;
	int32_t fraction_y = motion.y & 7;
	int32_t base_x = mbx * 8 + ( motion.x >> 3 );
	int32_t base_y = mby * 8 + ( motion.y >> 3 );

	for ( int32_t c = 0; c < 2; c++ ) {

		const uint8_t* plane = c ? encoder.reference_red.data ( ) : encoder.reference_blue.data ( );

		for ( int32_t y = 0; y < 8; y++ ) {

			size_t row0 = static_cast < size_t > ( base::clamp ( base_y + y, 0, height - 1 ) ) * static_cast < size_t > ( width );
			size_t row1 = static_cast < size_t > ( base::clamp ( base_y + y + 1, 0, height - 1 ) ) * static_cast < size_t > ( width );

			for ( int32_t x = 0; x < 8; x++ ) {

				size_t column0 = static_cast < size_t > ( base::clamp ( base_x + x, 0, width - 1 ) );
				size_t column1 = static_cast < size_t > ( base::clamp ( base_x + x + 1, 0, width - 1 ) );
				int32_t a = plane [ row0 + column0 ];
				int32_t b = plane [ row0 + column1 ];
				int32_t d = plane [ row1 + column0 ];
				int32_t e = plane [ row1 + column1 ];
				int32_t value = ( ( 8 - fraction_x ) * ( 8 - fraction_y ) * a + fraction_x * ( 8 - fraction_y ) * b + ( 8 - fraction_x ) * fraction_y * d + fraction_x * fraction_y * e + 32 ) >> 6;

				block.predicted_chroma [ c ] [ y * 8 + x ] = static_cast < uint8_t > ( value );

			}

		}

	}

}

render::h264_neighbour render::h264_motion_neighbour ( const h264_encoder& encoder, int32_t mbx, int32_t mby ) {

	h264_neighbour result;

	if ( mbx < 0 || mby < 0 || mbx >= encoder.columns || mby >= encoder.rows )
		return result;

	size_t at = static_cast < size_t > ( mby ) * static_cast < size_t > ( encoder.columns ) + static_cast < size_t > ( mbx );

	result.available = true;

	if ( !encoder.intra_map [ at ] ) {

		result.reference = 0;
		result.motion = encoder.motion_map [ at ];

	}

	return result;

}

render::h264_motion render::h264_predict_motion ( const h264_encoder& encoder, int32_t mbx, int32_t mby ) {

	h264_neighbour a = h264_motion_neighbour ( encoder, mbx - 1, mby );
	h264_neighbour b = h264_motion_neighbour ( encoder, mbx, mby - 1 );
	h264_neighbour c = h264_motion_neighbour ( encoder, mbx + 1, mby - 1 );

	if ( !c.available )
		c = h264_motion_neighbour ( encoder, mbx - 1, mby - 1 );

	if ( !b.available && !c.available && a.available ) {

		b = a;
		c = a;

	}

	int32_t matches = ( a.reference == 0 ? 1 : 0 ) + ( b.reference == 0 ? 1 : 0 ) + ( c.reference == 0 ? 1 : 0 );

	if ( matches == 1 )
		return a.reference == 0 ? a.motion : ( b.reference == 0 ? b.motion : c.motion );

	auto median = [ ] ( int32_t x, int32_t y, int32_t z ) {

		return x + y + z - base::min ( x, base::min ( y, z ) ) - base::max ( x, base::max ( y, z ) );

	};

	h264_motion result;

	result.x = median ( a.motion.x, b.motion.x, c.motion.x );
	result.y = median ( a.motion.y, b.motion.y, c.motion.y );

	return result;

}

render::h264_motion render::h264_skip_motion ( const h264_encoder& encoder, int32_t mbx, int32_t mby ) {

	h264_neighbour a = h264_motion_neighbour ( encoder, mbx - 1, mby );
	h264_neighbour b = h264_motion_neighbour ( encoder, mbx, mby - 1 );

	if ( !a.available || !b.available )
		return h264_motion ( );

	if ( a.reference == 0 && a.motion.x == 0 && a.motion.y == 0 )
		return h264_motion ( );

	if ( b.reference == 0 && b.motion.x == 0 && b.motion.y == 0 )
		return h264_motion ( );

	return h264_predict_motion ( encoder, mbx, mby );

}

int32_t render::h264_sad_16x16 ( const uint8_t* a, const uint8_t* b ) {

	int32_t sum = 0;

	for ( int32_t i = 0; i < 256; i++ ) {

		int32_t difference = static_cast < int32_t > ( a [ i ] ) - static_cast < int32_t > ( b [ i ] );

		sum += difference < 0 ? -difference : difference;

	}

	return sum;

}

int32_t render::h264_satd_16x16 ( const uint8_t* source, const uint8_t* predicted ) {

	int32_t sum = 0;

	for ( int32_t y = 0; y < 16; y += 4 )
		for ( int32_t x = 0; x < 16; x += 4 )
			sum += h264_satd_4x4 ( source + y * 16 + x, 16, predicted + y * 16 + x, 16 );

	return sum;

}

render::h264_motion render::h264_search_motion ( const h264_encoder& encoder, int32_t mbx, int32_t mby, const h264_block& block, h264_motion predicted, h264_motion skip ) {

	uint8_t candidate [ 256 ];
	int32_t low_x = base::max ( -mbx * 16 - 16, -h264_search_range );
	int32_t high_x = base::min ( encoder.columns * 16 - mbx * 16, h264_search_range );
	int32_t low_y = base::max ( -mby * 16 - 16, -h264_search_range );
	int32_t high_y = base::min ( encoder.rows * 16 - mby * 16, h264_search_range );

	auto cost = [ & ] ( int32_t dx, int32_t dy ) {

		h264_fetch_luma ( encoder, mbx, mby, dx, dy, candidate );

		return h264_sad_16x16 ( block.source, candidate ) + encoder.lambda * ( bits_se_size ( dx * 4 - predicted.x ) + bits_se_size ( dy * 4 - predicted.y ) );

	};

	auto inside = [ & ] ( int32_t dx, int32_t dy ) {

		return dx >= low_x && dx <= high_x && dy >= low_y && dy <= high_y;

	};

	int32_t best_x = 0;
	int32_t best_y = 0;
	int32_t best = cost ( 0, 0 );
	h264_motion starts [ 5 ] = { predicted, skip, h264_motion ( ), h264_motion ( ), h264_motion ( ) };
	size_t here = static_cast < size_t > ( mby ) * static_cast < size_t > ( encoder.columns ) + static_cast < size_t > ( mbx );

	starts [ 2 ] = encoder.motion_map [ here ];

	if ( mbx + 1 < encoder.columns )
		starts [ 3 ] = encoder.motion_map [ here + 1 ];

	if ( mby + 1 < encoder.rows )
		starts [ 4 ] = encoder.motion_map [ here + static_cast < size_t > ( encoder.columns ) ];

	for ( const h264_motion& start : starts ) {

		int32_t dx = start.x >> 2;
		int32_t dy = start.y >> 2;

		if ( ( dx == best_x && dy == best_y ) || !inside ( dx, dy ) )
			continue;

		int32_t value = cost ( dx, dy );

		if ( value < best ) {

			best = value;
			best_x = dx;
			best_y = dy;

		}

	}

	for ( int32_t step = 8; step >= 1; step >>= 1 ) {

		for ( int32_t round = 0; round < 16; round++ ) {

			const int32_t offsets [ 4 ] [ 2 ] = { { step, 0 }, { -step, 0 }, { 0, step }, { 0, -step } };
			int32_t centre_x = best_x;
			int32_t centre_y = best_y;

			for ( const int32_t* offset : offsets ) {

				int32_t dx = centre_x + offset [ 0 ];
				int32_t dy = centre_y + offset [ 1 ];

				if ( !inside ( dx, dy ) )
					continue;

				int32_t value = cost ( dx, dy );

				if ( value < best ) {

					best = value;
					best_x = dx;
					best_y = dy;

				}

			}

			if ( centre_x == best_x && centre_y == best_y )
				break;

		}

	}

	const int32_t corners [ 4 ] [ 2 ] = { { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };
	int32_t centre_x = best_x;
	int32_t centre_y = best_y;

	for ( const int32_t* corner : corners ) {

		int32_t dx = centre_x + corner [ 0 ];
		int32_t dy = centre_y + corner [ 1 ];

		if ( !inside ( dx, dy ) )
			continue;

		int32_t value = cost ( dx, dy );

		if ( value < best ) {

			best = value;
			best_x = dx;
			best_y = dy;

		}

	}

	h264_motion result;

	result.x = best_x * 4;
	result.y = best_y * 4;

	return result;

}

int32_t render::h264_choose_intra ( const h264_encoder& encoder, int32_t mbx, int32_t mby, h264_block& block ) {

	uint8_t trial [ 256 ];
	uint8_t trial_chroma [ 2 ] [ 64 ];
	int32_t stride = encoder.columns * 16;
	int32_t best = 0x7FFFFFFF;
	int32_t best_chroma = 0x7FFFFFFF;

	for ( int32_t mode = 0; mode < 4; mode++ ) {

		if ( !h264_luma_mode_allowed ( mbx, mby, mode ) )
			continue;

		h264_intra_luma ( encoder.picture_luma.data ( ), stride, mbx, mby, mode, trial );

		int32_t value = h264_satd_16x16 ( block.source, trial );

		if ( value < best ) {

			best = value;
			block.luma_mode = mode;

			for ( int32_t i = 0; i < 256; i++ )
				block.predicted [ i ] = trial [ i ];

		}

	}

	for ( int32_t mode = 0; mode < 4; mode++ ) {

		if ( !h264_chroma_mode_allowed ( mbx, mby, mode ) )
			continue;

		int32_t value = 0;

		for ( int32_t c = 0; c < 2; c++ ) {

			h264_intra_chroma ( c ? encoder.picture_red.data ( ) : encoder.picture_blue.data ( ), stride / 2, mbx, mby, mode, trial_chroma [ c ] );

			for ( int32_t i = 0; i < 64; i++ ) {

				int32_t difference = static_cast < int32_t > ( block.source_chroma [ c ] [ i ] ) - static_cast < int32_t > ( trial_chroma [ c ] [ i ] );

				value += difference < 0 ? -difference : difference;

			}

		}

		if ( value < best_chroma ) {

			best_chroma = value;
			block.chroma_mode = mode;

			for ( int32_t c = 0; c < 2; c++ )
				for ( int32_t i = 0; i < 64; i++ )
					block.predicted_chroma [ c ] [ i ] = trial_chroma [ c ] [ i ];

		}

	}

	block.intra = true;
	block.motion = h264_motion ( );

	return best;

}

int32_t render::h264_decimate_score ( const int32_t* levels, int32_t first ) {

	int32_t score = 0;

	for ( int32_t k = first; k < 16; k++ ) {

		if ( levels [ k ] == 0 )
			continue;

		if ( levels [ k ] > 1 || levels [ k ] < -1 )
			return 99;

		score += k < 4 ? 2 : 1;

	}

	return score;

}

void render::h264_code_luma_intra ( const h264_encoder& encoder, h264_block& block ) {

	int32_t qp = encoder.qp;
	int32_t residual [ 16 ];
	int32_t coefficients [ 16 ];
	int32_t dc [ 16 ];
	int32_t scaled [ 16 ];
	bool any = false;

	for ( int32_t index = 0; index < 16; index++ ) {

		int32_t bx = ( ( index >> 2 ) & 1 ) * 2 + ( index & 1 );
		int32_t by = ( index >> 3 ) * 2 + ( ( index >> 1 ) & 1 );

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ )
				residual [ y * 4 + x ] = static_cast < int32_t > ( block.source [ ( by * 4 + y ) * 16 + bx * 4 + x ] ) - static_cast < int32_t > ( block.predicted [ ( by * 4 + y ) * 16 + bx * 4 + x ] );

		h264_forward_4x4 ( residual, coefficients );
		dc [ by * 4 + bx ] = coefficients [ 0 ];

		if ( h264_quant_4x4 ( coefficients, qp, true, 1, block.luma [ index ] ) > 0 )
			any = true;

	}

	h264_quant_luma_dc ( dc, qp, block.luma_dc );
	block.luma_pattern = any ? 15 : 0;
	h264_rescale_luma_dc ( block.luma_dc, qp, scaled );

	for ( int32_t index = 0; index < 16; index++ ) {

		int32_t bx = ( ( index >> 2 ) & 1 ) * 2 + ( index & 1 );
		int32_t by = ( index >> 3 ) * 2 + ( ( index >> 1 ) & 1 );
		int32_t values [ 16 ] = { };

		h264_rescale_4x4 ( block.luma [ index ], qp, 1, values );
		values [ 0 ] = scaled [ by * 4 + bx ];
		h264_inverse_4x4 ( values );

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ ) {

				int32_t at = ( by * 4 + y ) * 16 + bx * 4 + x;

				block.rebuilt [ at ] = static_cast < uint8_t > ( base::clamp ( static_cast < int32_t > ( block.predicted [ at ] ) + values [ y * 4 + x ], 0, 255 ) );

			}

	}

}

void render::h264_code_luma_inter ( const h264_encoder& encoder, h264_block& block ) {

	int32_t qp = encoder.qp;
	int32_t residual [ 16 ];
	int32_t coefficients [ 16 ];
	int32_t scores [ 4 ] = { };
	int32_t total = 0;

	for ( int32_t index = 0; index < 16; index++ ) {

		int32_t bx = ( ( index >> 2 ) & 1 ) * 2 + ( index & 1 );
		int32_t by = ( index >> 3 ) * 2 + ( ( index >> 1 ) & 1 );

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ )
				residual [ y * 4 + x ] = static_cast < int32_t > ( block.source [ ( by * 4 + y ) * 16 + bx * 4 + x ] ) - static_cast < int32_t > ( block.predicted [ ( by * 4 + y ) * 16 + bx * 4 + x ] );

		h264_forward_4x4 ( residual, coefficients );
		h264_quant_4x4 ( coefficients, qp, false, 0, block.luma [ index ] );
		scores [ index >> 2 ] += h264_decimate_score ( block.luma [ index ], 0 );

	}

	for ( int32_t i = 0; i < 4; i++ )
		total += scores [ i ];

	block.luma_pattern = 0;

	for ( int32_t part = 0; part < 4; part++ ) {

		bool drop = scores [ part ] < 4 || total < 6;
		bool any = false;

		for ( int32_t index = part * 4; index < part * 4 + 4; index++ ) {

			for ( int32_t k = 0; k < 16; k++ ) {

				if ( drop )
					block.luma [ index ] [ k ] = 0;

				any = any || block.luma [ index ] [ k ] != 0;

			}

		}

		if ( any )
			block.luma_pattern |= 1 << part;

	}

	for ( int32_t index = 0; index < 16; index++ ) {

		int32_t bx = ( ( index >> 2 ) & 1 ) * 2 + ( index & 1 );
		int32_t by = ( index >> 3 ) * 2 + ( ( index >> 1 ) & 1 );
		int32_t values [ 16 ] = { };

		if ( block.luma_pattern & ( 1 << ( index >> 2 ) ) ) {

			h264_rescale_4x4 ( block.luma [ index ], qp, 0, values );
			h264_inverse_4x4 ( values );

		}

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ ) {

				int32_t at = ( by * 4 + y ) * 16 + bx * 4 + x;

				block.rebuilt [ at ] = static_cast < uint8_t > ( base::clamp ( static_cast < int32_t > ( block.predicted [ at ] ) + values [ y * 4 + x ], 0, 255 ) );

			}

	}

}

void render::h264_code_chroma ( const h264_encoder& encoder, h264_block& block ) {

	int32_t qp = h264_chroma_qp [ base::clamp ( encoder.qp, 0, 51 ) ];
	int32_t residual [ 16 ];
	int32_t coefficients [ 16 ];
	bool any_dc = false;
	bool any_ac = false;

	for ( int32_t c = 0; c < 2; c++ ) {

		int32_t dc [ 4 ];
		int32_t score = 0;

		for ( int32_t part = 0; part < 4; part++ ) {

			int32_t px = ( part & 1 ) * 4;
			int32_t py = ( part >> 1 ) * 4;

			for ( int32_t y = 0; y < 4; y++ )
				for ( int32_t x = 0; x < 4; x++ )
					residual [ y * 4 + x ] = static_cast < int32_t > ( block.source_chroma [ c ] [ ( py + y ) * 8 + px + x ] ) - static_cast < int32_t > ( block.predicted_chroma [ c ] [ ( py + y ) * 8 + px + x ] );

			h264_forward_4x4 ( residual, coefficients );
			dc [ part ] = coefficients [ 0 ];
			h264_quant_4x4 ( coefficients, qp, block.intra, 1, block.chroma_ac [ c ] [ part ] );
			score += h264_decimate_score ( block.chroma_ac [ c ] [ part ], 1 );

		}

		if ( h264_quant_chroma_dc ( dc, qp, block.intra, block.chroma_dc [ c ] ) > 0 )
			any_dc = true;

		if ( !block.intra && score < 7 )
			for ( int32_t part = 0; part < 4; part++ )
				for ( int32_t k = 0; k < 16; k++ )
					block.chroma_ac [ c ] [ part ] [ k ] = 0;

		for ( int32_t part = 0; part < 4; part++ )
			for ( int32_t k = 1; k < 16; k++ )
				any_ac = any_ac || block.chroma_ac [ c ] [ part ] [ k ] != 0;

	}

	block.chroma_pattern = any_ac ? 2 : ( any_dc ? 1 : 0 );

	for ( int32_t c = 0; c < 2; c++ ) {

		int32_t scaled [ 4 ];

		h264_rescale_chroma_dc ( block.chroma_dc [ c ], qp, scaled );

		for ( int32_t part = 0; part < 4; part++ ) {

			int32_t px = ( part & 1 ) * 4;
			int32_t py = ( part >> 1 ) * 4;
			int32_t values [ 16 ] = { };

			h264_rescale_4x4 ( block.chroma_ac [ c ] [ part ], qp, 1, values );
			values [ 0 ] = scaled [ part ];
			h264_inverse_4x4 ( values );

			for ( int32_t y = 0; y < 4; y++ )
				for ( int32_t x = 0; x < 4; x++ ) {

					int32_t at = ( py + y ) * 8 + px + x;

					block.rebuilt_chroma [ c ] [ at ] = static_cast < uint8_t > ( base::clamp ( static_cast < int32_t > ( block.predicted_chroma [ c ] [ at ] ) + values [ y * 4 + x ], 0, 255 ) );

				}

		}

	}

}

int32_t render::h264_count_context ( const uint8_t* counts, int32_t stride, int32_t x, int32_t y ) {

	int32_t left = x > 0 ? counts [ y * stride + x - 1 ] : 0;
	int32_t top = y > 0 ? counts [ ( y - 1 ) * stride + x ] : 0;

	if ( x > 0 && y > 0 )
		return ( left + top + 1 ) >> 1;

	return x > 0 ? left : top;

}

void render::h264_write_macroblock ( h264_encoder& encoder, bit_writer& out, const h264_block& block, int32_t mbx, int32_t mby, bool predicted_slice ) {

	int32_t luma_stride = encoder.columns * 4;
	int32_t chroma_stride = encoder.columns * 2;
	uint8_t* luma_counts = encoder.luma_counts.data ( );

	if ( block.intra ) {

		uint32_t type = static_cast < uint32_t > ( 1 + block.luma_mode + 4 * block.chroma_pattern + ( block.luma_pattern ? 12 : 0 ) + ( predicted_slice ? 5 : 0 ) );

		bits_ue ( out, type );
		bits_ue ( out, static_cast < uint32_t > ( block.chroma_mode ) );
		bits_se ( out, 0 );
		h264_write_block ( out, block.luma_dc, 16, h264_count_context ( luma_counts, luma_stride, mbx * 4, mby * 4 ) );

		for ( int32_t index = 0; index < 16; index++ ) {

			int32_t gx = mbx * 4 + ( ( index >> 2 ) & 1 ) * 2 + ( index & 1 );
			int32_t gy = mby * 4 + ( index >> 3 ) * 2 + ( ( index >> 1 ) & 1 );
			int32_t total = 0;

			if ( block.luma_pattern )
				total = h264_write_block ( out, block.luma [ index ] + 1, 15, h264_count_context ( luma_counts, luma_stride, gx, gy ) );

			luma_counts [ gy * luma_stride + gx ] = static_cast < uint8_t > ( total );

		}

	} else {

		h264_motion predicted = h264_predict_motion ( encoder, mbx, mby );
		int32_t pattern = block.luma_pattern | ( block.chroma_pattern << 4 );
		uint32_t code = 0;

		for ( uint32_t i = 0; i < 48; i++ )
			if ( h264_inter_pattern [ i ] == pattern )
				code = i;

		bits_ue ( out, 0 );
		bits_se ( out, block.motion.x - predicted.x );
		bits_se ( out, block.motion.y - predicted.y );
		bits_ue ( out, code );

		if ( pattern != 0 )
			bits_se ( out, 0 );

		for ( int32_t index = 0; index < 16; index++ ) {

			int32_t gx = mbx * 4 + ( ( index >> 2 ) & 1 ) * 2 + ( index & 1 );
			int32_t gy = mby * 4 + ( index >> 3 ) * 2 + ( ( index >> 1 ) & 1 );
			int32_t total = 0;

			if ( block.luma_pattern & ( 1 << ( index >> 2 ) ) )
				total = h264_write_block ( out, block.luma [ index ], 16, h264_count_context ( luma_counts, luma_stride, gx, gy ) );

			luma_counts [ gy * luma_stride + gx ] = static_cast < uint8_t > ( total );

		}

	}

	if ( block.chroma_pattern != 0 )
		for ( int32_t c = 0; c < 2; c++ )
			h264_write_block ( out, block.chroma_dc [ c ], 4, -1 );

	for ( int32_t c = 0; c < 2; c++ ) {

		uint8_t* counts = c ? encoder.red_counts.data ( ) : encoder.blue_counts.data ( );

		for ( int32_t part = 0; part < 4; part++ ) {

			int32_t gx = mbx * 2 + ( part & 1 );
			int32_t gy = mby * 2 + ( part >> 1 );
			int32_t total = 0;

			if ( block.chroma_pattern == 2 )
				total = h264_write_block ( out, block.chroma_ac [ c ] [ part ] + 1, 15, h264_count_context ( counts, chroma_stride, gx, gy ) );

			counts [ gy * chroma_stride + gx ] = static_cast < uint8_t > ( total );

		}

	}

}

void render::h264_store_block ( h264_encoder& encoder, const h264_block& block, int32_t mbx, int32_t mby ) {

	size_t stride = static_cast < size_t > ( encoder.columns ) * 16;
	size_t half = stride / 2;
	size_t at = static_cast < size_t > ( mby ) * static_cast < size_t > ( encoder.columns ) + static_cast < size_t > ( mbx );

	for ( int32_t y = 0; y < 16; y++ )
		for ( int32_t x = 0; x < 16; x++ )
			encoder.picture_luma [ static_cast < size_t > ( mby * 16 + y ) * stride + static_cast < size_t > ( mbx * 16 + x ) ] = block.rebuilt [ y * 16 + x ];

	for ( int32_t y = 0; y < 8; y++ )
		for ( int32_t x = 0; x < 8; x++ ) {

			size_t place = static_cast < size_t > ( mby * 8 + y ) * half + static_cast < size_t > ( mbx * 8 + x );

			encoder.picture_blue [ place ] = block.rebuilt_chroma [ 0 ] [ y * 8 + x ];
			encoder.picture_red [ place ] = block.rebuilt_chroma [ 1 ] [ y * 8 + x ];

		}

	encoder.intra_map [ at ] = block.intra ? 1 : 0;
	encoder.motion_map [ at ] = block.intra ? h264_motion ( ) : block.motion;

}

void render::h264_clear_counts ( h264_encoder& encoder, int32_t mbx, int32_t mby ) {

	int32_t luma_stride = encoder.columns * 4;
	int32_t chroma_stride = encoder.columns * 2;

	for ( int32_t y = 0; y < 4; y++ )
		for ( int32_t x = 0; x < 4; x++ )
			encoder.luma_counts [ static_cast < size_t > ( ( mby * 4 + y ) * luma_stride + mbx * 4 + x ) ] = 0;

	for ( int32_t y = 0; y < 2; y++ )
		for ( int32_t x = 0; x < 2; x++ ) {

			encoder.blue_counts [ static_cast < size_t > ( ( mby * 2 + y ) * chroma_stride + mbx * 2 + x ) ] = 0;
			encoder.red_counts [ static_cast < size_t > ( ( mby * 2 + y ) * chroma_stride + mbx * 2 + x ) ] = 0;

		}

}

bool render::h264_encode_frame ( h264_encoder& encoder, const uint8_t* luma, const uint8_t* blue, const uint8_t* red, base::list < uint8_t >& nal ) {

	bool key = encoder.frames % base::max ( 1, encoder.key_interval ) == 0;
	bit_writer slice;
	h264_block block;
	h264_block other;
	uint32_t skipped = 0;

	if ( key )
		encoder.frame_num = 0;

	encoder.qp = base::clamp ( encoder.qp, 0, 51 );
	encoder.lambda = h264_lambda ( encoder.qp );
	slice.bytes.reserve ( static_cast < size_t > ( encoder.columns ) * static_cast < size_t > ( encoder.rows ) * 96 + 64 );
	bits_ue ( slice, 0 );
	bits_ue ( slice, key ? 7 : 5 );
	bits_ue ( slice, 0 );
	bits_put ( slice, static_cast < uint32_t > ( encoder.frame_num ), encoder.frame_num_bits );

	if ( key )
		bits_ue ( slice, static_cast < uint32_t > ( encoder.idr_count & 0xFFFF ) );
	else {

		bits_put ( slice, 0, 1 );
		bits_put ( slice, 0, 1 );

	}

	bits_put ( slice, 0, 1 );

	if ( key )
		bits_put ( slice, 0, 1 );

	bits_se ( slice, encoder.qp - 26 );
	bits_ue ( slice, 1 );

	for ( int32_t mby = 0; mby < encoder.rows; mby++ ) {

		for ( int32_t mbx = 0; mbx < encoder.columns; mbx++ ) {

			h264_load_block ( encoder, luma, blue, red, mbx, mby, block );

			if ( key ) {

				h264_choose_intra ( encoder, mbx, mby, block );
				h264_code_luma_intra ( encoder, block );
				h264_code_chroma ( encoder, block );
				h264_write_macroblock ( encoder, slice, block, mbx, mby, false );
				h264_store_block ( encoder, block, mbx, mby );

				continue;

			}

			h264_motion skip = h264_skip_motion ( encoder, mbx, mby );

			block.intra = false;
			block.motion = skip;
			h264_predict_inter ( encoder, mbx, mby, skip, block );
			h264_code_luma_inter ( encoder, block );
			h264_code_chroma ( encoder, block );

			if ( block.luma_pattern == 0 && block.chroma_pattern == 0 ) {

				skipped++;
				h264_clear_counts ( encoder, mbx, mby );
				h264_store_block ( encoder, block, mbx, mby );

				continue;

			}

			h264_motion predicted = h264_predict_motion ( encoder, mbx, mby );
			h264_motion found = h264_search_motion ( encoder, mbx, mby, block, predicted, skip );

			h264_predict_inter ( encoder, mbx, mby, found, block );

			int32_t inter_cost = h264_satd_16x16 ( block.source, block.predicted ) + encoder.lambda * ( bits_se_size ( found.x - predicted.x ) + bits_se_size ( found.y - predicted.y ) + 1 );

			h264_load_block ( encoder, luma, blue, red, mbx, mby, other );

			int32_t intra_cost = h264_choose_intra ( encoder, mbx, mby, other ) + encoder.lambda * 6;
			h264_block& chosen = intra_cost < inter_cost ? other : block;

			if ( chosen.intra )
				h264_code_luma_intra ( encoder, chosen );
			else {

				chosen.motion = found;
				h264_code_luma_inter ( encoder, chosen );

			}

			h264_code_chroma ( encoder, chosen );

			if ( !chosen.intra && chosen.luma_pattern == 0 && chosen.chroma_pattern == 0 && found.x == skip.x && found.y == skip.y ) {

				skipped++;
				h264_clear_counts ( encoder, mbx, mby );
				h264_store_block ( encoder, chosen, mbx, mby );

				continue;

			}

			bits_ue ( slice, skipped );
			skipped = 0;
			h264_write_macroblock ( encoder, slice, chosen, mbx, mby, true );
			h264_store_block ( encoder, chosen, mbx, mby );

		}

	}

	if ( skipped > 0 )
		bits_ue ( slice, skipped );

	bits_trailing ( slice );
	nal_escape ( slice.bytes, key ? 0x65 : 0x41, nal );
	encoder.reference_luma.swap ( encoder.picture_luma );
	encoder.reference_blue.swap ( encoder.picture_blue );
	encoder.reference_red.swap ( encoder.picture_red );
	encoder.frames++;
	encoder.frame_num = ( encoder.frame_num + 1 ) & ( ( 1 << encoder.frame_num_bits ) - 1 );

	if ( key )
		encoder.idr_count++;

	return key;

}