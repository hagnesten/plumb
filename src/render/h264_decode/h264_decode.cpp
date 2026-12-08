#ifdef PLUMB_HARNESS

#include "render/h264_decode/h264_decode.h"
#include "base/utility/utility.h"

bool render::h264_spec_code ( const char* text, h264_code& out ) {

	out.length = 0;
	out.bits = 0;

	for ( const char* at = text; *at; at++ ) {

		if ( *at == ' ' )
			continue;

		if ( *at != '0' && *at != '1' )
			return false;

		out.bits = ( out.bits << 1 ) | ( *at == '1' ? 1u : 0u );
		out.length++;

	}

	return out.length > 0 && out.length <= 16;

}

bool render::h264_spec_add ( h264_code_set& set, const char* text, int32_t first, int32_t second ) {

	if ( !text || !text [ 0 ] )
		return true;

	h264_code code;

	if ( !h264_spec_code ( text, code ) || set.count >= 68 )
		return false;

	code.first = first;
	code.second = second;
	set.codes [ set.count++ ] = code;

	return true;

}

bool render::h264_spec_check ( const h264_code_set& set ) {

	int64_t room = 0;

	for ( int32_t i = 0; i < set.count; i++ ) {

		const h264_code& a = set.codes [ i ];

		room += static_cast < int64_t > ( 1 ) << ( 16 - a.length );

		for ( int32_t j = 0; j < set.count; j++ ) {

			if ( i == j )
				continue;

			const h264_code& b = set.codes [ j ];
			int32_t shorter = base::min ( a.length, b.length );

			if ( ( a.bits >> ( a.length - shorter ) ) == ( b.bits >> ( b.length - shorter ) ) )
				return false;

		}

	}

	return room <= 65536;

}

bool render::h264_decode_prepare ( h264_decoder& decoder ) {

	bool fine = true;
	int32_t row = 0;

	for ( int32_t column = 0; column < 5; column++ )
		decoder.tokens [ column ].count = 0;

	for ( int32_t total = 0; total <= 16; total++ ) {

		for ( int32_t ones = 0; ones <= base::min ( total, 3 ); ones++ ) {

			for ( int32_t column = 0; column < 5; column++ )
				fine = fine && h264_spec_add ( decoder.tokens [ column ], h264_spec_tokens [ row ] [ column ], total, ones );

			row++;

		}

	}

	for ( int32_t total = 0; total < 15; total++ ) {

		decoder.zeros [ total ].count = 0;

		for ( int32_t zeros = 0; zeros < 16; zeros++ )
			fine = fine && h264_spec_add ( decoder.zeros [ total ], h264_spec_zeros [ total ] [ zeros ], zeros, 0 );

	}

	for ( int32_t total = 0; total < 3; total++ ) {

		decoder.dc_zeros [ total ].count = 0;

		for ( int32_t zeros = 0; zeros < 4; zeros++ )
			fine = fine && h264_spec_add ( decoder.dc_zeros [ total ], h264_spec_dc_zeros [ total ] [ zeros ], zeros, 0 );

	}

	for ( int32_t left = 0; left < 7; left++ ) {

		decoder.runs [ left ].count = 0;

		for ( int32_t run = 0; run < 15; run++ )
			fine = fine && h264_spec_add ( decoder.runs [ left ], h264_spec_runs [ left ] [ run ], run, 0 );

	}

	fine = fine && row == 62 && decoder.tokens [ 0 ].count == 62 && decoder.tokens [ 4 ].count == 14;

	for ( int32_t i = 0; i < 5; i++ )
		fine = fine && h264_spec_check ( decoder.tokens [ i ] );

	for ( int32_t i = 0; i < 15; i++ )
		fine = fine && decoder.zeros [ i ].count == 16 - i && h264_spec_check ( decoder.zeros [ i ] );

	for ( int32_t i = 0; i < 3; i++ )
		fine = fine && decoder.dc_zeros [ i ].count == 4 - i && h264_spec_check ( decoder.dc_zeros [ i ] );

	for ( int32_t i = 0; i < 7; i++ )
		fine = fine && decoder.runs [ i ].count == ( i < 6 ? i + 2 : 15 ) && h264_spec_check ( decoder.runs [ i ] );

	decoder.ready = fine;

	return fine;

}

uint32_t render::h264_peek ( const h264_reader& reader, int32_t count ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t at = reader.position + i;
		uint32_t bit = at < reader.size * 8 ? ( reader.data [ at >> 3 ] >> ( 7 - ( at & 7 ) ) ) & 1u : 0u;

		value = ( value << 1 ) | bit;

	}

	return value;

}

uint32_t render::h264_read ( h264_reader& reader, int32_t count ) {

	uint32_t value = h264_peek ( reader, count );

	reader.position += count;

	if ( reader.position > reader.limit )
		reader.broken = true;

	return value;

}

uint32_t render::h264_read_ue ( h264_reader& reader ) {

	int32_t zeros = 0;

	while ( h264_read ( reader, 1 ) == 0 ) {

		zeros++;

		if ( zeros > 31 || reader.broken ) {

			reader.broken = true;

			return 0;

		}

	}

	return ( ( 1u << zeros ) - 1u ) + h264_read ( reader, zeros );

}

int32_t render::h264_read_se ( h264_reader& reader ) {

	uint32_t value = h264_read_ue ( reader );

	return ( value & 1u ) ? static_cast < int32_t > ( ( value + 1 ) / 2 ) : -static_cast < int32_t > ( value / 2 );

}

bool render::h264_more_data ( const h264_reader& reader ) {

	return reader.position < reader.limit;

}

const render::h264_code* render::h264_read_code ( h264_reader& reader, const h264_code_set& set ) {

	uint32_t window = h264_peek ( reader, 16 );

	for ( int32_t i = 0; i < set.count; i++ ) {

		const h264_code& code = set.codes [ i ];

		if ( ( window >> ( 16 - code.length ) ) == code.bits ) {

			h264_read ( reader, code.length );

			return &code;

		}

	}

	reader.broken = true;

	return nullptr;

}

bool render::h264_decode_sps ( h264_decoder& decoder, h264_reader& reader ) {

	decoder.profile = static_cast < int32_t > ( h264_read ( reader, 8 ) );
	decoder.constraints = static_cast < int32_t > ( h264_read ( reader, 8 ) );
	h264_read ( reader, 8 );
	h264_read_ue ( reader );

	if ( decoder.profile != 66 && decoder.profile != 77 && decoder.profile != 88 ) {

		decoder.problem = L"the sequence uses a profile this decoder does not read";

		return false;

	}

	decoder.frame_num_bits = static_cast < int32_t > ( h264_read_ue ( reader ) ) + 4;
	decoder.order_type = static_cast < int32_t > ( h264_read_ue ( reader ) );

	if ( decoder.order_type != 2 ) {

		decoder.problem = L"only picture order type 2 is read";

		return false;

	}

	h264_read_ue ( reader );
	h264_read ( reader, 1 );
	decoder.columns = static_cast < int32_t > ( h264_read_ue ( reader ) ) + 1;
	decoder.rows = static_cast < int32_t > ( h264_read_ue ( reader ) ) + 1;

	if ( h264_read ( reader, 1 ) != 1 ) {

		decoder.problem = L"field coding is not read";

		return false;

	}

	h264_read ( reader, 1 );

	if ( h264_read ( reader, 1 ) ) {

		decoder.crop_left = static_cast < int32_t > ( h264_read_ue ( reader ) ) * 2;
		decoder.crop_right = static_cast < int32_t > ( h264_read_ue ( reader ) ) * 2;
		decoder.crop_top = static_cast < int32_t > ( h264_read_ue ( reader ) ) * 2;
		decoder.crop_bottom = static_cast < int32_t > ( h264_read_ue ( reader ) ) * 2;

	}

	h264_read ( reader, 1 );

	if ( reader.broken || decoder.columns > 512 || decoder.rows > 512 ) {

		decoder.problem = L"the sequence parameter set is damaged";

		return false;

	}

	size_t samples = static_cast < size_t > ( decoder.columns ) * static_cast < size_t > ( decoder.rows ) * 256;
	size_t blocks = static_cast < size_t > ( decoder.columns ) * static_cast < size_t > ( decoder.rows );

	decoder.luma.fill ( samples, 0 );
	decoder.blue.fill ( samples / 4, 0 );
	decoder.red.fill ( samples / 4, 0 );
	decoder.past_luma.fill ( samples, 0 );
	decoder.past_blue.fill ( samples / 4, 0 );
	decoder.past_red.fill ( samples / 4, 0 );
	decoder.kinds.fill ( blocks, 1 );
	decoder.vectors.fill ( blocks, h264_vector ( ) );
	decoder.luma_totals.fill ( blocks * 16, 0 );
	decoder.blue_totals.fill ( blocks * 4, 0 );
	decoder.red_totals.fill ( blocks * 4, 0 );
	decoder.have_sps = true;
	decoder.pictures = 0;

	return true;

}

bool render::h264_decode_pps ( h264_decoder& decoder, h264_reader& reader ) {

	h264_read_ue ( reader );
	h264_read_ue ( reader );

	if ( h264_read ( reader, 1 ) != 0 ) {

		decoder.problem = L"CABAC is not read";

		return false;

	}

	h264_read ( reader, 1 );

	if ( h264_read_ue ( reader ) != 0 ) {

		decoder.problem = L"slice groups are not read";

		return false;

	}

	if ( h264_read_ue ( reader ) != 0 ) {

		decoder.problem = L"only one reference frame is read";

		return false;

	}

	h264_read_ue ( reader );
	h264_read ( reader, 1 );
	h264_read ( reader, 2 );
	decoder.init_qp = 26 + h264_read_se ( reader );
	h264_read_se ( reader );
	decoder.chroma_offset = h264_read_se ( reader );
	decoder.deblock_control = h264_read ( reader, 1 ) != 0;
	h264_read ( reader, 1 );
	h264_read ( reader, 1 );
	decoder.have_pps = !reader.broken;

	return decoder.have_pps;

}

int32_t render::h264_decode_total ( const h264_decoder& decoder, const base::list < uint8_t >& totals, int32_t stride, int32_t x, int32_t y ) {

	bool left = x > 0;
	bool top = y > 0;
	int32_t a = left ? totals [ static_cast < size_t > ( y * stride + x - 1 ) ] : 0;
	int32_t b = top ? totals [ static_cast < size_t > ( ( y - 1 ) * stride + x ) ] : 0;

	if ( left && top )
		return ( a + b + 1 ) >> 1;

	if ( left )
		return a;

	if ( top )
		return b;

	return 0;

}

bool render::h264_decode_residual ( h264_decoder& decoder, h264_reader& reader, int32_t context, int32_t start, int32_t count, int32_t* levels, int32_t& total ) {

	int32_t column = context < 0 ? 4 : ( context < 2 ? 0 : ( context < 4 ? 1 : ( context < 8 ? 2 : 3 ) ) );
	const h264_code* token = h264_read_code ( reader, decoder.tokens [ column ] );

	total = 0;

	if ( !token )
		return false;

	decoder.token_uses [ column ] [ token - decoder.tokens [ column ].codes ]++;
	total = token->first;

	int32_t ones = token->second;

	if ( total > count )
		return false;

	if ( total == 0 )
		return true;

	int32_t values [ 16 ];
	int32_t runs [ 16 ];
	int32_t suffix_length = total > 10 && ones < 3 ? 1 : 0;

	for ( int32_t i = 0; i < total; i++ ) {

		if ( i < ones ) {

			values [ i ] = 1 - 2 * static_cast < int32_t > ( h264_read ( reader, 1 ) );

			continue;

		}

		int32_t prefix = 0;

		while ( h264_read ( reader, 1 ) == 0 ) {

			prefix++;

			if ( prefix > 15 || reader.broken )
				return false;

		}

		int32_t code = base::min ( 15, prefix ) << suffix_length;
		int32_t size = suffix_length;

		if ( prefix == 14 && suffix_length == 0 )
			size = 4;

		if ( prefix >= 15 )
			size = prefix - 3;

		if ( suffix_length > 0 || prefix >= 14 )
			code += size > 0 ? static_cast < int32_t > ( h264_read ( reader, size ) ) : 0;

		if ( prefix >= 15 && suffix_length == 0 )
			code += 15;

		if ( i == ones && ones < 3 )
			code += 2;

		values [ i ] = ( code % 2 == 0 ) ? ( code + 2 ) >> 1 : ( -code - 1 ) >> 1;

		if ( suffix_length == 0 )
			suffix_length = 1;

		int32_t magnitude = values [ i ] < 0 ? -values [ i ] : values [ i ];

		if ( magnitude > ( 3 << ( suffix_length - 1 ) ) && suffix_length < 6 )
			suffix_length++;

	}

	int32_t zeros = 0;

	if ( total < count ) {

		const h264_code* coded = context < 0 ? h264_read_code ( reader, decoder.dc_zeros [ total - 1 ] ) : h264_read_code ( reader, decoder.zeros [ total - 1 ] );

		if ( !coded )
			return false;

		zeros = coded->first;

	}

	int32_t left = zeros;

	for ( int32_t i = 0; i < total - 1; i++ ) {

		runs [ i ] = 0;

		if ( left > 0 ) {

			const h264_code* coded = h264_read_code ( reader, decoder.runs [ base::min ( left, 7 ) - 1 ] );

			if ( !coded )
				return false;

			runs [ i ] = coded->first;

		}

		left -= runs [ i ];

		if ( left < 0 )
			return false;

	}

	runs [ total - 1 ] = left;

	int32_t number = -1;

	for ( int32_t i = total - 1; i >= 0; i-- ) {

		number += runs [ i ] + 1;

		if ( number >= count )
			return false;

		levels [ start + number ] = values [ i ];

	}

	return !reader.broken;

}

void render::h264_decode_inverse ( const int32_t* levels, int32_t qp, bool keep_dc, int32_t dc, int32_t* residual ) {

	int32_t c [ 4 ] [ 4 ] = { };
	int32_t d [ 4 ] [ 4 ];
	int32_t f [ 4 ] [ 4 ];
	int32_t h [ 4 ] [ 4 ];

	for ( int32_t k = 0; k < 16; k++ )
		c [ h264_spec_scan [ k ] [ 1 ] ] [ h264_spec_scan [ k ] [ 0 ] ] = levels [ k ];

	for ( int32_t i = 0; i < 4; i++ ) {

		for ( int32_t j = 0; j < 4; j++ ) {

			if ( keep_dc && i == 0 && j == 0 ) {

				d [ i ] [ j ] = dc;

				continue;

			}

			int32_t kind = ( i % 2 == 0 && j % 2 == 0 ) ? 0 : ( ( i % 2 == 1 && j % 2 == 1 ) ? 1 : 2 );
			int32_t scale = 16 * h264_spec_norm [ qp % 6 ] [ kind ];

			if ( qp >= 24 )
				d [ i ] [ j ] = c [ i ] [ j ] * scale * ( 1 << ( qp / 6 - 4 ) );
			else
				d [ i ] [ j ] = ( c [ i ] [ j ] * scale + ( 1 << ( 3 - qp / 6 ) ) ) >> ( 4 - qp / 6 );

		}

	}

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t e0 = d [ i ] [ 0 ] + d [ i ] [ 2 ];
		int32_t e1 = d [ i ] [ 0 ] - d [ i ] [ 2 ];
		int32_t e2 = ( d [ i ] [ 1 ] >> 1 ) - d [ i ] [ 3 ];
		int32_t e3 = d [ i ] [ 1 ] + ( d [ i ] [ 3 ] >> 1 );

		f [ i ] [ 0 ] = e0 + e3;
		f [ i ] [ 1 ] = e1 + e2;
		f [ i ] [ 2 ] = e1 - e2;
		f [ i ] [ 3 ] = e0 - e3;

	}

	for ( int32_t j = 0; j < 4; j++ ) {

		int32_t g0 = f [ 0 ] [ j ] + f [ 2 ] [ j ];
		int32_t g1 = f [ 0 ] [ j ] - f [ 2 ] [ j ];
		int32_t g2 = ( f [ 1 ] [ j ] >> 1 ) - f [ 3 ] [ j ];
		int32_t g3 = f [ 1 ] [ j ] + ( f [ 3 ] [ j ] >> 1 );

		h [ 0 ] [ j ] = g0 + g3;
		h [ 1 ] [ j ] = g1 + g2;
		h [ 2 ] [ j ] = g1 - g2;
		h [ 3 ] [ j ] = g0 - g3;

	}

	for ( int32_t i = 0; i < 4; i++ )
		for ( int32_t j = 0; j < 4; j++ )
			residual [ i * 4 + j ] = ( h [ i ] [ j ] + 32 ) >> 6;

}

render::h264_slot render::h264_decode_slot ( const h264_decoder& decoder, int32_t mbx, int32_t mby ) {

	h264_slot slot;

	if ( mbx < 0 || mby < 0 || mbx >= decoder.columns || mby >= decoder.rows )
		return slot;

	size_t at = static_cast < size_t > ( mby * decoder.columns + mbx );

	slot.available = true;

	if ( decoder.kinds [ at ] == 0 ) {

		slot.reference = 0;
		slot.vector = decoder.vectors [ at ];

	}

	return slot;

}

render::h264_vector render::h264_decode_predictor ( const h264_decoder& decoder, int32_t mbx, int32_t mby ) {

	h264_slot a = h264_decode_slot ( decoder, mbx - 1, mby );
	h264_slot b = h264_decode_slot ( decoder, mbx, mby - 1 );
	h264_slot c = h264_decode_slot ( decoder, mbx + 1, mby - 1 );

	if ( !c.available )
		c = h264_decode_slot ( decoder, mbx - 1, mby - 1 );

	if ( !b.available && !c.available && a.available ) {

		b = a;
		c = a;

	}

	h264_vector result;

	if ( a.reference == 0 && b.reference != 0 && c.reference != 0 )
		return a.vector;

	if ( a.reference != 0 && b.reference == 0 && c.reference != 0 )
		return b.vector;

	if ( a.reference != 0 && b.reference != 0 && c.reference == 0 )
		return c.vector;

	int32_t xs [ 3 ] = { a.vector.x, b.vector.x, c.vector.x };
	int32_t ys [ 3 ] = { a.vector.y, b.vector.y, c.vector.y };

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t i = 0; i + 1 < 3 - pass; i++ ) {

			if ( xs [ i ] > xs [ i + 1 ] )
				base::swap ( xs [ i ], xs [ i + 1 ] );

			if ( ys [ i ] > ys [ i + 1 ] )
				base::swap ( ys [ i ], ys [ i + 1 ] );

		}

	}

	result.x = xs [ 1 ];
	result.y = ys [ 1 ];

	return result;

}

render::h264_vector render::h264_decode_skip_vector ( const h264_decoder& decoder, int32_t mbx, int32_t mby ) {

	h264_slot a = h264_decode_slot ( decoder, mbx - 1, mby );
	h264_slot b = h264_decode_slot ( decoder, mbx, mby - 1 );
	bool zero = !a.available || !b.available || ( a.reference == 0 && a.vector.x == 0 && a.vector.y == 0 ) || ( b.reference == 0 && b.vector.x == 0 && b.vector.y == 0 );

	return zero ? h264_vector ( ) : h264_decode_predictor ( decoder, mbx, mby );

}

void render::h264_decode_motion ( h264_decoder& decoder, int32_t mbx, int32_t mby, h264_vector vector ) {

	int32_t width = decoder.columns * 16;
	int32_t height = decoder.rows * 16;

	for ( int32_t y = 0; y < 16; y++ ) {

		for ( int32_t x = 0; x < 16; x++ ) {

			int32_t sx = base::clamp ( mbx * 16 + x + ( vector.x >> 2 ), 0, width - 1 );
			int32_t sy = base::clamp ( mby * 16 + y + ( vector.y >> 2 ), 0, height - 1 );

			decoder.luma [ static_cast < size_t > ( ( mby * 16 + y ) * width + mbx * 16 + x ) ] = decoder.past_luma [ static_cast < size_t > ( sy * width + sx ) ];

		}

	}

	int32_t half_width = width / 2;
	int32_t half_height = height / 2;
	int32_t fx = vector.x & 7;
	int32_t fy = vector.y & 7;

	for ( int32_t plane = 0; plane < 2; plane++ ) {

		base::list < uint8_t >& target = plane ? decoder.red : decoder.blue;
		const base::list < uint8_t >& source = plane ? decoder.past_red : decoder.past_blue;

		for ( int32_t y = 0; y < 8; y++ ) {

			for ( int32_t x = 0; x < 8; x++ ) {

				int32_t ix = mbx * 8 + ( vector.x >> 3 ) + x;
				int32_t iy = mby * 8 + ( vector.y >> 3 ) + y;
				int32_t xa = base::clamp ( ix, 0, half_width - 1 );
				int32_t xb = base::clamp ( ix + 1, 0, half_width - 1 );
				int32_t ya = base::clamp ( iy, 0, half_height - 1 );
				int32_t yb = base::clamp ( iy + 1, 0, half_height - 1 );
				int32_t sa = source [ static_cast < size_t > ( ya * half_width + xa ) ];
				int32_t sb = source [ static_cast < size_t > ( ya * half_width + xb ) ];
				int32_t sc = source [ static_cast < size_t > ( yb * half_width + xa ) ];
				int32_t sd = source [ static_cast < size_t > ( yb * half_width + xb ) ];
				int32_t value = ( ( 8 - fx ) * ( 8 - fy ) * sa + fx * ( 8 - fy ) * sb + ( 8 - fx ) * fy * sc + fx * fy * sd + 32 ) >> 6;

				target [ static_cast < size_t > ( ( mby * 8 + y ) * half_width + mbx * 8 + x ) ] = static_cast < uint8_t > ( value );

			}

		}

	}

}

bool render::h264_decode_luma_intra ( h264_decoder& decoder, int32_t mbx, int32_t mby, int32_t mode ) {

	int32_t width = decoder.columns * 16;
	bool top = mby > 0;
	bool left = mbx > 0;
	uint8_t* picture = decoder.luma.data ( );

	auto p = [ & ] ( int32_t x, int32_t y ) {

		return static_cast < int32_t > ( picture [ ( mby * 16 + y ) * width + mbx * 16 + x ] );

	};

	int32_t out [ 16 ] [ 16 ];

	if ( mode == 0 ) {

		if ( !top )
			return false;

		for ( int32_t y = 0; y < 16; y++ )
			for ( int32_t x = 0; x < 16; x++ )
				out [ y ] [ x ] = p ( x, -1 );

	} else if ( mode == 1 ) {

		if ( !left )
			return false;

		for ( int32_t y = 0; y < 16; y++ )
			for ( int32_t x = 0; x < 16; x++ )
				out [ y ] [ x ] = p ( -1, y );

	} else if ( mode == 2 ) {

		int32_t value = 128;
		int32_t sum_top = 0;
		int32_t sum_left = 0;

		for ( int32_t i = 0; i < 16; i++ ) {

			sum_top += top ? p ( i, -1 ) : 0;
			sum_left += left ? p ( -1, i ) : 0;

		}

		if ( top && left )
			value = ( sum_top + sum_left + 16 ) >> 5;
		else if ( left )
			value = ( sum_left + 8 ) >> 4;
		else if ( top )
			value = ( sum_top + 8 ) >> 4;

		for ( int32_t y = 0; y < 16; y++ )
			for ( int32_t x = 0; x < 16; x++ )
				out [ y ] [ x ] = value;

	} else {

		if ( !top || !left )
			return false;

		int32_t h = 0;
		int32_t v = 0;

		for ( int32_t i = 0; i <= 7; i++ ) {

			h += ( i + 1 ) * ( p ( 8 + i, -1 ) - p ( 6 - i, -1 ) );
			v += ( i + 1 ) * ( p ( -1, 8 + i ) - p ( -1, 6 - i ) );

		}

		int32_t a = 16 * ( p ( -1, 15 ) + p ( 15, -1 ) );
		int32_t b = ( 5 * h + 32 ) >> 6;
		int32_t c = ( 5 * v + 32 ) >> 6;

		for ( int32_t y = 0; y < 16; y++ )
			for ( int32_t x = 0; x < 16; x++ )
				out [ y ] [ x ] = base::clamp ( ( a + b * ( x - 7 ) + c * ( y - 7 ) + 16 ) >> 5, 0, 255 );

	}

	for ( int32_t y = 0; y < 16; y++ )
		for ( int32_t x = 0; x < 16; x++ )
			picture [ ( mby * 16 + y ) * width + mbx * 16 + x ] = static_cast < uint8_t > ( out [ y ] [ x ] );

	return true;

}

bool render::h264_decode_chroma_intra ( h264_decoder& decoder, int32_t mbx, int32_t mby, int32_t mode ) {

	int32_t width = decoder.columns * 8;
	bool top = mby > 0;
	bool left = mbx > 0;

	if ( ( mode == 1 && !left ) || ( mode == 2 && !top ) || ( mode == 3 && ( !left || !top ) ) || mode > 3 )
		return false;

	for ( int32_t plane = 0; plane < 2; plane++ ) {

		uint8_t* picture = plane ? decoder.red.data ( ) : decoder.blue.data ( );

		auto p = [ & ] ( int32_t x, int32_t y ) {

			return static_cast < int32_t > ( picture [ ( mby * 8 + y ) * width + mbx * 8 + x ] );

		};

		int32_t out [ 8 ] [ 8 ];

		if ( mode == 0 ) {

			for ( int32_t part = 0; part < 4; part++ ) {

				int32_t xo = ( part & 1 ) * 4;
				int32_t yo = ( part >> 1 ) * 4;
				int32_t sum_top = 0;
				int32_t sum_left = 0;
				int32_t value = 128;

				for ( int32_t i = 0; i < 4; i++ ) {

					sum_top += top ? p ( xo + i, -1 ) : 0;
					sum_left += left ? p ( -1, yo + i ) : 0;

				}

				bool corner = ( xo == 0 && yo == 0 ) || ( xo > 0 && yo > 0 );

				if ( corner ) {

					if ( top && left )
						value = ( sum_top + sum_left + 4 ) >> 3;
					else if ( left )
						value = ( sum_left + 2 ) >> 2;
					else if ( top )
						value = ( sum_top + 2 ) >> 2;

				} else if ( xo > 0 ) {

					if ( top )
						value = ( sum_top + 2 ) >> 2;
					else if ( left )
						value = ( sum_left + 2 ) >> 2;

				} else {

					if ( left )
						value = ( sum_left + 2 ) >> 2;
					else if ( top )
						value = ( sum_top + 2 ) >> 2;

				}

				for ( int32_t y = 0; y < 4; y++ )
					for ( int32_t x = 0; x < 4; x++ )
						out [ yo + y ] [ xo + x ] = value;

			}

		} else if ( mode == 1 ) {

			for ( int32_t y = 0; y < 8; y++ )
				for ( int32_t x = 0; x < 8; x++ )
					out [ y ] [ x ] = p ( -1, y );

		} else if ( mode == 2 ) {

			for ( int32_t y = 0; y < 8; y++ )
				for ( int32_t x = 0; x < 8; x++ )
					out [ y ] [ x ] = p ( x, -1 );

		} else {

			int32_t h = 0;
			int32_t v = 0;

			for ( int32_t i = 0; i <= 3; i++ ) {

				h += ( i + 1 ) * ( p ( 4 + i, -1 ) - p ( 2 - i, -1 ) );
				v += ( i + 1 ) * ( p ( -1, 4 + i ) - p ( -1, 2 - i ) );

			}

			int32_t a = 16 * ( p ( -1, 7 ) + p ( 7, -1 ) );
			int32_t b = ( 34 * h + 32 ) >> 6;
			int32_t c = ( 34 * v + 32 ) >> 6;

			for ( int32_t y = 0; y < 8; y++ )
				for ( int32_t x = 0; x < 8; x++ )
					out [ y ] [ x ] = base::clamp ( ( a + b * ( x - 3 ) + c * ( y - 3 ) + 16 ) >> 5, 0, 255 );

		}

		for ( int32_t y = 0; y < 8; y++ )
			for ( int32_t x = 0; x < 8; x++ )
				picture [ ( mby * 8 + y ) * width + mbx * 8 + x ] = static_cast < uint8_t > ( out [ y ] [ x ] );

	}

	return true;

}

bool render::h264_decode_chroma ( h264_decoder& decoder, h264_reader& reader, int32_t mbx, int32_t mby, int32_t pattern ) {

	int32_t index = base::clamp ( decoder.qp + decoder.chroma_offset, 0, 51 );
	int32_t qp = index < 30 ? index : h264_spec_chroma_qp [ index - 30 ];
	int32_t dc [ 2 ] [ 4 ] = { };
	int32_t ac [ 2 ] [ 4 ] [ 16 ] = { };
	int32_t stride = decoder.columns * 2;
	int32_t width = decoder.columns * 8;

	if ( pattern > 2 )
		return false;

	if ( pattern != 0 ) {

		for ( int32_t plane = 0; plane < 2; plane++ ) {

			int32_t total = 0;

			if ( !h264_decode_residual ( decoder, reader, -1, 0, 4, dc [ plane ], total ) )
				return false;

		}

	}

	for ( int32_t plane = 0; plane < 2; plane++ ) {

		base::list < uint8_t >& totals = plane ? decoder.red_totals : decoder.blue_totals;

		for ( int32_t part = 0; part < 4; part++ ) {

			int32_t gx = mbx * 2 + ( part & 1 );
			int32_t gy = mby * 2 + ( part >> 1 );
			int32_t total = 0;

			if ( pattern == 2 && !h264_decode_residual ( decoder, reader, h264_decode_total ( decoder, totals, stride, gx, gy ), 1, 15, ac [ plane ] [ part ], total ) )
				return false;

			totals [ static_cast < size_t > ( gy * stride + gx ) ] = static_cast < uint8_t > ( total );

		}

	}

	for ( int32_t plane = 0; plane < 2; plane++ ) {

		uint8_t* picture = plane ? decoder.red.data ( ) : decoder.blue.data ( );
		int32_t c [ 2 ] [ 2 ] = { { dc [ plane ] [ 0 ], dc [ plane ] [ 1 ] }, { dc [ plane ] [ 2 ], dc [ plane ] [ 3 ] } };
		int32_t f [ 2 ] [ 2 ];
		int32_t scale = 16 * h264_spec_norm [ qp % 6 ] [ 0 ];

		f [ 0 ] [ 0 ] = c [ 0 ] [ 0 ] + c [ 0 ] [ 1 ] + c [ 1 ] [ 0 ] + c [ 1 ] [ 1 ];
		f [ 0 ] [ 1 ] = c [ 0 ] [ 0 ] - c [ 0 ] [ 1 ] + c [ 1 ] [ 0 ] - c [ 1 ] [ 1 ];
		f [ 1 ] [ 0 ] = c [ 0 ] [ 0 ] + c [ 0 ] [ 1 ] - c [ 1 ] [ 0 ] - c [ 1 ] [ 1 ];
		f [ 1 ] [ 1 ] = c [ 0 ] [ 0 ] - c [ 0 ] [ 1 ] - c [ 1 ] [ 0 ] + c [ 1 ] [ 1 ];

		for ( int32_t part = 0; part < 4; part++ ) {

			int32_t xo = ( part & 1 ) * 4;
			int32_t yo = ( part >> 1 ) * 4;
			int32_t value = ( ( f [ part >> 1 ] [ part & 1 ] * scale ) * ( 1 << ( qp / 6 ) ) ) >> 5;
			int32_t residual [ 16 ];

			h264_decode_inverse ( ac [ plane ] [ part ], qp, true, value, residual );

			for ( int32_t y = 0; y < 4; y++ ) {

				for ( int32_t x = 0; x < 4; x++ ) {

					uint8_t& sample = picture [ ( mby * 8 + yo + y ) * width + mbx * 8 + xo + x ];

					sample = static_cast < uint8_t > ( base::clamp ( static_cast < int32_t > ( sample ) + residual [ y * 4 + x ], 0, 255 ) );

				}

			}

		}

	}

	return true;

}

bool render::h264_decode_macroblock ( h264_decoder& decoder, h264_reader& reader, int32_t mbx, int32_t mby, bool predicted ) {

	uint32_t type = h264_read_ue ( reader );
	size_t at = static_cast < size_t > ( mby * decoder.columns + mbx );
	int32_t stride = decoder.columns * 4;
	int32_t width = decoder.columns * 16;
	uint8_t* picture = decoder.luma.data ( );

	auto add_block = [ & ] ( int32_t bx, int32_t by, const int32_t* residual ) {

		for ( int32_t y = 0; y < 4; y++ ) {

			for ( int32_t x = 0; x < 4; x++ ) {

				uint8_t& sample = picture [ ( mby * 16 + by * 4 + y ) * width + mbx * 16 + bx * 4 + x ];

				sample = static_cast < uint8_t > ( base::clamp ( static_cast < int32_t > ( sample ) + residual [ y * 4 + x ], 0, 255 ) );

			}

		}

	};

	if ( predicted && type < 5 ) {

		if ( type != 0 ) {

			decoder.problem = L"only P_L0_16x16 partitions are read";

			return false;

		}

		h264_vector vector = h264_decode_predictor ( decoder, mbx, mby );

		vector.x += h264_read_se ( reader );
		vector.y += h264_read_se ( reader );

		uint32_t code = h264_read_ue ( reader );

		if ( code > 47 || ( vector.x & 3 ) || ( vector.y & 3 ) ) {

			decoder.problem = L"a coded block pattern or sub-pel vector is out of range";

			return false;

		}

		int32_t pattern = h264_spec_patterns [ code ] [ 1 ];

		if ( pattern != 0 )
			decoder.qp = ( decoder.qp + h264_read_se ( reader ) + 52 ) % 52;

		decoder.kinds [ at ] = 0;
		decoder.vectors [ at ] = vector;
		h264_decode_motion ( decoder, mbx, mby, vector );

		for ( int32_t index = 0; index < 16; index++ ) {

			int32_t bx = ( ( index >> 2 ) & 1 ) * 2 + ( index & 1 );
			int32_t by = ( index >> 3 ) * 2 + ( ( index >> 1 ) & 1 );
			int32_t gx = mbx * 4 + bx;
			int32_t gy = mby * 4 + by;
			int32_t levels [ 16 ] = { };
			int32_t total = 0;

			if ( pattern & ( 1 << ( index >> 2 ) ) ) {

				if ( !h264_decode_residual ( decoder, reader, h264_decode_total ( decoder, decoder.luma_totals, stride, gx, gy ), 0, 16, levels, total ) )
					return false;

				int32_t residual [ 16 ];

				h264_decode_inverse ( levels, decoder.qp, false, 0, residual );
				add_block ( bx, by, residual );

			}

			decoder.luma_totals [ static_cast < size_t > ( gy * stride + gx ) ] = static_cast < uint8_t > ( total );

		}

		decoder.inter_count++;

		return h264_decode_chroma ( decoder, reader, mbx, mby, pattern >> 4 );

	}

	if ( predicted )
		type -= 5;

	if ( type == 25 ) {

		while ( reader.position % 8 != 0 )
			if ( h264_read ( reader, 1 ) != 0 )
				return false;

		for ( int32_t y = 0; y < 16; y++ )
			for ( int32_t x = 0; x < 16; x++ )
				picture [ ( mby * 16 + y ) * width + mbx * 16 + x ] = static_cast < uint8_t > ( h264_read ( reader, 8 ) );

		for ( int32_t plane = 0; plane < 2; plane++ ) {

			uint8_t* target = plane ? decoder.red.data ( ) : decoder.blue.data ( );

			for ( int32_t y = 0; y < 8; y++ )
				for ( int32_t x = 0; x < 8; x++ )
					target [ ( mby * 8 + y ) * ( width / 2 ) + mbx * 8 + x ] = static_cast < uint8_t > ( h264_read ( reader, 8 ) );

		}

		decoder.kinds [ at ] = 2;
		decoder.vectors [ at ] = h264_vector ( );

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ )
				decoder.luma_totals [ static_cast < size_t > ( ( mby * 4 + y ) * stride + mbx * 4 + x ) ] = 16;

		for ( int32_t y = 0; y < 2; y++ )
			for ( int32_t x = 0; x < 2; x++ ) {

				decoder.blue_totals [ static_cast < size_t > ( ( mby * 2 + y ) * decoder.columns * 2 + mbx * 2 + x ) ] = 16;
				decoder.red_totals [ static_cast < size_t > ( ( mby * 2 + y ) * decoder.columns * 2 + mbx * 2 + x ) ] = 16;

			}

		decoder.intra_count++;

		return !reader.broken;

	}

	if ( type == 0 || type > 25 ) {

		decoder.problem = L"only Intra 16x16 and I_PCM intra macroblocks are read";

		return false;

	}

	int32_t mode = static_cast < int32_t > ( ( type - 1 ) % 4 );
	int32_t chroma_pattern = static_cast < int32_t > ( ( ( type - 1 ) / 4 ) % 3 );
	bool luma_coded = type >= 13;
	uint32_t chroma_mode = h264_read_ue ( reader );

	decoder.qp = ( decoder.qp + h264_read_se ( reader ) + 52 ) % 52;
	decoder.kinds [ at ] = 1;
	decoder.vectors [ at ] = h264_vector ( );

	if ( !h264_decode_luma_intra ( decoder, mbx, mby, mode ) || !h264_decode_chroma_intra ( decoder, mbx, mby, static_cast < int32_t > ( chroma_mode ) ) ) {

		decoder.problem = L"an intra prediction mode needs a missing neighbour";

		return false;

	}

	int32_t dc_levels [ 16 ] = { };
	int32_t dc_total = 0;

	if ( !h264_decode_residual ( decoder, reader, h264_decode_total ( decoder, decoder.luma_totals, stride, mbx * 4, mby * 4 ), 0, 16, dc_levels, dc_total ) )
		return false;

	int32_t c [ 4 ] [ 4 ] = { };
	int32_t t [ 4 ] [ 4 ] = { };
	int32_t f [ 4 ] [ 4 ] = { };
	int32_t dc [ 4 ] [ 4 ];
	const int32_t hadamard [ 4 ] [ 4 ] = { { 1, 1, 1, 1 }, { 1, 1, -1, -1 }, { 1, -1, -1, 1 }, { 1, -1, 1, -1 } };

	for ( int32_t k = 0; k < 16; k++ )
		c [ h264_spec_scan [ k ] [ 1 ] ] [ h264_spec_scan [ k ] [ 0 ] ] = dc_levels [ k ];

	for ( int32_t i = 0; i < 4; i++ )
		for ( int32_t j = 0; j < 4; j++ )
			for ( int32_t k = 0; k < 4; k++ )
				t [ i ] [ j ] += hadamard [ i ] [ k ] * c [ k ] [ j ];

	for ( int32_t i = 0; i < 4; i++ )
		for ( int32_t j = 0; j < 4; j++ )
			for ( int32_t k = 0; k < 4; k++ )
				f [ i ] [ j ] += t [ i ] [ k ] * hadamard [ k ] [ j ];

	int32_t scale = 16 * h264_spec_norm [ decoder.qp % 6 ] [ 0 ];

	for ( int32_t i = 0; i < 4; i++ ) {

		for ( int32_t j = 0; j < 4; j++ ) {

			if ( decoder.qp >= 36 )
				dc [ i ] [ j ] = f [ i ] [ j ] * scale * ( 1 << ( decoder.qp / 6 - 6 ) );
			else
				dc [ i ] [ j ] = ( f [ i ] [ j ] * scale + ( 1 << ( 5 - decoder.qp / 6 ) ) ) >> ( 6 - decoder.qp / 6 );

		}

	}

	for ( int32_t index = 0; index < 16; index++ ) {

		int32_t bx = ( ( index >> 2 ) & 1 ) * 2 + ( index & 1 );
		int32_t by = ( index >> 3 ) * 2 + ( ( index >> 1 ) & 1 );
		int32_t gx = mbx * 4 + bx;
		int32_t gy = mby * 4 + by;
		int32_t levels [ 16 ] = { };
		int32_t total = 0;
		int32_t residual [ 16 ];

		if ( luma_coded && !h264_decode_residual ( decoder, reader, h264_decode_total ( decoder, decoder.luma_totals, stride, gx, gy ), 1, 15, levels, total ) )
			return false;

		decoder.luma_totals [ static_cast < size_t > ( gy * stride + gx ) ] = static_cast < uint8_t > ( total );
		h264_decode_inverse ( levels, decoder.qp, true, dc [ by ] [ bx ], residual );
		add_block ( bx, by, residual );

	}

	decoder.intra_count++;

	return h264_decode_chroma ( decoder, reader, mbx, mby, chroma_pattern );

}

bool render::h264_decode_slice ( h264_decoder& decoder, h264_reader& reader, bool idr ) {

	if ( !decoder.have_sps || !decoder.have_pps ) {

		decoder.problem = L"a slice arrived before its parameter sets";

		return false;

	}

	if ( h264_read_ue ( reader ) != 0 ) {

		decoder.problem = L"only whole-picture slices are read";

		return false;

	}

	uint32_t slice_type = h264_read_ue ( reader ) % 5;

	if ( slice_type != 0 && slice_type != 2 ) {

		decoder.problem = L"only I and P slices are read";

		return false;

	}

	bool predicted = slice_type == 0;

	h264_read_ue ( reader );

	int32_t frame_num = static_cast < int32_t > ( h264_read ( reader, decoder.frame_num_bits ) );

	if ( idr ) {

		h264_read_ue ( reader );

		if ( frame_num != 0 || predicted ) {

			decoder.problem = L"an IDR slice has a nonzero frame_num or is not intra";

			return false;

		}

	} else if ( decoder.pictures == 0 || frame_num != ( ( decoder.last_frame_num + 1 ) & ( ( 1 << decoder.frame_num_bits ) - 1 ) ) ) {

		decoder.problem = L"frame_num does not follow the previous reference picture";

		return false;

	}

	decoder.last_frame_num = frame_num;

	if ( predicted ) {

		if ( h264_read ( reader, 1 ) && h264_read_ue ( reader ) != 0 ) {

			decoder.problem = L"more than one active reference";

			return false;

		}

		if ( h264_read ( reader, 1 ) ) {

			decoder.problem = L"reference list changes are not read";

			return false;

		}

	}

	if ( decoder.nal_reference != 0 ) {

		if ( idr ) {

			h264_read ( reader, 1 );
			h264_read ( reader, 1 );

		} else if ( h264_read ( reader, 1 ) ) {

			decoder.problem = L"adaptive reference marking is not read";

			return false;

		}

	}

	decoder.qp = decoder.init_qp + h264_read_se ( reader );

	if ( decoder.qp < 0 || decoder.qp > 51 ) {

		decoder.problem = L"slice QP out of range";

		return false;

	}

	if ( !decoder.deblock_control || h264_read_ue ( reader ) != 1 ) {

		decoder.problem = L"the stream asks for the loop filter, which this decoder does not run";

		return false;

	}

	int32_t total = decoder.columns * decoder.rows;
	int32_t address = 0;
	bool more = true;

	while ( more ) {

		if ( predicted ) {

			uint32_t run = h264_read_ue ( reader );

			if ( reader.broken || static_cast < int64_t > ( address ) + run > total ) {

				decoder.problem = L"a skip run passes the end of the picture";

				return false;

			}

			for ( uint32_t i = 0; i < run; i++ ) {

				int32_t mbx = address % decoder.columns;
				int32_t mby = address / decoder.columns;
				h264_vector vector = h264_decode_skip_vector ( decoder, mbx, mby );
				size_t at = static_cast < size_t > ( address );

				decoder.kinds [ at ] = 0;
				decoder.vectors [ at ] = vector;
				h264_decode_motion ( decoder, mbx, mby, vector );

				for ( int32_t y = 0; y < 4; y++ )
					for ( int32_t x = 0; x < 4; x++ )
						decoder.luma_totals [ static_cast < size_t > ( ( mby * 4 + y ) * decoder.columns * 4 + mbx * 4 + x ) ] = 0;

				for ( int32_t y = 0; y < 2; y++ )
					for ( int32_t x = 0; x < 2; x++ ) {

						decoder.blue_totals [ static_cast < size_t > ( ( mby * 2 + y ) * decoder.columns * 2 + mbx * 2 + x ) ] = 0;
						decoder.red_totals [ static_cast < size_t > ( ( mby * 2 + y ) * decoder.columns * 2 + mbx * 2 + x ) ] = 0;

					}

				decoder.skipped++;
				address++;

			}

			if ( run > 0 && !h264_more_data ( reader ) )
				break;

		}

		if ( address >= total ) {

			decoder.problem = L"macroblock data passes the end of the picture";

			return false;

		}

		if ( !h264_decode_macroblock ( decoder, reader, address % decoder.columns, address / decoder.columns, predicted ) || reader.broken ) {

			if ( !decoder.problem )
				decoder.problem = L"a macroblock failed to parse";

			return false;

		}

		address++;
		more = h264_more_data ( reader );

	}

	if ( address != total || reader.position != reader.limit ) {

		decoder.problem = L"the slice did not cover the picture exactly";

		return false;

	}

	decoder.past_luma.swap ( decoder.luma );
	decoder.past_blue.swap ( decoder.blue );
	decoder.past_red.swap ( decoder.red );
	decoder.pictures++;

	return true;

}

bool render::h264_decode_nal ( h264_decoder& decoder, const uint8_t* nal, int32_t size, bool& picture ) {

	picture = false;

	if ( size < 2 || ( nal [ 0 ] & 0x80 ) ) {

		decoder.problem = L"a NAL unit is empty or has the forbidden bit";

		return false;

	}

	int32_t kind = nal [ 0 ] & 31;
	int32_t zeros = 0;

	decoder.nal_reference = ( nal [ 0 ] >> 5 ) & 3;
	decoder.rbsp.clear ( );

	for ( int32_t i = 1; i < size; i++ ) {

		uint8_t value = nal [ i ];

		if ( zeros >= 2 && value == 3 ) {

			zeros = 0;

			continue;

		}

		if ( zeros >= 2 && value < 3 ) {

			decoder.problem = L"a NAL unit holds a start code prefix";

			return false;

		}

		decoder.rbsp.push ( value );
		zeros = value == 0 ? zeros + 1 : 0;

	}

	int32_t last = decoder.rbsp.count ( ) - 1;

	while ( last >= 0 && decoder.rbsp [ static_cast < size_t > ( last ) ] == 0 )
		last--;

	if ( last < 0 ) {

		decoder.problem = L"a NAL unit has no stop bit";

		return false;

	}

	int32_t bit = 0;

	while ( !( ( decoder.rbsp [ static_cast < size_t > ( last ) ] >> bit ) & 1 ) )
		bit++;

	h264_reader reader;

	reader.data = decoder.rbsp.data ( );
	reader.size = decoder.rbsp.count ( );
	reader.limit = static_cast < int64_t > ( last ) * 8 + ( 7 - bit );

	if ( kind == 7 )
		return h264_decode_sps ( decoder, reader );

	if ( kind == 8 )
		return h264_decode_pps ( decoder, reader );

	if ( kind == 5 || kind == 1 ) {

		if ( kind == 1 && decoder.nal_reference == 0 ) {

			decoder.problem = L"a P picture is not marked as a reference";

			return false;

		}

		picture = h264_decode_slice ( decoder, reader, kind == 5 );

		return picture;

	}

	return true;

}

#endif