#include "assets/bc6h/bc6h.h"
#include "assets/bcn/bcn.h"
#include "assets/texture/texture.h"

const assets::bc6h_mode assets::bc6h_modes [ 14 ] = {
	{ 0x00, 2, true, 10, { 5, 5, 5 }, 20, { { 7, 4, 4 }, { 8, 4, 4 }, { 11, 4, 4 }, { 0, 0, 9 }, { 1, 0, 9 }, { 2, 0, 9 }, { 3, 0, 4 }, { 10, 4, 4 }, { 7, 0, 3 }, { 4, 0, 4 }, { 11, 0, 0 }, { 10, 0, 3 }, { 5, 0, 4 }, { 11, 1, 1 }, { 8, 0, 3 }, { 6, 0, 4 }, { 11, 2, 2 }, { 9, 0, 4 }, { 11, 3, 3 }, { 12, 0, 4 } } },
	{ 0x01, 2, true, 7, { 6, 6, 6 }, 24, { { 7, 5, 5 }, { 10, 4, 4 }, { 10, 5, 5 }, { 0, 0, 6 }, { 11, 0, 0 }, { 11, 1, 1 }, { 8, 4, 4 }, { 1, 0, 6 }, { 8, 5, 5 }, { 11, 2, 2 }, { 7, 4, 4 }, { 2, 0, 6 }, { 11, 3, 3 }, { 11, 5, 5 }, { 11, 4, 4 }, { 3, 0, 5 }, { 7, 0, 3 }, { 4, 0, 5 }, { 10, 0, 3 }, { 5, 0, 5 }, { 8, 0, 3 }, { 6, 0, 5 }, { 9, 0, 5 }, { 12, 0, 4 } } },
	{ 0x02, 2, true, 11, { 5, 4, 4 }, 19, { { 0, 0, 9 }, { 1, 0, 9 }, { 2, 0, 9 }, { 3, 0, 4 }, { 0, 10, 10 }, { 7, 0, 3 }, { 4, 0, 3 }, { 1, 10, 10 }, { 11, 0, 0 }, { 10, 0, 3 }, { 5, 0, 3 }, { 2, 10, 10 }, { 11, 1, 1 }, { 8, 0, 3 }, { 6, 0, 4 }, { 11, 2, 2 }, { 9, 0, 4 }, { 11, 3, 3 }, { 12, 0, 4 } } },
	{ 0x06, 2, true, 11, { 4, 5, 4 }, 21, { { 0, 0, 9 }, { 1, 0, 9 }, { 2, 0, 9 }, { 3, 0, 3 }, { 0, 10, 10 }, { 10, 4, 4 }, { 7, 0, 3 }, { 4, 0, 4 }, { 1, 10, 10 }, { 10, 0, 3 }, { 5, 0, 3 }, { 2, 10, 10 }, { 11, 1, 1 }, { 8, 0, 3 }, { 6, 0, 3 }, { 11, 0, 0 }, { 11, 2, 2 }, { 9, 0, 3 }, { 7, 4, 4 }, { 11, 3, 3 }, { 12, 0, 4 } } },
	{ 0x0A, 2, true, 11, { 4, 4, 5 }, 21, { { 0, 0, 9 }, { 1, 0, 9 }, { 2, 0, 9 }, { 3, 0, 3 }, { 0, 10, 10 }, { 8, 4, 4 }, { 7, 0, 3 }, { 4, 0, 3 }, { 1, 10, 10 }, { 11, 0, 0 }, { 10, 0, 3 }, { 5, 0, 4 }, { 2, 10, 10 }, { 8, 0, 3 }, { 6, 0, 3 }, { 11, 1, 1 }, { 11, 2, 2 }, { 9, 0, 3 }, { 11, 4, 4 }, { 11, 3, 3 }, { 12, 0, 4 } } },
	{ 0x0E, 2, true, 9, { 5, 5, 5 }, 20, { { 0, 0, 8 }, { 8, 4, 4 }, { 1, 0, 8 }, { 7, 4, 4 }, { 2, 0, 8 }, { 11, 4, 4 }, { 3, 0, 4 }, { 10, 4, 4 }, { 7, 0, 3 }, { 4, 0, 4 }, { 11, 0, 0 }, { 10, 0, 3 }, { 5, 0, 4 }, { 11, 1, 1 }, { 8, 0, 3 }, { 6, 0, 4 }, { 11, 2, 2 }, { 9, 0, 4 }, { 11, 3, 3 }, { 12, 0, 4 } } },
	{ 0x12, 2, true, 8, { 6, 5, 5 }, 20, { { 0, 0, 7 }, { 10, 4, 4 }, { 8, 4, 4 }, { 1, 0, 7 }, { 11, 2, 2 }, { 7, 4, 4 }, { 2, 0, 7 }, { 11, 3, 3 }, { 11, 4, 4 }, { 3, 0, 5 }, { 7, 0, 3 }, { 4, 0, 4 }, { 11, 0, 0 }, { 10, 0, 3 }, { 5, 0, 4 }, { 11, 1, 1 }, { 8, 0, 3 }, { 6, 0, 5 }, { 9, 0, 5 }, { 12, 0, 4 } } },
	{ 0x16, 2, true, 8, { 5, 6, 5 }, 22, { { 0, 0, 7 }, { 11, 0, 0 }, { 8, 4, 4 }, { 1, 0, 7 }, { 7, 5, 5 }, { 7, 4, 4 }, { 2, 0, 7 }, { 10, 5, 5 }, { 11, 4, 4 }, { 3, 0, 4 }, { 10, 4, 4 }, { 7, 0, 3 }, { 4, 0, 5 }, { 10, 0, 3 }, { 5, 0, 4 }, { 11, 1, 1 }, { 8, 0, 3 }, { 6, 0, 4 }, { 11, 2, 2 }, { 9, 0, 4 }, { 11, 3, 3 }, { 12, 0, 4 } } },
	{ 0x1A, 2, true, 8, { 5, 5, 6 }, 22, { { 0, 0, 7 }, { 11, 1, 1 }, { 8, 4, 4 }, { 1, 0, 7 }, { 8, 5, 5 }, { 7, 4, 4 }, { 2, 0, 7 }, { 11, 5, 5 }, { 11, 4, 4 }, { 3, 0, 4 }, { 10, 4, 4 }, { 7, 0, 3 }, { 4, 0, 4 }, { 11, 0, 0 }, { 10, 0, 3 }, { 5, 0, 5 }, { 8, 0, 3 }, { 6, 0, 4 }, { 11, 2, 2 }, { 9, 0, 4 }, { 11, 3, 3 }, { 12, 0, 4 } } },
	{ 0x1E, 2, false, 6, { 6, 6, 6 }, 24, { { 0, 0, 5 }, { 10, 4, 4 }, { 11, 0, 0 }, { 11, 1, 1 }, { 8, 4, 4 }, { 1, 0, 5 }, { 7, 5, 5 }, { 8, 5, 5 }, { 11, 2, 2 }, { 7, 4, 4 }, { 2, 0, 5 }, { 10, 5, 5 }, { 11, 3, 3 }, { 11, 5, 5 }, { 11, 4, 4 }, { 3, 0, 5 }, { 7, 0, 3 }, { 4, 0, 5 }, { 10, 0, 3 }, { 5, 0, 5 }, { 8, 0, 3 }, { 6, 0, 5 }, { 9, 0, 5 }, { 12, 0, 4 } } },
	{ 0x03, 1, false, 10, { 10, 10, 10 }, 6, { { 0, 0, 9 }, { 1, 0, 9 }, { 2, 0, 9 }, { 3, 0, 9 }, { 4, 0, 9 }, { 5, 0, 9 } } },
	{ 0x07, 1, true, 11, { 9, 9, 9 }, 9, { { 0, 0, 9 }, { 1, 0, 9 }, { 2, 0, 9 }, { 3, 0, 8 }, { 0, 10, 10 }, { 4, 0, 8 }, { 1, 10, 10 }, { 5, 0, 8 }, { 2, 10, 10 } } },
	{ 0x0B, 1, true, 12, { 8, 8, 8 }, 9, { { 0, 0, 9 }, { 1, 0, 9 }, { 2, 0, 9 }, { 3, 0, 7 }, { 0, 11, 10 }, { 4, 0, 7 }, { 1, 11, 10 }, { 5, 0, 7 }, { 2, 11, 10 } } },
	{ 0x0F, 1, true, 16, { 4, 4, 4 }, 9, { { 0, 0, 9 }, { 1, 0, 9 }, { 2, 0, 9 }, { 3, 0, 3 }, { 0, 15, 10 }, { 4, 0, 3 }, { 1, 15, 10 }, { 5, 0, 3 }, { 2, 15, 10 } } }
};

int32_t assets::bc6h_sign_extend ( int32_t value, int32_t bits ) {

	if ( bits <= 0 || bits >= 32 )
		return value;

	int32_t shift = 32 - bits;

	return static_cast < int32_t > ( static_cast < uint32_t > ( value ) << shift ) >> shift;

}

int32_t assets::bc6h_unquantize ( int32_t value, int32_t bits, bool is_signed ) {

	if ( !is_signed ) {

		if ( bits >= 15 )
			return value;

		if ( value == 0 )
			return 0;

		if ( value == ( 1 << bits ) - 1 )
			return 0xFFFF;

		return ( ( value << 15 ) + 0x4000 ) >> ( bits - 1 );

	}

	if ( bits >= 16 )
		return value;

	bool negative = value < 0;
	int32_t magnitude = negative ? -value : value;
	int32_t result = 0;

	if ( magnitude == 0 )
		result = 0;
	else if ( magnitude >= ( 1 << ( bits - 1 ) ) - 1 )
		result = 0x7FFF;
	else
		result = ( ( magnitude << 15 ) + 0x4000 ) >> ( bits - 1 );

	return negative ? -result : result;

}

float assets::bc6h_finish ( int32_t value, bool is_signed ) {

	if ( !is_signed )
		return half_bits_to_float ( static_cast < uint32_t > ( ( value * 31 ) >> 6 ) & 0x7FFF );

	if ( value < 0 )
		return half_bits_to_float ( 0x8000 | ( static_cast < uint32_t > ( ( -value * 31 ) >> 5 ) & 0x7FFF ) );

	return half_bits_to_float ( static_cast < uint32_t > ( ( value * 31 ) >> 5 ) & 0x7FFF );

}

void assets::decode_bc6h_block ( const uint8_t* block, float* rgba, bool is_signed ) {

	bit_reader reader;

	reader.data = block;
	reader.at = 0;

	uint32_t code = read_bits ( reader, 2 );

	if ( code & 2 )
		code |= read_bits ( reader, 3 ) << 2;

	const bc6h_mode* mode = nullptr;

	for ( int32_t i = 0; i < 14; i++ ) {

		if ( bc6h_modes [ i ].code == code )
			mode = &bc6h_modes [ i ];

	}

	for ( int32_t i = 0; i < 64; i++ )
		rgba [ i ] = i % 4 == 3 ? 1.0f : 0.0f;

	if ( !mode )
		return;

	int32_t fields [ 13 ] = { };

	for ( int32_t s = 0; s < mode->segment_count; s++ ) {

		const bc6h_segment& segment = mode->segments [ s ];
		int32_t step = segment.last >= segment.first ? 1 : -1;

		for ( int32_t bit = segment.first; ; bit += step ) {

			fields [ segment.field ] |= static_cast < int32_t > ( read_bits ( reader, 1 ) ) << bit;

			if ( bit == segment.last )
				break;

		}

	}

	int32_t endpoints [ 4 ] [ 3 ];
	int32_t count = mode->regions * 2;
	int32_t mask = ( 1 << mode->endpoint_bits ) - 1;

	for ( int32_t e = 0; e < 4; e++ ) {

		for ( int32_t c = 0; c < 3; c++ )
			endpoints [ e ] [ c ] = fields [ e * 3 + c ];

	}

	if ( is_signed ) {

		for ( int32_t c = 0; c < 3; c++ )
			endpoints [ 0 ] [ c ] = bc6h_sign_extend ( endpoints [ 0 ] [ c ], mode->endpoint_bits );

	}

	for ( int32_t e = 1; e < count; e++ ) {

		for ( int32_t c = 0; c < 3; c++ ) {

			if ( mode->transformed ) {

				int32_t delta = bc6h_sign_extend ( endpoints [ e ] [ c ], mode->delta_bits [ c ] );

				endpoints [ e ] [ c ] = ( endpoints [ 0 ] [ c ] + delta ) & mask;

			}

			if ( is_signed )
				endpoints [ e ] [ c ] = bc6h_sign_extend ( endpoints [ e ] [ c ], mode->endpoint_bits );

		}

	}

	for ( int32_t e = 0; e < count; e++ ) {

		for ( int32_t c = 0; c < 3; c++ )
			endpoints [ e ] [ c ] = bc6h_unquantize ( endpoints [ e ] [ c ], mode->endpoint_bits, is_signed );

	}

	int32_t partition = fields [ 12 ] & 31;

	reader.at = mode->regions == 2 ? 82 : 65;

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t region = mode->regions == 2 ? ( bc7_partition_two [ partition ] >> i ) & 1 : 0;
		bool anchor = i == 0 || ( mode->regions == 2 && i == bc7_anchor_two [ partition ] );
		int32_t index_bits = mode->regions == 2 ? 3 : 4;
		int32_t index = static_cast < int32_t > ( read_bits ( reader, anchor ? index_bits - 1 : index_bits ) );
		int32_t weight = index_bits == 3 ? bc7_weights_three [ index ] : bc7_weights_four [ index ];

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t a = endpoints [ region * 2 ] [ c ];
			int32_t b = endpoints [ region * 2 + 1 ] [ c ];
			int32_t value = ( a * ( 64 - weight ) + b * weight + 32 ) >> 6;

			rgba [ i * 4 + c ] = bc6h_finish ( value, is_signed );

		}

	}

}