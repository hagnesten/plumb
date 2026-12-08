#include "assets/dxt_encode/dxt_encode.h"
#include "assets/bc7_encode/bc7_encode.h"
#include "base/utility/utility.h"
#include "base/math/math.h"

uint32_t assets::pack_565 ( float r, float g, float b ) {

	uint32_t red = static_cast < uint32_t > ( base::clamp ( math::round_int ( r * 31.0f / 255.0f ), 0, 31 ) );
	uint32_t green = static_cast < uint32_t > ( base::clamp ( math::round_int ( g * 63.0f / 255.0f ), 0, 63 ) );
	uint32_t blue = static_cast < uint32_t > ( base::clamp ( math::round_int ( b * 31.0f / 255.0f ), 0, 31 ) );

	return ( red << 11 ) | ( green << 5 ) | blue;

}

void assets::unpack_565 ( uint32_t color, int32_t* rgb ) {

	uint32_t r = ( color >> 11 ) & 31;
	uint32_t g = ( color >> 5 ) & 63;
	uint32_t b = color & 31;

	rgb [ 0 ] = static_cast < int32_t > ( ( r << 3 ) | ( r >> 2 ) );
	rgb [ 1 ] = static_cast < int32_t > ( ( g << 2 ) | ( g >> 4 ) );
	rgb [ 2 ] = static_cast < int32_t > ( ( b << 3 ) | ( b >> 2 ) );

}

uint32_t assets::bc1_fit ( const int32_t pixels [ 16 ] [ 4 ], const float* low, const float* high, uint32_t& c0, uint32_t& c1, int32_t* indices ) {

	int32_t a [ 3 ] = { };
	int32_t b [ 3 ] = { };
	int32_t palette [ 4 ] [ 3 ] = { };
	uint32_t total = 0;

	c0 = pack_565 ( low [ 0 ], low [ 1 ], low [ 2 ] );
	c1 = pack_565 ( high [ 0 ], high [ 1 ], high [ 2 ] );
	unpack_565 ( c0, a );
	unpack_565 ( c1, b );

	for ( int32_t c = 0; c < 3; c++ ) {

		palette [ 0 ] [ c ] = a [ c ];
		palette [ 1 ] [ c ] = b [ c ];
		palette [ 2 ] [ c ] = ( 2 * a [ c ] + b [ c ] + 1 ) / 3;
		palette [ 3 ] [ c ] = ( a [ c ] + 2 * b [ c ] + 1 ) / 3;

	}

	for ( int32_t i = 0; i < 16; i++ ) {

		uint32_t best = 0xFFFFFFFFu;

		for ( int32_t k = 0; k < 4; k++ ) {

			uint32_t error = 0;

			for ( int32_t c = 0; c < 3; c++ ) {

				int32_t d = palette [ k ] [ c ] - pixels [ i ] [ c ];

				error += static_cast < uint32_t > ( d * d );

			}

			if ( error < best ) {

				best = error;
				indices [ i ] = k;

			}

		}

		total += best;

	}

	return total;

}

void assets::encode_bc1_block ( const uint8_t* rgba, uint8_t* block ) {

	int32_t pixels [ 16 ] [ 4 ] = { };
	int32_t members [ 16 ] = { };
	const float weights [ 4 ] = { 0.0f, 1.0f, 1.0f / 3.0f, 2.0f / 3.0f };

	for ( int32_t i = 0; i < 16; i++ ) {

		members [ i ] = i;

		for ( int32_t c = 0; c < 4; c++ )
			pixels [ i ] [ c ] = rgba [ i * 4 + c ];

	}

	float low [ 4 ] = { };
	float high [ 4 ] = { };
	uint32_t c0 = 0;
	uint32_t c1 = 0;
	int32_t indices [ 16 ] = { };

	bc7_principal_line ( pixels, members, 16, 0, 2, low, high );

	uint32_t error = bc1_fit ( pixels, low, high, c0, c1, indices );

	for ( int32_t pass = 0; pass < 2 && error > 0; pass++ ) {

		float aa = 0.0f;
		float ab = 0.0f;
		float bb = 0.0f;
		float xa [ 3 ] = { };
		float xb [ 3 ] = { };

		for ( int32_t i = 0; i < 16; i++ ) {

			float w = weights [ indices [ i ] ];
			float v = 1.0f - w;

			aa += v * v;
			ab += v * w;
			bb += w * w;

			for ( int32_t c = 0; c < 3; c++ ) {

				xa [ c ] += v * static_cast < float > ( pixels [ i ] [ c ] );
				xb [ c ] += w * static_cast < float > ( pixels [ i ] [ c ] );

			}

		}

		float determinant = aa * bb - ab * ab;

		if ( determinant < 1e-5f && determinant > -1e-5f )
			break;

		for ( int32_t c = 0; c < 3; c++ ) {

			low [ c ] = base::clamp ( ( bb * xa [ c ] - ab * xb [ c ] ) / determinant, 0.0f, 255.0f );
			high [ c ] = base::clamp ( ( aa * xb [ c ] - ab * xa [ c ] ) / determinant, 0.0f, 255.0f );

		}

		uint32_t t0 = 0;
		uint32_t t1 = 0;
		int32_t picked [ 16 ] = { };
		uint32_t again = bc1_fit ( pixels, low, high, t0, t1, picked );

		if ( again >= error )
			break;

		error = again;
		c0 = t0;
		c1 = t1;

		for ( int32_t i = 0; i < 16; i++ )
			indices [ i ] = picked [ i ];

	}

	if ( c0 < c1 ) {

		base::swap ( c0, c1 );

		for ( int32_t i = 0; i < 16; i++ )
			indices [ i ] ^= 1;

	} else if ( c0 == c1 ) {

		for ( int32_t i = 0; i < 16; i++ )
			indices [ i ] = 0;

	}

	uint32_t bits = 0;

	for ( int32_t i = 0; i < 16; i++ )
		bits |= static_cast < uint32_t > ( indices [ i ] ) << ( i * 2 );

	block [ 0 ] = static_cast < uint8_t > ( c0 );
	block [ 1 ] = static_cast < uint8_t > ( c0 >> 8 );
	block [ 2 ] = static_cast < uint8_t > ( c1 );
	block [ 3 ] = static_cast < uint8_t > ( c1 >> 8 );

	for ( int32_t k = 0; k < 4; k++ )
		block [ 4 + k ] = static_cast < uint8_t > ( bits >> ( k * 8 ) );

}

void assets::encode_bc4_block ( const uint8_t* values, uint8_t* block ) {

	int32_t lowest = 255;
	int32_t highest = 0;

	for ( int32_t i = 0; i < 16; i++ ) {

		lowest = base::min ( lowest, static_cast < int32_t > ( values [ i ] ) );
		highest = base::max ( highest, static_cast < int32_t > ( values [ i ] ) );

	}

	for ( int32_t i = 0; i < 8; i++ )
		block [ i ] = 0;

	block [ 0 ] = static_cast < uint8_t > ( highest );
	block [ 1 ] = static_cast < uint8_t > ( lowest );

	if ( highest == lowest )
		return;

	int32_t table [ 8 ] = { highest, lowest };

	for ( int32_t i = 1; i < 7; i++ )
		table [ i + 1 ] = ( ( 7 - i ) * highest + i * lowest + 3 ) / 7;

	uint64_t bits = 0;

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t best = 0;
		int32_t best_error = 0x7FFFFFFF;

		for ( int32_t k = 0; k < 8; k++ ) {

			int32_t d = table [ k ] - static_cast < int32_t > ( values [ i ] );

			if ( d * d < best_error ) {

				best_error = d * d;
				best = k;

			}

		}

		bits |= static_cast < uint64_t > ( best ) << ( i * 3 );

	}

	for ( int32_t i = 0; i < 6; i++ )
		block [ 2 + i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

}

void assets::encode_bc3_block ( const uint8_t* rgba, uint8_t* block ) {

	uint8_t alpha [ 16 ];

	for ( int32_t i = 0; i < 16; i++ )
		alpha [ i ] = rgba [ i * 4 + 3 ];

	encode_bc4_block ( alpha, block );
	encode_bc1_block ( rgba, block + 8 );

}

void assets::encode_dxt_image ( const uint8_t* rgba, int32_t width, int32_t height, bool alpha, base::list < uint8_t >& out ) {

	int32_t blocks_x = ( width + 3 ) / 4;
	int32_t blocks_y = ( height + 3 ) / 4;
	int32_t size = alpha ? 16 : 8;

	out.fill ( static_cast < size_t > ( blocks_x ) * static_cast < size_t > ( blocks_y ) * static_cast < size_t > ( size ), 0 );

	for ( int32_t by = 0; by < blocks_y; by++ ) {

		for ( int32_t bx = 0; bx < blocks_x; bx++ ) {

			uint8_t pixels [ 64 ];

			for ( int32_t py = 0; py < 4; py++ ) {

				int32_t y = base::min ( by * 4 + py, height - 1 );

				for ( int32_t px = 0; px < 4; px++ ) {

					int32_t x = base::min ( bx * 4 + px, width - 1 );
					const uint8_t* from = rgba + ( static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x ) ) * 4;

					for ( int32_t c = 0; c < 4; c++ )
						pixels [ ( py * 4 + px ) * 4 + c ] = from [ c ];

				}

			}

			uint8_t* to = out.data ( ) + ( static_cast < size_t > ( by ) * static_cast < size_t > ( blocks_x ) + static_cast < size_t > ( bx ) ) * static_cast < size_t > ( size );

			if ( alpha )
				encode_bc3_block ( pixels, to );
			else
				encode_bc1_block ( pixels, to );

		}

	}

}