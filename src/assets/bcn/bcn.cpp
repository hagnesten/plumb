#include "assets/bcn/bcn.h"

const uint16_t assets::bc7_partition_two [ 64 ] = {
	0xCCCC, 0x8888, 0xEEEE, 0xECC8, 0xC880, 0xFEEC, 0xFEC8, 0xEC80, 0xC800, 0xFFEC, 0xFE80, 0xE800, 0xFFE8, 0xFF00, 0xFFF0, 0xF000,
	0xF710, 0x008E, 0x7100, 0x08CE, 0x008C, 0x7310, 0x3100, 0x8CCE, 0x088C, 0x3110, 0x6666, 0x366C, 0x17E8, 0x0FF0, 0x718E, 0x399C,
	0xAAAA, 0xF0F0, 0x5A5A, 0x33CC, 0x3C3C, 0x55AA, 0x9696, 0xA55A, 0x73CE, 0x13C8, 0x324C, 0x3BDC, 0x6996, 0xC33C, 0x9966, 0x0660,
	0x0272, 0x04E4, 0x4E40, 0x2720, 0xC936, 0x936C, 0x39C6, 0x639C, 0x9336, 0x9CC6, 0x817E, 0xE718, 0xCCF0, 0x0FCC, 0x7744, 0xEE22
};

const uint8_t assets::bc7_partition_three [ 64 ] [ 16 ] = {
	{ 0, 0, 1, 1, 0, 0, 1, 1, 0, 2, 2, 1, 2, 2, 2, 2 }, { 0, 0, 0, 1, 0, 0, 1, 1, 2, 2, 1, 1, 2, 2, 2, 1 },
	{ 0, 0, 0, 0, 2, 0, 0, 1, 2, 2, 1, 1, 2, 2, 1, 1 }, { 0, 2, 2, 2, 0, 0, 2, 2, 0, 0, 1, 1, 0, 1, 1, 1 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 1, 1, 2, 2 }, { 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 2, 2, 0, 0, 2, 2 },
	{ 0, 0, 2, 2, 0, 0, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1 }, { 0, 0, 1, 1, 0, 0, 1, 1, 2, 2, 1, 1, 2, 2, 1, 1 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2 }, { 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2 },
	{ 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2 }, { 0, 0, 1, 2, 0, 0, 1, 2, 0, 0, 1, 2, 0, 0, 1, 2 },
	{ 0, 1, 1, 2, 0, 1, 1, 2, 0, 1, 1, 2, 0, 1, 1, 2 }, { 0, 1, 2, 2, 0, 1, 2, 2, 0, 1, 2, 2, 0, 1, 2, 2 },
	{ 0, 0, 1, 1, 0, 1, 1, 2, 1, 1, 2, 2, 1, 2, 2, 2 }, { 0, 0, 1, 1, 2, 0, 0, 1, 2, 2, 0, 0, 2, 2, 2, 0 },
	{ 0, 0, 0, 1, 0, 0, 1, 1, 0, 1, 1, 2, 1, 1, 2, 2 }, { 0, 1, 1, 1, 0, 0, 1, 1, 2, 0, 0, 1, 2, 2, 0, 0 },
	{ 0, 0, 0, 0, 1, 1, 2, 2, 1, 1, 2, 2, 1, 1, 2, 2 }, { 0, 0, 2, 2, 0, 0, 2, 2, 0, 0, 2, 2, 1, 1, 1, 1 },
	{ 0, 1, 1, 1, 0, 1, 1, 1, 0, 2, 2, 2, 0, 2, 2, 2 }, { 0, 0, 0, 1, 0, 0, 0, 1, 2, 2, 2, 1, 2, 2, 2, 1 },
	{ 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 2, 2, 0, 1, 2, 2 }, { 0, 0, 0, 0, 1, 1, 0, 0, 2, 2, 1, 0, 2, 2, 1, 0 },
	{ 0, 1, 2, 2, 0, 1, 2, 2, 0, 0, 1, 1, 0, 0, 0, 0 }, { 0, 0, 1, 2, 0, 0, 1, 2, 1, 1, 2, 2, 2, 2, 2, 2 },
	{ 0, 1, 1, 0, 1, 2, 2, 1, 1, 2, 2, 1, 0, 1, 1, 0 }, { 0, 0, 0, 0, 0, 1, 1, 0, 1, 2, 2, 1, 1, 2, 2, 1 },
	{ 0, 0, 2, 2, 1, 1, 0, 2, 1, 1, 0, 2, 0, 0, 2, 2 }, { 0, 1, 1, 0, 0, 1, 1, 0, 2, 0, 0, 2, 2, 2, 2, 2 },
	{ 0, 0, 1, 1, 0, 1, 2, 2, 0, 1, 2, 2, 0, 0, 1, 1 }, { 0, 0, 0, 0, 2, 0, 0, 0, 2, 2, 1, 1, 2, 2, 2, 1 },
	{ 0, 0, 0, 0, 0, 0, 0, 2, 1, 1, 2, 2, 1, 2, 2, 2 }, { 0, 2, 2, 2, 0, 0, 2, 2, 0, 0, 1, 2, 0, 0, 1, 1 },
	{ 0, 0, 1, 1, 0, 0, 1, 2, 0, 0, 2, 2, 0, 2, 2, 2 }, { 0, 1, 2, 0, 0, 1, 2, 0, 0, 1, 2, 0, 0, 1, 2, 0 },
	{ 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 0, 0, 0, 0 }, { 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0 },
	{ 0, 1, 2, 0, 2, 0, 1, 2, 1, 2, 0, 1, 0, 1, 2, 0 }, { 0, 0, 1, 1, 2, 2, 0, 0, 1, 1, 2, 2, 0, 0, 1, 1 },
	{ 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 0, 0, 0, 0, 1, 1 }, { 0, 1, 0, 1, 0, 1, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 2, 1, 2, 1, 2, 1 }, { 0, 0, 2, 2, 1, 1, 2, 2, 0, 0, 2, 2, 1, 1, 2, 2 },
	{ 0, 0, 2, 2, 0, 0, 1, 1, 0, 0, 2, 2, 0, 0, 1, 1 }, { 0, 2, 2, 0, 1, 2, 2, 1, 0, 2, 2, 0, 1, 2, 2, 1 },
	{ 0, 1, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 0, 1, 0, 1 }, { 0, 0, 0, 0, 2, 1, 2, 1, 2, 1, 2, 1, 2, 1, 2, 1 },
	{ 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 2, 2, 2, 2 }, { 0, 2, 2, 2, 0, 1, 1, 1, 0, 2, 2, 2, 0, 1, 1, 1 },
	{ 0, 0, 0, 2, 1, 1, 1, 2, 0, 0, 0, 2, 1, 1, 1, 2 }, { 0, 0, 0, 0, 2, 1, 1, 2, 2, 1, 1, 2, 2, 1, 1, 2 },
	{ 0, 2, 2, 2, 0, 1, 1, 1, 0, 1, 1, 1, 0, 2, 2, 2 }, { 0, 0, 0, 2, 1, 1, 1, 2, 1, 1, 1, 2, 0, 0, 0, 2 },
	{ 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 2, 2, 2, 2 }, { 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 1, 2, 2, 1, 1, 2 },
	{ 0, 1, 1, 0, 0, 1, 1, 0, 2, 2, 2, 2, 2, 2, 2, 2 }, { 0, 0, 2, 2, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 2, 2 },
	{ 0, 0, 2, 2, 1, 1, 2, 2, 1, 1, 2, 2, 0, 0, 2, 2 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 1, 2 },
	{ 0, 0, 0, 2, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 1 }, { 0, 2, 2, 2, 1, 2, 2, 2, 0, 2, 2, 2, 1, 2, 2, 2 },
	{ 0, 1, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2 }, { 0, 1, 1, 1, 2, 0, 1, 1, 2, 2, 0, 1, 2, 2, 2, 0 }
};

const uint8_t assets::bc7_anchor_two [ 64 ] = {
	15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
	15, 2, 8, 2, 2, 8, 8, 15, 2, 8, 2, 2, 8, 8, 2, 2,
	15, 15, 6, 8, 2, 8, 15, 15, 2, 8, 2, 2, 2, 15, 15, 6,
	6, 2, 6, 8, 15, 15, 2, 2, 15, 15, 15, 15, 15, 2, 2, 15
};

const uint8_t assets::bc7_anchor_three_second [ 64 ] = {
	3, 3, 15, 15, 8, 3, 15, 15, 8, 8, 6, 6, 6, 5, 3, 3,
	3, 3, 8, 15, 3, 3, 6, 10, 5, 8, 8, 6, 8, 5, 15, 15,
	8, 15, 3, 5, 6, 10, 8, 15, 15, 3, 15, 5, 15, 15, 15, 15,
	3, 15, 5, 5, 5, 8, 5, 10, 5, 10, 8, 13, 15, 12, 3, 3
};

const uint8_t assets::bc7_anchor_three_third [ 64 ] = {
	15, 8, 8, 3, 15, 15, 3, 8, 15, 15, 15, 15, 15, 15, 15, 8,
	15, 8, 15, 3, 15, 8, 15, 8, 3, 15, 6, 10, 15, 15, 10, 8,
	15, 3, 15, 10, 10, 8, 9, 10, 6, 15, 8, 15, 3, 6, 6, 8,
	15, 3, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 3, 15, 15, 8
};

const uint8_t assets::bc7_weights_two [ 4 ] = { 0, 21, 43, 64 };

const uint8_t assets::bc7_weights_three [ 8 ] = { 0, 9, 18, 27, 37, 46, 55, 64 };

const uint8_t assets::bc7_weights_four [ 16 ] = { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 };

const assets::bc7_mode assets::bc7_modes [ 8 ] = {
	{ 3, 4, 0, 0, 4, 0, 1, 0, 3, 0 },
	{ 2, 6, 0, 0, 6, 0, 0, 1, 3, 0 },
	{ 3, 6, 0, 0, 5, 0, 0, 0, 2, 0 },
	{ 2, 6, 0, 0, 7, 0, 1, 0, 2, 0 },
	{ 1, 0, 2, 1, 5, 6, 0, 0, 2, 3 },
	{ 1, 0, 2, 0, 7, 8, 0, 0, 2, 2 },
	{ 1, 0, 0, 0, 7, 7, 1, 0, 4, 0 },
	{ 2, 6, 0, 0, 5, 5, 1, 0, 2, 0 }
};

uint32_t assets::read_bits ( bit_reader& reader, int32_t count ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t bit = reader.at + i;

		if ( bit < 128 && ( reader.data [ bit >> 3 ] >> ( bit & 7 ) ) & 1 )
			value |= 1u << i;

	}

	reader.at += count;

	return value;

}

void assets::decode_bc1_block ( const uint8_t* block, uint8_t* rgba, bool punch ) {

	uint32_t c0 = static_cast < uint32_t > ( block [ 0 ] ) | ( static_cast < uint32_t > ( block [ 1 ] ) << 8 );
	uint32_t c1 = static_cast < uint32_t > ( block [ 2 ] ) | ( static_cast < uint32_t > ( block [ 3 ] ) << 8 );
	uint8_t colors [ 4 ] [ 4 ];

	for ( int32_t i = 0; i < 2; i++ ) {

		uint32_t c = i == 0 ? c0 : c1;
		uint32_t r = ( c >> 11 ) & 31;
		uint32_t g = ( c >> 5 ) & 63;
		uint32_t b = c & 31;

		colors [ i ] [ 0 ] = static_cast < uint8_t > ( ( r << 3 ) | ( r >> 2 ) );
		colors [ i ] [ 1 ] = static_cast < uint8_t > ( ( g << 2 ) | ( g >> 4 ) );
		colors [ i ] [ 2 ] = static_cast < uint8_t > ( ( b << 3 ) | ( b >> 2 ) );
		colors [ i ] [ 3 ] = 255;

	}

	for ( int32_t k = 0; k < 3; k++ ) {

		if ( c0 > c1 || !punch ) {

			colors [ 2 ] [ k ] = static_cast < uint8_t > ( ( 2 * colors [ 0 ] [ k ] + colors [ 1 ] [ k ] + 1 ) / 3 );
			colors [ 3 ] [ k ] = static_cast < uint8_t > ( ( colors [ 0 ] [ k ] + 2 * colors [ 1 ] [ k ] + 1 ) / 3 );

		} else {

			colors [ 2 ] [ k ] = static_cast < uint8_t > ( ( colors [ 0 ] [ k ] + colors [ 1 ] [ k ] ) / 2 );
			colors [ 3 ] [ k ] = 0;

		}

	}

	colors [ 2 ] [ 3 ] = 255;
	colors [ 3 ] [ 3 ] = c0 > c1 || !punch ? 255 : 0;

	uint32_t bits = static_cast < uint32_t > ( block [ 4 ] ) | ( static_cast < uint32_t > ( block [ 5 ] ) << 8 ) | ( static_cast < uint32_t > ( block [ 6 ] ) << 16 ) | ( static_cast < uint32_t > ( block [ 7 ] ) << 24 );

	for ( int32_t i = 0; i < 16; i++ ) {

		uint32_t pick = ( bits >> ( i * 2 ) ) & 3;

		for ( int32_t k = 0; k < 4; k++ )
			rgba [ i * 4 + k ] = colors [ pick ] [ k ];

	}

}

void assets::decode_bc4_block ( const uint8_t* block, uint8_t* values, bool is_signed ) {

	int32_t a0 = is_signed ? static_cast < int8_t > ( block [ 0 ] ) + 128 : block [ 0 ];
	int32_t a1 = is_signed ? static_cast < int8_t > ( block [ 1 ] ) + 128 : block [ 1 ];
	int32_t table [ 8 ];

	table [ 0 ] = a0;
	table [ 1 ] = a1;

	bool eight = is_signed ? static_cast < int8_t > ( block [ 0 ] ) > static_cast < int8_t > ( block [ 1 ] ) : a0 > a1;

	if ( eight ) {

		for ( int32_t i = 1; i < 7; i++ )
			table [ i + 1 ] = ( ( 7 - i ) * a0 + i * a1 + 3 ) / 7;

	} else {

		for ( int32_t i = 1; i < 5; i++ )
			table [ i + 1 ] = ( ( 5 - i ) * a0 + i * a1 + 2 ) / 5;

		table [ 6 ] = 0;
		table [ 7 ] = 255;

	}

	uint64_t bits = 0;

	for ( int32_t i = 0; i < 6; i++ )
		bits |= static_cast < uint64_t > ( block [ 2 + i ] ) << ( i * 8 );

	for ( int32_t i = 0; i < 16; i++ )
		values [ i ] = static_cast < uint8_t > ( table [ ( bits >> ( i * 3 ) ) & 7 ] );

}

void assets::decode_bc3_alpha ( const uint8_t* block, uint8_t* rgba, int32_t channel ) {

	uint8_t values [ 16 ];

	decode_bc4_block ( block, values, false );

	for ( int32_t i = 0; i < 16; i++ )
		rgba [ i * 4 + channel ] = values [ i ];

}

int32_t assets::bc7_subset_of ( int32_t subsets, int32_t partition, int32_t pixel ) {

	if ( subsets == 2 )
		return ( bc7_partition_two [ partition ] >> pixel ) & 1;

	if ( subsets == 3 )
		return bc7_partition_three [ partition ] [ pixel ];

	return 0;

}

bool assets::bc7_is_anchor ( int32_t subsets, int32_t partition, int32_t pixel ) {

	if ( pixel == 0 )
		return true;

	if ( subsets == 2 )
		return pixel == bc7_anchor_two [ partition ];

	if ( subsets == 3 )
		return pixel == bc7_anchor_three_second [ partition ] || pixel == bc7_anchor_three_third [ partition ];

	return false;

}

uint8_t assets::bc7_interpolate ( int32_t a, int32_t b, int32_t weight ) {

	return static_cast < uint8_t > ( ( ( 64 - weight ) * a + weight * b + 32 ) >> 6 );

}

void assets::decode_bc7_block ( const uint8_t* block, uint8_t* rgba ) {

	int32_t mode = 0;

	while ( mode < 8 && !( ( block [ 0 ] >> mode ) & 1 ) )
		mode++;

	if ( mode >= 8 ) {

		for ( int32_t i = 0; i < 64; i++ )
			rgba [ i ] = 0;

		return;

	}

	const bc7_mode& info = bc7_modes [ mode ];
	bit_reader reader;

	reader.data = block;
	reader.at = mode + 1;

	int32_t partition = static_cast < int32_t > ( read_bits ( reader, info.partition_bits ) );
	int32_t rotation = static_cast < int32_t > ( read_bits ( reader, info.rotation_bits ) );
	int32_t selector = static_cast < int32_t > ( read_bits ( reader, info.selector_bits ) );
	int32_t endpoints [ 6 ] [ 4 ] = { };

	for ( int32_t c = 0; c < 3; c++ ) {

		for ( int32_t e = 0; e < info.subsets * 2; e++ )
			endpoints [ e ] [ c ] = static_cast < int32_t > ( read_bits ( reader, info.color_bits ) );

	}

	for ( int32_t e = 0; e < info.subsets * 2 && info.alpha_bits; e++ )
		endpoints [ e ] [ 3 ] = static_cast < int32_t > ( read_bits ( reader, info.alpha_bits ) );

	int32_t pbits [ 6 ] = { };
	bool has_pbits = info.endpoint_pbits || info.shared_pbits;

	if ( info.endpoint_pbits ) {

		for ( int32_t e = 0; e < info.subsets * 2; e++ )
			pbits [ e ] = static_cast < int32_t > ( read_bits ( reader, 1 ) );

	} else if ( info.shared_pbits ) {

		for ( int32_t s = 0; s < info.subsets; s++ ) {

			int32_t p = static_cast < int32_t > ( read_bits ( reader, 1 ) );

			pbits [ s * 2 ] = p;
			pbits [ s * 2 + 1 ] = p;

		}

	}

	for ( int32_t e = 0; e < info.subsets * 2; e++ ) {

		for ( int32_t c = 0; c < 4; c++ ) {

			int32_t bits = c < 3 ? info.color_bits : info.alpha_bits;

			if ( !bits ) {

				endpoints [ e ] [ c ] = 255;

				continue;

			}

			int32_t value = endpoints [ e ] [ c ];

			if ( has_pbits ) {

				value = ( value << 1 ) | pbits [ e ];
				bits++;

			}

			value <<= 8 - bits;
			endpoints [ e ] [ c ] = value | ( value >> bits );

		}

	}

	int32_t primary [ 16 ] = { };
	int32_t secondary [ 16 ] = { };

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t subset = bc7_subset_of ( info.subsets, partition, i );
		bool anchor = i == 0 || ( info.subsets > 1 && bc7_is_anchor ( info.subsets, partition, i ) && subset > 0 );

		primary [ i ] = static_cast < int32_t > ( read_bits ( reader, anchor ? info.index_bits - 1 : info.index_bits ) );

	}

	for ( int32_t i = 0; i < 16 && info.second_index_bits; i++ )
		secondary [ i ] = static_cast < int32_t > ( read_bits ( reader, i == 0 ? info.second_index_bits - 1 : info.second_index_bits ) );

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t subset = bc7_subset_of ( info.subsets, partition, i );
		const int32_t* e0 = endpoints [ subset * 2 ];
		const int32_t* e1 = endpoints [ subset * 2 + 1 ];
		int32_t color_bits = info.index_bits;
		int32_t alpha_bits = info.second_index_bits ? info.second_index_bits : info.index_bits;
		int32_t color_index = primary [ i ];
		int32_t alpha_index = info.second_index_bits ? secondary [ i ] : primary [ i ];

		if ( info.second_index_bits && selector ) {

			color_bits = info.second_index_bits;
			alpha_bits = info.index_bits;
			color_index = secondary [ i ];
			alpha_index = primary [ i ];

		}

		const uint8_t* color_weights = color_bits == 2 ? bc7_weights_two : ( color_bits == 3 ? bc7_weights_three : bc7_weights_four );
		const uint8_t* alpha_weights = alpha_bits == 2 ? bc7_weights_two : ( alpha_bits == 3 ? bc7_weights_three : bc7_weights_four );
		uint8_t* out = rgba + i * 4;

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = bc7_interpolate ( e0 [ c ], e1 [ c ], color_weights [ color_index ] );

		out [ 3 ] = bc7_interpolate ( e0 [ 3 ], e1 [ 3 ], alpha_weights [ alpha_index ] );

		if ( rotation ) {

			uint8_t keep = out [ 3 ];

			out [ 3 ] = out [ rotation - 1 ];
			out [ rotation - 1 ] = keep;

		}

	}

}