#include "wire/crypt/chacha/chacha.h"

uint32_t wire::rotate_left ( uint32_t value, int32_t count ) {

	return ( value << count ) | ( value >> ( 32 - count ) );

}

void wire::chacha_block ( const uint8_t* key, uint32_t counter, const uint8_t* nonce, uint8_t* out ) {

	uint32_t state [ 16 ];
	uint32_t work [ 16 ];

	state [ 0 ] = 0x61707865;
	state [ 1 ] = 0x3320646E;
	state [ 2 ] = 0x79622D32;
	state [ 3 ] = 0x6B206574;

	for ( int32_t i = 0; i < 8; i++ )
		state [ 4 + i ] = static_cast < uint32_t > ( key [ i * 4 ] ) | ( static_cast < uint32_t > ( key [ i * 4 + 1 ] ) << 8 ) | ( static_cast < uint32_t > ( key [ i * 4 + 2 ] ) << 16 ) | ( static_cast < uint32_t > ( key [ i * 4 + 3 ] ) << 24 );

	state [ 12 ] = counter;

	for ( int32_t i = 0; i < 3; i++ )
		state [ 13 + i ] = static_cast < uint32_t > ( nonce [ i * 4 ] ) | ( static_cast < uint32_t > ( nonce [ i * 4 + 1 ] ) << 8 ) | ( static_cast < uint32_t > ( nonce [ i * 4 + 2 ] ) << 16 ) | ( static_cast < uint32_t > ( nonce [ i * 4 + 3 ] ) << 24 );

	for ( int32_t i = 0; i < 16; i++ )
		work [ i ] = state [ i ];

	for ( int32_t round = 0; round < 10; round++ ) {

		for ( int32_t step = 0; step < 8; step++ ) {

			int32_t a = step < 4 ? step : step - 4;
			int32_t b = step < 4 ? 4 + step : 4 + ( step - 4 + 1 ) % 4;
			int32_t c = step < 4 ? 8 + step : 8 + ( step - 4 + 2 ) % 4;
			int32_t d = step < 4 ? 12 + step : 12 + ( step - 4 + 3 ) % 4;

			work [ a ] += work [ b ];
			work [ d ] = rotate_left ( work [ d ] ^ work [ a ], 16 );
			work [ c ] += work [ d ];
			work [ b ] = rotate_left ( work [ b ] ^ work [ c ], 12 );
			work [ a ] += work [ b ];
			work [ d ] = rotate_left ( work [ d ] ^ work [ a ], 8 );
			work [ c ] += work [ d ];
			work [ b ] = rotate_left ( work [ b ] ^ work [ c ], 7 );

		}

	}

	for ( int32_t i = 0; i < 16; i++ ) {

		uint32_t value = work [ i ] + state [ i ];

		out [ i * 4 ] = static_cast < uint8_t > ( value );
		out [ i * 4 + 1 ] = static_cast < uint8_t > ( value >> 8 );
		out [ i * 4 + 2 ] = static_cast < uint8_t > ( value >> 16 );
		out [ i * 4 + 3 ] = static_cast < uint8_t > ( value >> 24 );

	}

}

void wire::chacha_xor ( const uint8_t* key, uint32_t counter, const uint8_t* nonce, const uint8_t* in, uint8_t* out, int32_t size ) {

	for ( int32_t at = 0; at < size; at += 64, counter++ ) {

		uint8_t block [ 64 ];

		chacha_block ( key, counter, nonce, block );

		for ( int32_t i = 0; i < 64 && at + i < size; i++ )
			out [ at + i ] = static_cast < uint8_t > ( in [ at + i ] ^ block [ i ] );

	}

}

void wire::poly1305_tag ( const uint8_t* key, const uint8_t* data, int32_t size, uint8_t* tag ) {

	uint32_t r [ 5 ];
	uint32_t h [ 5 ] = { };
	uint32_t pad [ 4 ];
	uint32_t t0 = static_cast < uint32_t > ( key [ 0 ] ) | ( static_cast < uint32_t > ( key [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( key [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( key [ 3 ] ) << 24 );
	uint32_t t1 = static_cast < uint32_t > ( key [ 4 ] ) | ( static_cast < uint32_t > ( key [ 5 ] ) << 8 ) | ( static_cast < uint32_t > ( key [ 6 ] ) << 16 ) | ( static_cast < uint32_t > ( key [ 7 ] ) << 24 );
	uint32_t t2 = static_cast < uint32_t > ( key [ 8 ] ) | ( static_cast < uint32_t > ( key [ 9 ] ) << 8 ) | ( static_cast < uint32_t > ( key [ 10 ] ) << 16 ) | ( static_cast < uint32_t > ( key [ 11 ] ) << 24 );
	uint32_t t3 = static_cast < uint32_t > ( key [ 12 ] ) | ( static_cast < uint32_t > ( key [ 13 ] ) << 8 ) | ( static_cast < uint32_t > ( key [ 14 ] ) << 16 ) | ( static_cast < uint32_t > ( key [ 15 ] ) << 24 );

	r [ 0 ] = t0 & 0x3FFFFFF;
	r [ 1 ] = ( ( t0 >> 26 ) | ( t1 << 6 ) ) & 0x3FFFF03;
	r [ 2 ] = ( ( t1 >> 20 ) | ( t2 << 12 ) ) & 0x3FFC0FF;
	r [ 3 ] = ( ( t2 >> 14 ) | ( t3 << 18 ) ) & 0x3F03FFF;
	r [ 4 ] = ( t3 >> 8 ) & 0x00FFFFF;

	for ( int32_t i = 0; i < 4; i++ )
		pad [ i ] = static_cast < uint32_t > ( key [ 16 + i * 4 ] ) | ( static_cast < uint32_t > ( key [ 17 + i * 4 ] ) << 8 ) | ( static_cast < uint32_t > ( key [ 18 + i * 4 ] ) << 16 ) | ( static_cast < uint32_t > ( key [ 19 + i * 4 ] ) << 24 );

	uint32_t s1 = r [ 1 ] * 5;
	uint32_t s2 = r [ 2 ] * 5;
	uint32_t s3 = r [ 3 ] * 5;
	uint32_t s4 = r [ 4 ] * 5;

	for ( int32_t at = 0; at < size; at += 16 ) {

		uint8_t block [ 17 ] = { };
		int32_t take = size - at < 16 ? size - at : 16;

		for ( int32_t i = 0; i < take; i++ )
			block [ i ] = data [ at + i ];

		block [ take ] = 1;

		uint32_t b0 = static_cast < uint32_t > ( block [ 0 ] ) | ( static_cast < uint32_t > ( block [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( block [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( block [ 3 ] ) << 24 );
		uint32_t b1 = static_cast < uint32_t > ( block [ 4 ] ) | ( static_cast < uint32_t > ( block [ 5 ] ) << 8 ) | ( static_cast < uint32_t > ( block [ 6 ] ) << 16 ) | ( static_cast < uint32_t > ( block [ 7 ] ) << 24 );
		uint32_t b2 = static_cast < uint32_t > ( block [ 8 ] ) | ( static_cast < uint32_t > ( block [ 9 ] ) << 8 ) | ( static_cast < uint32_t > ( block [ 10 ] ) << 16 ) | ( static_cast < uint32_t > ( block [ 11 ] ) << 24 );
		uint32_t b3 = static_cast < uint32_t > ( block [ 12 ] ) | ( static_cast < uint32_t > ( block [ 13 ] ) << 8 ) | ( static_cast < uint32_t > ( block [ 14 ] ) << 16 ) | ( static_cast < uint32_t > ( block [ 15 ] ) << 24 );
		uint32_t hibit = block [ 16 ];

		h [ 0 ] += b0 & 0x3FFFFFF;
		h [ 1 ] += ( ( b0 >> 26 ) | ( b1 << 6 ) ) & 0x3FFFFFF;
		h [ 2 ] += ( ( b1 >> 20 ) | ( b2 << 12 ) ) & 0x3FFFFFF;
		h [ 3 ] += ( ( b2 >> 14 ) | ( b3 << 18 ) ) & 0x3FFFFFF;
		h [ 4 ] += ( b3 >> 8 ) | ( hibit << 24 );

		uint64_t d0 = static_cast < uint64_t > ( h [ 0 ] ) * r [ 0 ] + static_cast < uint64_t > ( h [ 1 ] ) * s4 + static_cast < uint64_t > ( h [ 2 ] ) * s3 + static_cast < uint64_t > ( h [ 3 ] ) * s2 + static_cast < uint64_t > ( h [ 4 ] ) * s1;
		uint64_t d1 = static_cast < uint64_t > ( h [ 0 ] ) * r [ 1 ] + static_cast < uint64_t > ( h [ 1 ] ) * r [ 0 ] + static_cast < uint64_t > ( h [ 2 ] ) * s4 + static_cast < uint64_t > ( h [ 3 ] ) * s3 + static_cast < uint64_t > ( h [ 4 ] ) * s2;
		uint64_t d2 = static_cast < uint64_t > ( h [ 0 ] ) * r [ 2 ] + static_cast < uint64_t > ( h [ 1 ] ) * r [ 1 ] + static_cast < uint64_t > ( h [ 2 ] ) * r [ 0 ] + static_cast < uint64_t > ( h [ 3 ] ) * s4 + static_cast < uint64_t > ( h [ 4 ] ) * s3;
		uint64_t d3 = static_cast < uint64_t > ( h [ 0 ] ) * r [ 3 ] + static_cast < uint64_t > ( h [ 1 ] ) * r [ 2 ] + static_cast < uint64_t > ( h [ 2 ] ) * r [ 1 ] + static_cast < uint64_t > ( h [ 3 ] ) * r [ 0 ] + static_cast < uint64_t > ( h [ 4 ] ) * s4;
		uint64_t d4 = static_cast < uint64_t > ( h [ 0 ] ) * r [ 4 ] + static_cast < uint64_t > ( h [ 1 ] ) * r [ 3 ] + static_cast < uint64_t > ( h [ 2 ] ) * r [ 2 ] + static_cast < uint64_t > ( h [ 3 ] ) * r [ 1 ] + static_cast < uint64_t > ( h [ 4 ] ) * r [ 0 ];

		uint32_t carry = static_cast < uint32_t > ( d0 >> 26 );

		h [ 0 ] = static_cast < uint32_t > ( d0 ) & 0x3FFFFFF;
		d1 += carry;
		carry = static_cast < uint32_t > ( d1 >> 26 );
		h [ 1 ] = static_cast < uint32_t > ( d1 ) & 0x3FFFFFF;
		d2 += carry;
		carry = static_cast < uint32_t > ( d2 >> 26 );
		h [ 2 ] = static_cast < uint32_t > ( d2 ) & 0x3FFFFFF;
		d3 += carry;
		carry = static_cast < uint32_t > ( d3 >> 26 );
		h [ 3 ] = static_cast < uint32_t > ( d3 ) & 0x3FFFFFF;
		d4 += carry;
		carry = static_cast < uint32_t > ( d4 >> 26 );
		h [ 4 ] = static_cast < uint32_t > ( d4 ) & 0x3FFFFFF;
		h [ 0 ] += carry * 5;
		carry = h [ 0 ] >> 26;
		h [ 0 ] &= 0x3FFFFFF;
		h [ 1 ] += carry;

	}

	uint32_t carry = h [ 1 ] >> 26;

	h [ 1 ] &= 0x3FFFFFF;
	h [ 2 ] += carry;
	carry = h [ 2 ] >> 26;
	h [ 2 ] &= 0x3FFFFFF;
	h [ 3 ] += carry;
	carry = h [ 3 ] >> 26;
	h [ 3 ] &= 0x3FFFFFF;
	h [ 4 ] += carry;
	carry = h [ 4 ] >> 26;
	h [ 4 ] &= 0x3FFFFFF;
	h [ 0 ] += carry * 5;
	carry = h [ 0 ] >> 26;
	h [ 0 ] &= 0x3FFFFFF;
	h [ 1 ] += carry;

	uint32_t g [ 5 ];

	g [ 0 ] = h [ 0 ] + 5;
	carry = g [ 0 ] >> 26;
	g [ 0 ] &= 0x3FFFFFF;
	g [ 1 ] = h [ 1 ] + carry;
	carry = g [ 1 ] >> 26;
	g [ 1 ] &= 0x3FFFFFF;
	g [ 2 ] = h [ 2 ] + carry;
	carry = g [ 2 ] >> 26;
	g [ 2 ] &= 0x3FFFFFF;
	g [ 3 ] = h [ 3 ] + carry;
	carry = g [ 3 ] >> 26;
	g [ 3 ] &= 0x3FFFFFF;
	g [ 4 ] = h [ 4 ] + carry - ( 1u << 26 );

	uint32_t mask = ( g [ 4 ] >> 31 ) - 1;

	for ( int32_t i = 0; i < 5; i++ )
		h [ i ] = ( h [ i ] & ~mask ) | ( g [ i ] & mask );

	uint32_t f0 = ( h [ 0 ] | ( h [ 1 ] << 26 ) );
	uint32_t f1 = ( ( h [ 1 ] >> 6 ) | ( h [ 2 ] << 20 ) );
	uint32_t f2 = ( ( h [ 2 ] >> 12 ) | ( h [ 3 ] << 14 ) );
	uint32_t f3 = ( ( h [ 3 ] >> 18 ) | ( h [ 4 ] << 8 ) );
	uint64_t sum = static_cast < uint64_t > ( f0 ) + pad [ 0 ];

	f0 = static_cast < uint32_t > ( sum );
	sum = static_cast < uint64_t > ( f1 ) + pad [ 1 ] + ( sum >> 32 );
	f1 = static_cast < uint32_t > ( sum );
	sum = static_cast < uint64_t > ( f2 ) + pad [ 2 ] + ( sum >> 32 );
	f2 = static_cast < uint32_t > ( sum );
	sum = static_cast < uint64_t > ( f3 ) + pad [ 3 ] + ( sum >> 32 );
	f3 = static_cast < uint32_t > ( sum );

	uint32_t words [ 4 ] = { f0, f1, f2, f3 };

	for ( int32_t i = 0; i < 4; i++ ) {

		tag [ i * 4 ] = static_cast < uint8_t > ( words [ i ] );
		tag [ i * 4 + 1 ] = static_cast < uint8_t > ( words [ i ] >> 8 );
		tag [ i * 4 + 2 ] = static_cast < uint8_t > ( words [ i ] >> 16 );
		tag [ i * 4 + 3 ] = static_cast < uint8_t > ( words [ i ] >> 24 );

	}

}

void wire::chacha_poly_seal ( const uint8_t* key, const uint8_t* nonce, const uint8_t* in, int32_t size, uint8_t* out, uint8_t* tag ) {

	chacha_xor ( key, 1, nonce, in, out, size );

	uint8_t block [ 64 ];
	uint8_t material [ 1600 ];
	int32_t padded = ( size + 15 ) / 16 * 16;

	chacha_block ( key, 0, nonce, block );

	for ( int32_t i = 0; i < padded + 16; i++ )
		material [ i ] = 0;

	for ( int32_t i = 0; i < size; i++ )
		material [ i ] = out [ i ];

	for ( int32_t i = 0; i < 8; i++ )
		material [ padded + 8 + i ] = static_cast < uint8_t > ( static_cast < uint64_t > ( size ) >> ( i * 8 ) );

	poly1305_tag ( block, material, padded + 16, tag );

}

bool wire::chacha_poly_open ( const uint8_t* key, const uint8_t* nonce, const uint8_t* in, int32_t size, const uint8_t* tag, uint8_t* out ) {

	uint8_t block [ 64 ];
	uint8_t poly_key [ 32 ];
	uint8_t expected [ 16 ];
	uint8_t material [ 1600 ];

	if ( size < 0 || size > 1500 )
		return false;

	chacha_block ( key, 0, nonce, block );

	for ( int32_t i = 0; i < 32; i++ )
		poly_key [ i ] = block [ i ];

	int32_t padded = ( size + 15 ) / 16 * 16;

	for ( int32_t i = 0; i < padded + 16; i++ )
		material [ i ] = 0;

	for ( int32_t i = 0; i < size; i++ )
		material [ i ] = in [ i ];

	uint64_t length = static_cast < uint64_t > ( size );

	for ( int32_t i = 0; i < 8; i++ )
		material [ padded + 8 + i ] = static_cast < uint8_t > ( length >> ( i * 8 ) );

	poly1305_tag ( poly_key, material, padded + 16, expected );

	uint8_t difference = 0;

	for ( int32_t i = 0; i < 16; i++ )
		difference |= static_cast < uint8_t > ( expected [ i ] ^ tag [ i ] );

	if ( difference )
		return false;

	if ( out )
		chacha_xor ( key, 1, nonce, in, out, size );

	return true;

}