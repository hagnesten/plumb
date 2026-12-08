#include "render/h264/h264.h"
#include "base/utility/utility.h"

void render::bits_put ( bit_writer& out, uint32_t value, int32_t count ) {

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		out.current = ( out.current << 1 ) | ( ( value >> i ) & 1u );
		out.used++;

		if ( out.used == 8 ) {

			out.bytes.push ( static_cast < uint8_t > ( out.current ) );
			out.current = 0;
			out.used = 0;

		}

	}

}

void render::bits_ue ( bit_writer& out, uint32_t value ) {

	uint32_t coded = value + 1;
	int32_t length = 0;

	for ( uint32_t rest = coded; rest > 1; rest >>= 1 )
		length++;

	bits_put ( out, 0, length );
	bits_put ( out, coded, length + 1 );

}

void render::bits_se ( bit_writer& out, int32_t value ) {

	bits_ue ( out, value > 0 ? static_cast < uint32_t > ( value * 2 - 1 ) : static_cast < uint32_t > ( -value * 2 ) );

}

void render::bits_align ( bit_writer& out ) {

	while ( out.used != 0 )
		bits_put ( out, 0, 1 );

}

void render::bits_trailing ( bit_writer& out ) {

	bits_put ( out, 1, 1 );
	bits_align ( out );

}

int32_t render::bits_ue_size ( uint32_t value ) {

	int32_t length = 0;

	for ( uint32_t rest = value + 1; rest > 1; rest >>= 1 )
		length++;

	return length * 2 + 1;

}

int32_t render::bits_se_size ( int32_t value ) {

	return bits_ue_size ( value > 0 ? static_cast < uint32_t > ( value * 2 - 1 ) : static_cast < uint32_t > ( -value * 2 ) );

}

void render::nal_escape ( const base::list < uint8_t >& rbsp, uint8_t header, base::list < uint8_t >& out ) {

	int32_t zeros = 0;

	out.clear ( );
	out.reserve ( static_cast < size_t > ( rbsp.count ( ) ) + static_cast < size_t > ( rbsp.count ( ) ) / 64 + 8 );
	out.push ( header );

	for ( uint8_t value : rbsp ) {

		if ( zeros >= 2 && value <= 3 ) {

			out.push ( 3 );
			zeros = 0;

		}

		out.push ( value );
		zeros = value == 0 ? zeros + 1 : 0;

	}

}

int32_t render::h264_position_class ( int32_t raster ) {

	int32_t row = raster >> 2;
	int32_t column = raster & 3;

	if ( !( row & 1 ) && !( column & 1 ) )
		return 0;

	if ( ( row & 1 ) && ( column & 1 ) )
		return 1;

	return 2;

}

void render::h264_forward_4x4 ( const int32_t* residual, int32_t* coefficients ) {

	int32_t middle [ 16 ];

	for ( int32_t i = 0; i < 4; i++ ) {

		const int32_t* row = residual + i * 4;
		int32_t a = row [ 0 ] + row [ 3 ];
		int32_t b = row [ 1 ] + row [ 2 ];
		int32_t c = row [ 1 ] - row [ 2 ];
		int32_t d = row [ 0 ] - row [ 3 ];

		middle [ i * 4 ] = a + b;
		middle [ i * 4 + 1 ] = d * 2 + c;
		middle [ i * 4 + 2 ] = a - b;
		middle [ i * 4 + 3 ] = d - c * 2;

	}

	for ( int32_t j = 0; j < 4; j++ ) {

		int32_t a = middle [ j ] + middle [ 12 + j ];
		int32_t b = middle [ 4 + j ] + middle [ 8 + j ];
		int32_t c = middle [ 4 + j ] - middle [ 8 + j ];
		int32_t d = middle [ j ] - middle [ 12 + j ];

		coefficients [ j ] = a + b;
		coefficients [ 4 + j ] = d * 2 + c;
		coefficients [ 8 + j ] = a - b;
		coefficients [ 12 + j ] = d - c * 2;

	}

}

void render::h264_inverse_4x4 ( int32_t* block ) {

	int32_t middle [ 16 ];

	for ( int32_t i = 0; i < 4; i++ ) {

		const int32_t* row = block + i * 4;
		int32_t e0 = row [ 0 ] + row [ 2 ];
		int32_t e1 = row [ 0 ] - row [ 2 ];
		int32_t e2 = ( row [ 1 ] >> 1 ) - row [ 3 ];
		int32_t e3 = row [ 1 ] + ( row [ 3 ] >> 1 );

		middle [ i * 4 ] = e0 + e3;
		middle [ i * 4 + 1 ] = e1 + e2;
		middle [ i * 4 + 2 ] = e1 - e2;
		middle [ i * 4 + 3 ] = e0 - e3;

	}

	for ( int32_t j = 0; j < 4; j++ ) {

		int32_t g0 = middle [ j ] + middle [ 8 + j ];
		int32_t g1 = middle [ j ] - middle [ 8 + j ];
		int32_t g2 = ( middle [ 4 + j ] >> 1 ) - middle [ 12 + j ];
		int32_t g3 = middle [ 4 + j ] + ( middle [ 12 + j ] >> 1 );

		block [ j ] = ( g0 + g3 + 32 ) >> 6;
		block [ 4 + j ] = ( g1 + g2 + 32 ) >> 6;
		block [ 8 + j ] = ( g1 - g2 + 32 ) >> 6;
		block [ 12 + j ] = ( g0 - g3 + 32 ) >> 6;

	}

}

int32_t render::h264_quantize ( int32_t value, int32_t scale, int32_t shift, int32_t round ) {

	int64_t magnitude = value < 0 ? -static_cast < int64_t > ( value ) : static_cast < int64_t > ( value );
	int32_t level = static_cast < int32_t > ( base::min < int64_t > ( ( magnitude * scale + round ) >> shift, h264_level_limit ) );

	return value < 0 ? -level : level;

}

int32_t render::h264_quant_4x4 ( const int32_t* coefficients, int32_t qp, bool intra, int32_t first, int32_t* levels ) {

	int32_t shift = 15 + qp / 6;
	int32_t round = ( 1 << shift ) / ( intra ? 3 : 6 );
	int32_t nonzero = 0;

	for ( int32_t k = 0; k < 16; k++ ) {

		if ( k < first ) {

			levels [ k ] = 0;

			continue;

		}

		int32_t position = h264_zigzag [ k ];

		levels [ k ] = h264_quantize ( coefficients [ position ], h264_quant_scale [ qp % 6 ] [ h264_position_class ( position ) ], shift, round );
		nonzero += levels [ k ] != 0 ? 1 : 0;

	}

	return nonzero;

}

void render::h264_rescale_4x4 ( const int32_t* levels, int32_t qp, int32_t first, int32_t* block ) {

	for ( int32_t k = first; k < 16; k++ ) {

		int32_t position = h264_zigzag [ k ];

		block [ position ] = levels [ k ] * h264_rescale [ qp % 6 ] [ h264_position_class ( position ) ] * ( 1 << ( qp / 6 ) );

	}

}

int32_t render::h264_quant_luma_dc ( const int32_t* dc, int32_t qp, int32_t* levels ) {

	int32_t middle [ 16 ];
	int32_t mixed [ 16 ];
	int32_t shift = 16 + qp / 6;
	int32_t round = ( 1 << shift ) / 3;
	int32_t nonzero = 0;

	for ( int32_t i = 0; i < 4; i++ ) {

		const int32_t* row = dc + i * 4;

		middle [ i * 4 ] = row [ 0 ] + row [ 1 ] + row [ 2 ] + row [ 3 ];
		middle [ i * 4 + 1 ] = row [ 0 ] + row [ 1 ] - row [ 2 ] - row [ 3 ];
		middle [ i * 4 + 2 ] = row [ 0 ] - row [ 1 ] - row [ 2 ] + row [ 3 ];
		middle [ i * 4 + 3 ] = row [ 0 ] - row [ 1 ] + row [ 2 ] - row [ 3 ];

	}

	for ( int32_t j = 0; j < 4; j++ ) {

		mixed [ j ] = ( middle [ j ] + middle [ 4 + j ] + middle [ 8 + j ] + middle [ 12 + j ] ) / 2;
		mixed [ 4 + j ] = ( middle [ j ] + middle [ 4 + j ] - middle [ 8 + j ] - middle [ 12 + j ] ) / 2;
		mixed [ 8 + j ] = ( middle [ j ] - middle [ 4 + j ] - middle [ 8 + j ] + middle [ 12 + j ] ) / 2;
		mixed [ 12 + j ] = ( middle [ j ] - middle [ 4 + j ] + middle [ 8 + j ] - middle [ 12 + j ] ) / 2;

	}

	for ( int32_t k = 0; k < 16; k++ ) {

		levels [ k ] = h264_quantize ( mixed [ h264_zigzag [ k ] ], h264_quant_scale [ qp % 6 ] [ 0 ], shift, round );
		nonzero += levels [ k ] != 0 ? 1 : 0;

	}

	return nonzero;

}

void render::h264_rescale_luma_dc ( const int32_t* levels, int32_t qp, int32_t* dc ) {

	int32_t c [ 16 ];
	int32_t middle [ 16 ];
	int32_t scale = 16 * h264_rescale [ qp % 6 ] [ 0 ];

	for ( int32_t k = 0; k < 16; k++ )
		c [ h264_zigzag [ k ] ] = levels [ k ];

	for ( int32_t i = 0; i < 4; i++ ) {

		const int32_t* row = c + i * 4;

		middle [ i * 4 ] = row [ 0 ] + row [ 1 ] + row [ 2 ] + row [ 3 ];
		middle [ i * 4 + 1 ] = row [ 0 ] + row [ 1 ] - row [ 2 ] - row [ 3 ];
		middle [ i * 4 + 2 ] = row [ 0 ] - row [ 1 ] - row [ 2 ] + row [ 3 ];
		middle [ i * 4 + 3 ] = row [ 0 ] - row [ 1 ] + row [ 2 ] - row [ 3 ];

	}

	for ( int32_t j = 0; j < 4; j++ ) {

		int32_t f [ 4 ] = {
			middle [ j ] + middle [ 4 + j ] + middle [ 8 + j ] + middle [ 12 + j ],
			middle [ j ] + middle [ 4 + j ] - middle [ 8 + j ] - middle [ 12 + j ],
			middle [ j ] - middle [ 4 + j ] - middle [ 8 + j ] + middle [ 12 + j ],
			middle [ j ] - middle [ 4 + j ] + middle [ 8 + j ] - middle [ 12 + j ]
		};

		for ( int32_t i = 0; i < 4; i++ ) {

			if ( qp >= 36 )
				dc [ i * 4 + j ] = f [ i ] * scale * ( 1 << ( qp / 6 - 6 ) );
			else
				dc [ i * 4 + j ] = ( f [ i ] * scale + ( 1 << ( 5 - qp / 6 ) ) ) >> ( 6 - qp / 6 );

		}

	}

}

int32_t render::h264_quant_chroma_dc ( const int32_t* dc, int32_t qp, bool intra, int32_t* levels ) {

	int32_t shift = 16 + qp / 6;
	int32_t round = ( 1 << shift ) / ( intra ? 3 : 6 );
	int32_t mixed [ 4 ] = {
		dc [ 0 ] + dc [ 1 ] + dc [ 2 ] + dc [ 3 ],
		dc [ 0 ] - dc [ 1 ] + dc [ 2 ] - dc [ 3 ],
		dc [ 0 ] + dc [ 1 ] - dc [ 2 ] - dc [ 3 ],
		dc [ 0 ] - dc [ 1 ] - dc [ 2 ] + dc [ 3 ]
	};
	int32_t nonzero = 0;

	for ( int32_t k = 0; k < 4; k++ ) {

		levels [ k ] = h264_quantize ( mixed [ k ], h264_quant_scale [ qp % 6 ] [ 0 ], shift, round );
		nonzero += levels [ k ] != 0 ? 1 : 0;

	}

	return nonzero;

}

void render::h264_rescale_chroma_dc ( const int32_t* levels, int32_t qp, int32_t* dc ) {

	int32_t scale = 16 * h264_rescale [ qp % 6 ] [ 0 ];
	int32_t f [ 4 ] = {
		levels [ 0 ] + levels [ 1 ] + levels [ 2 ] + levels [ 3 ],
		levels [ 0 ] - levels [ 1 ] + levels [ 2 ] - levels [ 3 ],
		levels [ 0 ] + levels [ 1 ] - levels [ 2 ] - levels [ 3 ],
		levels [ 0 ] - levels [ 1 ] - levels [ 2 ] + levels [ 3 ]
	};

	for ( int32_t k = 0; k < 4; k++ )
		dc [ k ] = ( ( f [ k ] * scale ) * ( 1 << ( qp / 6 ) ) ) >> 5;

}

int32_t render::h264_write_block ( bit_writer& out, const int32_t* levels, int32_t max_count, int32_t context ) {

	int32_t values [ 16 ];
	int32_t positions [ 16 ];
	int32_t runs [ 16 ];
	int32_t total = 0;

	for ( int32_t i = max_count - 1; i >= 0; i-- ) {

		if ( levels [ i ] == 0 )
			continue;

		values [ total ] = levels [ i ];
		positions [ total ] = i;
		total++;

	}

	for ( int32_t i = 0; i < total; i++ )
		runs [ i ] = i + 1 < total ? positions [ i ] - positions [ i + 1 ] - 1 : positions [ i ];

	int32_t highest = total > 0 ? positions [ 0 ] : -1;
	int32_t ones = 0;

	while ( ones < total && ones < 3 && ( values [ ones ] == 1 || values [ ones ] == -1 ) )
		ones++;

	if ( context < 0 )
		bits_put ( out, h264_dc_token_code [ total * 4 + ones ], h264_dc_token_length [ total * 4 + ones ] );
	else {

		int32_t table = context < 2 ? 0 : ( context < 4 ? 1 : ( context < 8 ? 2 : 3 ) );

		bits_put ( out, h264_token_code [ table ] [ total * 4 + ones ], h264_token_length [ table ] [ total * 4 + ones ] );

	}

	if ( total == 0 )
		return 0;

	for ( int32_t i = 0; i < ones; i++ )
		bits_put ( out, values [ i ] < 0 ? 1u : 0u, 1 );

	int32_t suffix_length = total > 10 && ones < 3 ? 1 : 0;

	for ( int32_t i = ones; i < total; i++ ) {

		int32_t level = values [ i ];
		int32_t code = level > 0 ? level * 2 - 2 : -level * 2 - 1;

		if ( i == ones && ones < 3 )
			code -= 2;

		if ( suffix_length == 0 ) {

			if ( code < 14 )
				bits_put ( out, 1, code + 1 );
			else if ( code < 30 ) {

				bits_put ( out, 1, 15 );
				bits_put ( out, static_cast < uint32_t > ( code - 14 ), 4 );

			} else {

				bits_put ( out, 1, 16 );
				bits_put ( out, static_cast < uint32_t > ( code - 30 ), 12 );

			}

		} else {

			if ( code < ( 15 << suffix_length ) ) {

				bits_put ( out, 1, ( code >> suffix_length ) + 1 );
				bits_put ( out, static_cast < uint32_t > ( code & ( ( 1 << suffix_length ) - 1 ) ), suffix_length );

			} else {

				bits_put ( out, 1, 16 );
				bits_put ( out, static_cast < uint32_t > ( code - ( 15 << suffix_length ) ), 12 );

			}

		}

		if ( suffix_length == 0 )
			suffix_length = 1;

		int32_t magnitude = level < 0 ? -level : level;

		if ( magnitude > ( 3 << ( suffix_length - 1 ) ) && suffix_length < 6 )
			suffix_length++;

	}

	int32_t zeros = highest + 1 - total;

	if ( total < max_count ) {

		if ( context < 0 )
			bits_put ( out, h264_dc_zeros_code [ total - 1 ] [ zeros ], h264_dc_zeros_length [ total - 1 ] [ zeros ] );
		else
			bits_put ( out, h264_zeros_code [ total - 1 ] [ zeros ], h264_zeros_length [ total - 1 ] [ zeros ] );

	}

	int32_t left = zeros;

	for ( int32_t i = 0; i < total - 1 && left > 0; i++ ) {

		int32_t run = runs [ i ];
		int32_t table = base::min ( left, 7 ) - 1;

		bits_put ( out, h264_run_code [ table ] [ run ], h264_run_length [ table ] [ run ] );
		left -= run;

	}

	return total;

}

int32_t render::h264_satd_4x4 ( const uint8_t* source, int32_t source_stride, const uint8_t* predicted, int32_t predicted_stride ) {

	int32_t d [ 16 ];
	int32_t middle [ 16 ];
	int32_t sum = 0;

	for ( int32_t y = 0; y < 4; y++ )
		for ( int32_t x = 0; x < 4; x++ )
			d [ y * 4 + x ] = static_cast < int32_t > ( source [ y * source_stride + x ] ) - static_cast < int32_t > ( predicted [ y * predicted_stride + x ] );

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t a = d [ i * 4 ] + d [ i * 4 + 1 ];
		int32_t b = d [ i * 4 ] - d [ i * 4 + 1 ];
		int32_t c = d [ i * 4 + 2 ] + d [ i * 4 + 3 ];
		int32_t e = d [ i * 4 + 2 ] - d [ i * 4 + 3 ];

		middle [ i * 4 ] = a + c;
		middle [ i * 4 + 1 ] = b + e;
		middle [ i * 4 + 2 ] = a - c;
		middle [ i * 4 + 3 ] = b - e;

	}

	for ( int32_t j = 0; j < 4; j++ ) {

		int32_t a = middle [ j ] + middle [ 4 + j ];
		int32_t b = middle [ j ] - middle [ 4 + j ];
		int32_t c = middle [ 8 + j ] + middle [ 12 + j ];
		int32_t e = middle [ 8 + j ] - middle [ 12 + j ];
		int32_t values [ 4 ] = { a + c, b + e, a - c, b - e };

		for ( int32_t value : values )
			sum += value < 0 ? -value : value;

	}

	return ( sum + 1 ) >> 1;

}