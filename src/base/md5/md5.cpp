#include "base/md5/md5.h"

const uint32_t base::md5_sines [ 64 ] = {
	0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
	0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
	0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
	0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
	0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
	0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
	0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
	0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
};

const uint8_t base::md5_shifts [ 64 ] = {
	7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
	5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
	4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
	6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
};

void base::md5_block ( md5_state& state, const uint8_t* block ) {

	uint32_t m [ 16 ];

	for ( int32_t i = 0; i < 16; i++ )
		m [ i ] = static_cast < uint32_t > ( block [ i * 4 ] ) | ( static_cast < uint32_t > ( block [ i * 4 + 1 ] ) << 8 ) | ( static_cast < uint32_t > ( block [ i * 4 + 2 ] ) << 16 ) | ( static_cast < uint32_t > ( block [ i * 4 + 3 ] ) << 24 );

	uint32_t a = state.words [ 0 ];
	uint32_t b = state.words [ 1 ];
	uint32_t c = state.words [ 2 ];
	uint32_t d = state.words [ 3 ];

	for ( int32_t i = 0; i < 64; i++ ) {

		uint32_t f = 0;
		int32_t g = 0;

		if ( i < 16 ) {

			f = ( b & c ) | ( ~b & d );
			g = i;

		} else if ( i < 32 ) {

			f = ( d & b ) | ( ~d & c );
			g = ( 5 * i + 1 ) & 15;

		} else if ( i < 48 ) {

			f = b ^ c ^ d;
			g = ( 3 * i + 5 ) & 15;

		} else {

			f = c ^ ( b | ~d );
			g = ( 7 * i ) & 15;

		}

		uint32_t sum = a + f + md5_sines [ i ] + m [ g ];
		uint32_t shift = md5_shifts [ i ];

		a = d;
		d = c;
		c = b;
		b = b + ( ( sum << shift ) | ( sum >> ( 32 - shift ) ) );

	}

	state.words [ 0 ] += a;
	state.words [ 1 ] += b;
	state.words [ 2 ] += c;
	state.words [ 3 ] += d;

}

void base::md5_update ( md5_state& state, const uint8_t* data, uint64_t size ) {

	state.total += size;

	for ( uint64_t i = 0; i < size; ) {

		if ( !state.pending_size && size - i >= 64 ) {

			md5_block ( state, data + i );
			i += 64;

			continue;

		}

		state.pending [ state.pending_size++ ] = data [ i++ ];

		if ( state.pending_size == 64 ) {

			md5_block ( state, state.pending );
			state.pending_size = 0;

		}

	}

}

void base::md5_finish ( md5_state& state, uint8_t* digest ) {

	uint64_t bits = state.total * 8;
	uint8_t pad [ 128 ] = { 0x80 };
	uint32_t pad_size = state.pending_size < 56 ? 56 - state.pending_size : 120 - state.pending_size;
	uint8_t length [ 8 ];

	for ( int32_t i = 0; i < 8; i++ )
		length [ i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

	uint64_t keep = state.total;

	md5_update ( state, pad, pad_size );
	md5_update ( state, length, 8 );
	state.total = keep;

	for ( int32_t i = 0; i < 4; i++ ) {

		for ( int32_t k = 0; k < 4; k++ )
			digest [ i * 4 + k ] = static_cast < uint8_t > ( state.words [ i ] >> ( k * 8 ) );

	}

}

void base::md5 ( const uint8_t* data, uint64_t size, uint8_t* digest ) {

	md5_state state;

	md5_update ( state, data, size );
	md5_finish ( state, digest );

}