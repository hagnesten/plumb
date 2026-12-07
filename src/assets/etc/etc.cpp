#include "assets/etc/etc.h"

const int32_t assets::etc_modifiers [ 8 ] [ 4 ] = {
	{ 2, 8, -2, -8 }, { 5, 17, -5, -17 }, { 9, 29, -9, -29 }, { 13, 42, -13, -42 },
	{ 18, 60, -18, -60 }, { 24, 80, -24, -80 }, { 33, 106, -33, -106 }, { 47, 183, -47, -183 }
};

const int32_t assets::etc_distances [ 8 ] = { 3, 6, 11, 16, 23, 32, 41, 64 };

const int32_t assets::eac_modifiers [ 16 ] [ 8 ] = {
	{ -3, -6, -9, -15, 2, 5, 8, 14 }, { -3, -7, -10, -13, 2, 6, 9, 12 }, { -2, -5, -8, -13, 1, 4, 7, 12 }, { -2, -4, -6, -13, 1, 3, 5, 12 },
	{ -3, -6, -8, -12, 2, 5, 7, 11 }, { -3, -7, -9, -11, 2, 6, 8, 10 }, { -4, -7, -8, -11, 3, 6, 7, 10 }, { -3, -5, -8, -11, 2, 4, 7, 10 },
	{ -2, -6, -8, -10, 1, 5, 7, 9 }, { -2, -5, -8, -10, 1, 4, 7, 9 }, { -2, -4, -8, -10, 1, 3, 7, 9 }, { -2, -5, -7, -10, 1, 4, 6, 9 },
	{ -3, -4, -7, -10, 2, 3, 6, 9 }, { -1, -2, -3, -10, 0, 1, 2, 9 }, { -4, -6, -8, -9, 3, 5, 7, 8 }, { -3, -5, -7, -9, 2, 4, 6, 8 }
};

uint64_t assets::read_big64 ( const uint8_t* data ) {

	uint64_t value = 0;

	for ( int32_t i = 0; i < 8; i++ )
		value = ( value << 8 ) | data [ i ];

	return value;

}

uint32_t assets::take_bits ( uint64_t value, int32_t high, int32_t low ) {

	return static_cast < uint32_t > ( ( value >> low ) & ( ( 1ull << ( high - low + 1 ) ) - 1 ) );

}

uint8_t assets::clamp_byte ( int32_t value ) {

	return static_cast < uint8_t > ( value < 0 ? 0 : ( value > 255 ? 255 : value ) );

}

void assets::decode_etc2_block ( const uint8_t* block, uint8_t* rgba, bool punch ) {

	uint64_t bits = read_big64 ( block );
	bool differential = take_bits ( bits, 33, 33 ) != 0 || punch;
	int32_t base [ 2 ] [ 3 ] = { };
	int32_t paint [ 4 ] [ 3 ] = { };
	bool painted = false;

	for ( int32_t i = 0; i < 16; i++ )
		rgba [ i * 4 + 3 ] = 255;

	if ( !differential ) {

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t first = static_cast < int32_t > ( take_bits ( bits, 63 - c * 8, 60 - c * 8 ) );
			int32_t second = static_cast < int32_t > ( take_bits ( bits, 59 - c * 8, 56 - c * 8 ) );

			base [ 0 ] [ c ] = first * 17;
			base [ 1 ] [ c ] = second * 17;

		}

	} else {

		int32_t value [ 3 ];
		int32_t delta [ 3 ];

		for ( int32_t c = 0; c < 3; c++ ) {

			value [ c ] = static_cast < int32_t > ( take_bits ( bits, 63 - c * 8, 59 - c * 8 ) );
			delta [ c ] = static_cast < int32_t > ( take_bits ( bits, 58 - c * 8, 56 - c * 8 ) );
			delta [ c ] = delta [ c ] >= 4 ? delta [ c ] - 8 : delta [ c ];

		}

		int32_t red = value [ 0 ] + delta [ 0 ];
		int32_t green = value [ 1 ] + delta [ 1 ];
		int32_t blue = value [ 2 ] + delta [ 2 ];

		if ( red < 0 || red > 31 ) {

			int32_t first [ 3 ] = { static_cast < int32_t > ( ( take_bits ( bits, 60, 59 ) << 2 ) | take_bits ( bits, 57, 56 ) ), static_cast < int32_t > ( take_bits ( bits, 55, 52 ) ), static_cast < int32_t > ( take_bits ( bits, 51, 48 ) ) };
			int32_t second [ 3 ] = { static_cast < int32_t > ( take_bits ( bits, 47, 44 ) ), static_cast < int32_t > ( take_bits ( bits, 43, 40 ) ), static_cast < int32_t > ( take_bits ( bits, 39, 36 ) ) };
			int32_t distance = etc_distances [ ( take_bits ( bits, 35, 34 ) << 1 ) | take_bits ( bits, 32, 32 ) ];

			for ( int32_t c = 0; c < 3; c++ ) {

				paint [ 0 ] [ c ] = first [ c ] * 17;
				paint [ 1 ] [ c ] = second [ c ] * 17 + distance;
				paint [ 2 ] [ c ] = second [ c ] * 17;
				paint [ 3 ] [ c ] = second [ c ] * 17 - distance;

			}

			painted = true;

		} else if ( green < 0 || green > 31 ) {

			int32_t first [ 3 ] = { static_cast < int32_t > ( take_bits ( bits, 62, 59 ) ), static_cast < int32_t > ( ( take_bits ( bits, 58, 56 ) << 1 ) | take_bits ( bits, 52, 52 ) ), static_cast < int32_t > ( ( take_bits ( bits, 51, 51 ) << 3 ) | take_bits ( bits, 49, 47 ) ) };
			int32_t second [ 3 ] = { static_cast < int32_t > ( take_bits ( bits, 46, 43 ) ), static_cast < int32_t > ( take_bits ( bits, 42, 39 ) ), static_cast < int32_t > ( take_bits ( bits, 38, 35 ) ) };
			int32_t first_value = ( first [ 0 ] << 8 ) | ( first [ 1 ] << 4 ) | first [ 2 ];
			int32_t second_value = ( second [ 0 ] << 8 ) | ( second [ 1 ] << 4 ) | second [ 2 ];
			int32_t distance = etc_distances [ ( take_bits ( bits, 34, 34 ) << 2 ) | ( take_bits ( bits, 32, 32 ) << 1 ) | ( first_value >= second_value ? 1 : 0 ) ];

			for ( int32_t c = 0; c < 3; c++ ) {

				paint [ 0 ] [ c ] = first [ c ] * 17 + distance;
				paint [ 1 ] [ c ] = first [ c ] * 17 - distance;
				paint [ 2 ] [ c ] = second [ c ] * 17 + distance;
				paint [ 3 ] [ c ] = second [ c ] * 17 - distance;

			}

			painted = true;

		} else if ( blue < 0 || blue > 31 ) {

			int32_t origin [ 3 ] = { static_cast < int32_t > ( take_bits ( bits, 62, 57 ) ), static_cast < int32_t > ( ( take_bits ( bits, 56, 56 ) << 6 ) | take_bits ( bits, 54, 49 ) ), static_cast < int32_t > ( ( take_bits ( bits, 48, 48 ) << 5 ) | ( take_bits ( bits, 44, 43 ) << 3 ) | take_bits ( bits, 41, 39 ) ) };
			int32_t across [ 3 ] = { static_cast < int32_t > ( ( take_bits ( bits, 38, 34 ) << 1 ) | take_bits ( bits, 32, 32 ) ), static_cast < int32_t > ( take_bits ( bits, 31, 25 ) ), static_cast < int32_t > ( take_bits ( bits, 24, 19 ) ) };
			int32_t down [ 3 ] = { static_cast < int32_t > ( take_bits ( bits, 18, 13 ) ), static_cast < int32_t > ( take_bits ( bits, 12, 6 ) ), static_cast < int32_t > ( take_bits ( bits, 5, 0 ) ) };
			int32_t widths [ 3 ] = { 6, 7, 6 };

			for ( int32_t c = 0; c < 3; c++ ) {

				int32_t w = widths [ c ];

				origin [ c ] = ( origin [ c ] << ( 8 - w ) ) | ( origin [ c ] >> ( 2 * w - 8 ) );
				across [ c ] = ( across [ c ] << ( 8 - w ) ) | ( across [ c ] >> ( 2 * w - 8 ) );
				down [ c ] = ( down [ c ] << ( 8 - w ) ) | ( down [ c ] >> ( 2 * w - 8 ) );

			}

			for ( int32_t y = 0; y < 4; y++ ) {

				for ( int32_t x = 0; x < 4; x++ ) {

					for ( int32_t c = 0; c < 3; c++ )
						rgba [ ( y * 4 + x ) * 4 + c ] = clamp_byte ( ( x * ( across [ c ] - origin [ c ] ) + y * ( down [ c ] - origin [ c ] ) + 4 * origin [ c ] + 2 ) >> 2 );

				}

			}

			return;

		} else {

			for ( int32_t c = 0; c < 3; c++ ) {

				int32_t first = value [ c ];
				int32_t second = value [ c ] + delta [ c ];

				base [ 0 ] [ c ] = ( first << 3 ) | ( first >> 2 );
				base [ 1 ] [ c ] = ( second << 3 ) | ( second >> 2 );

			}

		}

	}

	int32_t tables [ 2 ] = { static_cast < int32_t > ( take_bits ( bits, 39, 37 ) ), static_cast < int32_t > ( take_bits ( bits, 36, 34 ) ) };
	bool flip = take_bits ( bits, 32, 32 ) != 0;

	for ( int32_t x = 0; x < 4; x++ ) {

		for ( int32_t y = 0; y < 4; y++ ) {

			int32_t pixel = x * 4 + y;
			int32_t index = static_cast < int32_t > ( ( take_bits ( bits, 16 + pixel, 16 + pixel ) << 1 ) | take_bits ( bits, pixel, pixel ) );
			uint8_t* out = rgba + ( y * 4 + x ) * 4;

			if ( painted ) {

				for ( int32_t c = 0; c < 3; c++ )
					out [ c ] = clamp_byte ( paint [ index ] [ c ] );

				continue;

			}

			int32_t half = flip ? ( y >= 2 ? 1 : 0 ) : ( x >= 2 ? 1 : 0 );
			int32_t modifier = etc_modifiers [ tables [ half ] ] [ index ];

			for ( int32_t c = 0; c < 3; c++ )
				out [ c ] = clamp_byte ( base [ half ] [ c ] + modifier );

		}

	}

}

void assets::decode_eac_block ( const uint8_t* block, uint8_t* rgba, int32_t channel, bool eleven ) {

	uint64_t bits = read_big64 ( block );
	int32_t base = static_cast < int32_t > ( take_bits ( bits, 63, 56 ) );
	int32_t multiplier = static_cast < int32_t > ( take_bits ( bits, 55, 52 ) );
	int32_t table = static_cast < int32_t > ( take_bits ( bits, 51, 48 ) );

	for ( int32_t x = 0; x < 4; x++ ) {

		for ( int32_t y = 0; y < 4; y++ ) {

			int32_t pixel = x * 4 + y;
			int32_t index = static_cast < int32_t > ( take_bits ( bits, 47 - pixel * 3, 45 - pixel * 3 ) );
			int32_t modifier = eac_modifiers [ table ] [ index ];
			int32_t value = 0;

			if ( eleven ) {

				int32_t wide = base * 8 + 4 + ( multiplier ? modifier * multiplier * 8 : modifier );

				wide = wide < 0 ? 0 : ( wide > 2047 ? 2047 : wide );
				value = wide >> 3;

			} else
				value = base + modifier * multiplier;

			rgba [ ( y * 4 + x ) * 4 + channel ] = clamp_byte ( value );

		}

	}

}