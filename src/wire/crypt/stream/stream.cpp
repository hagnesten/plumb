#include "wire/crypt/stream/stream.h"

void wire::rc4_start ( rc4_context& context, const uint8_t* key, int32_t size ) {

	uint8_t j = 0;

	for ( int32_t k = 0; k < 256; k++ )
		context.table [ k ] = static_cast < uint8_t > ( k );

	for ( int32_t k = 0; k < 256; k++ ) {

		j = static_cast < uint8_t > ( j + context.table [ k ] + key [ k % size ] );

		uint8_t swap = context.table [ k ];

		context.table [ k ] = context.table [ j ];
		context.table [ j ] = swap;

	}

	context.i = 0;
	context.j = 0;

}

void wire::rc4_apply ( rc4_context& context, uint8_t* data, int32_t size ) {

	for ( int32_t k = 0; k < size; k++ ) {

		context.i = static_cast < uint8_t > ( context.i + 1 );
		context.j = static_cast < uint8_t > ( context.j + context.table [ context.i ] );

		uint8_t swap = context.table [ context.i ];

		context.table [ context.i ] = context.table [ context.j ];
		context.table [ context.j ] = swap;
		data [ k ] ^= context.table [ static_cast < uint8_t > ( context.table [ context.i ] + context.table [ context.j ] ) ];

	}

}

void wire::xor_rolling ( const uint8_t* key, int32_t key_size, uint64_t position, const uint8_t* in, uint8_t* out, int32_t size ) {

	for ( int32_t i = 0; i < size; i++ )
		out [ i ] = static_cast < uint8_t > ( in [ i ] ^ key [ ( position + static_cast < uint64_t > ( i ) ) % static_cast < uint64_t > ( key_size ) ] ^ static_cast < uint8_t > ( position + static_cast < uint64_t > ( i ) ) );

}

uint32_t wire::sha_rotate ( uint32_t value, int32_t count ) {

	return ( value >> count ) | ( value << ( 32 - count ) );

}

void wire::sha256 ( const uint8_t* data, int32_t size, uint8_t* digest ) {

	uint32_t k [ 64 ];
	uint32_t h [ 8 ] = { 0x6A09E667, 0xBB67AE85, 0x3C6EF372, 0xA54FF53A, 0x510E527F, 0x9B05688C, 0x1F83D9AB, 0x5BE0CD19 };
	int32_t prime_count = 0;

	for ( uint32_t candidate = 2; prime_count < 64; candidate++ ) {

		bool prime = true;

		for ( uint32_t divisor = 2; divisor * divisor <= candidate; divisor++ )
			prime = prime && candidate % divisor != 0;

		if ( !prime )
			continue;

		double root = 1.0;

		for ( int32_t i = 0; i < 40; i++ )
			root = root - ( root * root * root - candidate ) / ( 3.0 * root * root );

		double fraction = root - static_cast < double > ( static_cast < uint32_t > ( root ) );

		k [ prime_count++ ] = static_cast < uint32_t > ( fraction * 4294967296.0 );

	}

	int32_t padded = ( ( size + 9 + 63 ) / 64 ) * 64;
	uint8_t block [ 128 ] = { };

	for ( int32_t at = 0; at < padded; at += 64 ) {

		uint32_t w [ 64 ];

		for ( int32_t i = 0; i < 64; i++ ) {

			int32_t index = at + i;

			block [ i ] = index < size ? data [ index ] : ( index == size ? 0x80 : 0 );

			if ( index >= padded - 8 )
				block [ i ] = static_cast < uint8_t > ( ( static_cast < uint64_t > ( size ) * 8 ) >> ( ( padded - 1 - index ) * 8 ) );

		}

		for ( int32_t i = 0; i < 16; i++ )
			w [ i ] = ( static_cast < uint32_t > ( block [ i * 4 ] ) << 24 ) | ( static_cast < uint32_t > ( block [ i * 4 + 1 ] ) << 16 ) | ( static_cast < uint32_t > ( block [ i * 4 + 2 ] ) << 8 ) | block [ i * 4 + 3 ];

		for ( int32_t i = 16; i < 64; i++ ) {

			uint32_t s0 = sha_rotate ( w [ i - 15 ], 7 ) ^ sha_rotate ( w [ i - 15 ], 18 ) ^ ( w [ i - 15 ] >> 3 );
			uint32_t s1 = sha_rotate ( w [ i - 2 ], 17 ) ^ sha_rotate ( w [ i - 2 ], 19 ) ^ ( w [ i - 2 ] >> 10 );

			w [ i ] = w [ i - 16 ] + s0 + w [ i - 7 ] + s1;

		}

		uint32_t a = h [ 0 ];
		uint32_t b = h [ 1 ];
		uint32_t c = h [ 2 ];
		uint32_t d = h [ 3 ];
		uint32_t e = h [ 4 ];
		uint32_t f = h [ 5 ];
		uint32_t g = h [ 6 ];
		uint32_t m = h [ 7 ];

		for ( int32_t i = 0; i < 64; i++ ) {

			uint32_t s1 = sha_rotate ( e, 6 ) ^ sha_rotate ( e, 11 ) ^ sha_rotate ( e, 25 );
			uint32_t choice = ( e & f ) ^ ( ~e & g );
			uint32_t t1 = m + s1 + choice + k [ i ] + w [ i ];
			uint32_t s0 = sha_rotate ( a, 2 ) ^ sha_rotate ( a, 13 ) ^ sha_rotate ( a, 22 );
			uint32_t majority = ( a & b ) ^ ( a & c ) ^ ( b & c );
			uint32_t t2 = s0 + majority;

			m = g;
			g = f;
			f = e;
			e = d + t1;
			d = c;
			c = b;
			b = a;
			a = t1 + t2;

		}

		h [ 0 ] += a;
		h [ 1 ] += b;
		h [ 2 ] += c;
		h [ 3 ] += d;
		h [ 4 ] += e;
		h [ 5 ] += f;
		h [ 6 ] += g;
		h [ 7 ] += m;

	}

	for ( int32_t i = 0; i < 8; i++ ) {

		digest [ i * 4 ] = static_cast < uint8_t > ( h [ i ] >> 24 );
		digest [ i * 4 + 1 ] = static_cast < uint8_t > ( h [ i ] >> 16 );
		digest [ i * 4 + 2 ] = static_cast < uint8_t > ( h [ i ] >> 8 );
		digest [ i * 4 + 3 ] = static_cast < uint8_t > ( h [ i ] );

	}

}

void wire::derive_key ( const uint8_t* key, int32_t key_size, uint32_t generation, uint8_t* out ) {

	uint8_t joined [ 64 ];
	uint8_t digest [ 32 ];

	for ( int32_t i = 0; i < key_size && i < 32; i++ )
		joined [ i ] = key [ i ];

	for ( int32_t i = 0; i < 4; i++ )
		joined [ key_size + i ] = static_cast < uint8_t > ( generation >> ( i * 8 ) );

	sha256 ( joined, key_size + 4, digest );

	for ( int32_t i = 0; i < key_size; i++ )
		out [ i ] = digest [ i ];

}