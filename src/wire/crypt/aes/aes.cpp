#include "wire/crypt/aes/aes.h"

uint8_t wire::aes_sbox [ 256 ] = { };

uint8_t wire::aes_inverse_sbox [ 256 ] = { };

bool wire::aes_ready = false;

void wire::aes_prepare ( ) {

	if ( aes_ready )
		return;

	uint8_t p = 1;
	uint8_t q = 1;

	do {

		p = static_cast < uint8_t > ( p ^ ( p << 1 ) ^ ( ( p & 0x80 ) ? 0x1B : 0 ) );
		q = static_cast < uint8_t > ( q ^ ( q << 1 ) );
		q = static_cast < uint8_t > ( q ^ ( q << 2 ) );
		q = static_cast < uint8_t > ( q ^ ( q << 4 ) );
		q = static_cast < uint8_t > ( q ^ ( ( q & 0x80 ) ? 0x09 : 0 ) );

		uint8_t x = static_cast < uint8_t > ( q ^ ( ( q << 1 ) | ( q >> 7 ) ) ^ ( ( q << 2 ) | ( q >> 6 ) ) ^ ( ( q << 3 ) | ( q >> 5 ) ) ^ ( ( q << 4 ) | ( q >> 4 ) ) );

		aes_sbox [ p ] = static_cast < uint8_t > ( x ^ 0x63 );

	} while ( p != 1 );

	aes_sbox [ 0 ] = 0x63;

	for ( int32_t i = 0; i < 256; i++ )
		aes_inverse_sbox [ aes_sbox [ i ] ] = static_cast < uint8_t > ( i );

	aes_ready = true;

}

uint8_t wire::aes_double ( uint8_t value ) {

	return static_cast < uint8_t > ( ( value << 1 ) ^ ( ( value & 0x80 ) ? 0x1B : 0 ) );

}

uint8_t wire::aes_multiply ( uint8_t value, uint8_t by ) {

	uint8_t result = 0;

	while ( by ) {

		if ( by & 1 )
			result ^= value;

		value = aes_double ( value );
		by >>= 1;

	}

	return result;

}

bool wire::aes_expand ( const uint8_t* key, int32_t bytes, aes_key& out ) {

	if ( bytes != 16 && bytes != 24 && bytes != 32 )
		return false;

	aes_prepare ( );

	int32_t words = bytes / 4;
	int32_t total = 4 * ( words + 7 );
	uint8_t rcon = 1;

	out.rounds = words + 6;

	for ( int32_t i = 0; i < bytes; i++ )
		out.round_keys [ i ] = key [ i ];

	for ( int32_t i = words; i < total; i++ ) {

		uint8_t word [ 4 ];

		for ( int32_t k = 0; k < 4; k++ )
			word [ k ] = out.round_keys [ ( i - 1 ) * 4 + k ];

		if ( i % words == 0 ) {

			uint8_t first = word [ 0 ];

			word [ 0 ] = static_cast < uint8_t > ( aes_sbox [ word [ 1 ] ] ^ rcon );
			word [ 1 ] = aes_sbox [ word [ 2 ] ];
			word [ 2 ] = aes_sbox [ word [ 3 ] ];
			word [ 3 ] = aes_sbox [ first ];
			rcon = aes_double ( rcon );

		} else if ( words > 6 && i % words == 4 ) {

			for ( int32_t k = 0; k < 4; k++ )
				word [ k ] = aes_sbox [ word [ k ] ];

		}

		for ( int32_t k = 0; k < 4; k++ )
			out.round_keys [ i * 4 + k ] = static_cast < uint8_t > ( out.round_keys [ ( i - words ) * 4 + k ] ^ word [ k ] );

	}

	return true;

}

void wire::aes_encrypt_block ( const aes_key& key, const uint8_t* in, uint8_t* out ) {

	uint8_t state [ 16 ];

	for ( int32_t i = 0; i < 16; i++ )
		state [ i ] = static_cast < uint8_t > ( in [ i ] ^ key.round_keys [ i ] );

	for ( int32_t round = 1; round <= key.rounds; round++ ) {

		uint8_t mixed [ 16 ];

		for ( int32_t i = 0; i < 16; i++ )
			state [ i ] = aes_sbox [ state [ i ] ];

		for ( int32_t column = 0; column < 4; column++ ) {

			for ( int32_t row = 0; row < 4; row++ )
				mixed [ column * 4 + row ] = state [ ( ( column + row ) % 4 ) * 4 + row ];

		}

		if ( round < key.rounds ) {

			for ( int32_t column = 0; column < 4; column++ ) {

				const uint8_t* c = mixed + column * 4;

				state [ column * 4 + 0 ] = static_cast < uint8_t > ( aes_double ( c [ 0 ] ) ^ ( aes_double ( c [ 1 ] ) ^ c [ 1 ] ) ^ c [ 2 ] ^ c [ 3 ] );
				state [ column * 4 + 1 ] = static_cast < uint8_t > ( c [ 0 ] ^ aes_double ( c [ 1 ] ) ^ ( aes_double ( c [ 2 ] ) ^ c [ 2 ] ) ^ c [ 3 ] );
				state [ column * 4 + 2 ] = static_cast < uint8_t > ( c [ 0 ] ^ c [ 1 ] ^ aes_double ( c [ 2 ] ) ^ ( aes_double ( c [ 3 ] ) ^ c [ 3 ] ) );
				state [ column * 4 + 3 ] = static_cast < uint8_t > ( ( aes_double ( c [ 0 ] ) ^ c [ 0 ] ) ^ c [ 1 ] ^ c [ 2 ] ^ aes_double ( c [ 3 ] ) );

			}

		} else {

			for ( int32_t i = 0; i < 16; i++ )
				state [ i ] = mixed [ i ];

		}

		for ( int32_t i = 0; i < 16; i++ )
			state [ i ] = static_cast < uint8_t > ( state [ i ] ^ key.round_keys [ round * 16 + i ] );

	}

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = state [ i ];

}

void wire::aes_decrypt_block ( const aes_key& key, const uint8_t* in, uint8_t* out ) {

	uint8_t state [ 16 ];

	for ( int32_t i = 0; i < 16; i++ )
		state [ i ] = static_cast < uint8_t > ( in [ i ] ^ key.round_keys [ key.rounds * 16 + i ] );

	for ( int32_t round = key.rounds - 1; round >= 0; round-- ) {

		uint8_t shifted [ 16 ];

		for ( int32_t column = 0; column < 4; column++ ) {

			for ( int32_t row = 0; row < 4; row++ )
				shifted [ ( ( column + row ) % 4 ) * 4 + row ] = state [ column * 4 + row ];

		}

		for ( int32_t i = 0; i < 16; i++ )
			state [ i ] = static_cast < uint8_t > ( aes_inverse_sbox [ shifted [ i ] ] ^ key.round_keys [ round * 16 + i ] );

		if ( round > 0 ) {

			for ( int32_t column = 0; column < 4; column++ ) {

				uint8_t c [ 4 ] = { state [ column * 4 ], state [ column * 4 + 1 ], state [ column * 4 + 2 ], state [ column * 4 + 3 ] };

				state [ column * 4 + 0 ] = static_cast < uint8_t > ( aes_multiply ( c [ 0 ], 14 ) ^ aes_multiply ( c [ 1 ], 11 ) ^ aes_multiply ( c [ 2 ], 13 ) ^ aes_multiply ( c [ 3 ], 9 ) );
				state [ column * 4 + 1 ] = static_cast < uint8_t > ( aes_multiply ( c [ 0 ], 9 ) ^ aes_multiply ( c [ 1 ], 14 ) ^ aes_multiply ( c [ 2 ], 11 ) ^ aes_multiply ( c [ 3 ], 13 ) );
				state [ column * 4 + 2 ] = static_cast < uint8_t > ( aes_multiply ( c [ 0 ], 13 ) ^ aes_multiply ( c [ 1 ], 9 ) ^ aes_multiply ( c [ 2 ], 14 ) ^ aes_multiply ( c [ 3 ], 11 ) );
				state [ column * 4 + 3 ] = static_cast < uint8_t > ( aes_multiply ( c [ 0 ], 11 ) ^ aes_multiply ( c [ 1 ], 13 ) ^ aes_multiply ( c [ 2 ], 9 ) ^ aes_multiply ( c [ 3 ], 14 ) );

			}

		}

	}

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = state [ i ];

}

bool wire::aes_cbc_decrypt ( const aes_key& key, const uint8_t* iv, const uint8_t* in, int32_t size, uint8_t* out, int32_t& produced ) {

	produced = 0;

	if ( size < 16 || size % 16 )
		return false;

	uint8_t previous [ 16 ];

	for ( int32_t i = 0; i < 16; i++ )
		previous [ i ] = iv [ i ];

	for ( int32_t at = 0; at < size; at += 16 ) {

		uint8_t block [ 16 ];

		aes_decrypt_block ( key, in + at, block );

		for ( int32_t i = 0; i < 16; i++ )
			out [ at + i ] = static_cast < uint8_t > ( block [ i ] ^ previous [ i ] );

		for ( int32_t i = 0; i < 16; i++ )
			previous [ i ] = in [ at + i ];

	}

	uint8_t pad = out [ size - 1 ];

	if ( pad < 1 || pad > 16 || pad > size )
		return false;

	for ( int32_t i = 0; i < pad; i++ ) {

		if ( out [ size - 1 - i ] != pad )
			return false;

	}

	produced = size - pad;

	return true;

}

void wire::gcm_multiply ( const uint8_t* x, const uint8_t* h, uint8_t* out ) {

	uint8_t z [ 16 ] = { };
	uint8_t v [ 16 ];

	for ( int32_t i = 0; i < 16; i++ )
		v [ i ] = h [ i ];

	for ( int32_t i = 0; i < 128; i++ ) {

		if ( ( x [ i / 8 ] >> ( 7 - i % 8 ) ) & 1 ) {

			for ( int32_t k = 0; k < 16; k++ )
				z [ k ] ^= v [ k ];

		}

		bool carry = ( v [ 15 ] & 1 ) != 0;

		for ( int32_t k = 15; k > 0; k-- )
			v [ k ] = static_cast < uint8_t > ( ( v [ k ] >> 1 ) | ( v [ k - 1 ] << 7 ) );

		v [ 0 ] = static_cast < uint8_t > ( v [ 0 ] >> 1 );

		if ( carry )
			v [ 0 ] ^= 0xE1;

	}

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = z [ i ];

}

void wire::gcm_hash ( const uint8_t* h, const uint8_t* data, int32_t size, uint8_t* state ) {

	for ( int32_t at = 0; at < size; at += 16 ) {

		uint8_t block [ 16 ] = { };
		int32_t take = size - at < 16 ? size - at : 16;

		for ( int32_t i = 0; i < take; i++ )
			block [ i ] = data [ at + i ];

		for ( int32_t i = 0; i < 16; i++ )
			state [ i ] ^= block [ i ];

		gcm_multiply ( state, h, state );

	}

}

void wire::aes_gcm_seal ( const aes_key& key, const uint8_t* nonce, const uint8_t* in, int32_t size, uint8_t* out, uint8_t* tag ) {

	uint8_t counter [ 16 ] = { };

	for ( int32_t i = 0; i < 12; i++ )
		counter [ i ] = nonce [ i ];

	for ( int32_t at = 0, block_number = 2; at < size; at += 16, block_number++ ) {

		uint8_t stream [ 16 ];

		counter [ 12 ] = static_cast < uint8_t > ( block_number >> 24 );
		counter [ 13 ] = static_cast < uint8_t > ( block_number >> 16 );
		counter [ 14 ] = static_cast < uint8_t > ( block_number >> 8 );
		counter [ 15 ] = static_cast < uint8_t > ( block_number );
		aes_encrypt_block ( key, counter, stream );

		for ( int32_t i = 0; i < 16 && at + i < size; i++ )
			out [ at + i ] = static_cast < uint8_t > ( in [ at + i ] ^ stream [ i ] );

	}

	uint8_t zero [ 16 ] = { };
	uint8_t h [ 16 ];
	uint8_t state [ 16 ] = { };
	uint8_t lengths [ 16 ] = { };
	uint8_t first [ 16 ];

	aes_encrypt_block ( key, zero, h );
	gcm_hash ( h, out, size, state );

	uint64_t bits = static_cast < uint64_t > ( size ) * 8;

	for ( int32_t i = 0; i < 8; i++ )
		lengths [ 15 - i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

	gcm_hash ( h, lengths, 16, state );
	counter [ 12 ] = 0;
	counter [ 13 ] = 0;
	counter [ 14 ] = 0;
	counter [ 15 ] = 1;
	aes_encrypt_block ( key, counter, first );

	for ( int32_t i = 0; i < 16; i++ )
		tag [ i ] = static_cast < uint8_t > ( state [ i ] ^ first [ i ] );

}

int32_t wire::aes_cbc_encrypt ( const aes_key& key, const uint8_t* iv, const uint8_t* in, int32_t size, uint8_t* out ) {

	int32_t padded = ( size / 16 + 1 ) * 16;
	uint8_t previous [ 16 ];
	uint8_t pad = static_cast < uint8_t > ( padded - size );

	for ( int32_t i = 0; i < 16; i++ )
		previous [ i ] = iv [ i ];

	for ( int32_t at = 0; at < padded; at += 16 ) {

		uint8_t block [ 16 ];

		for ( int32_t i = 0; i < 16; i++ )
			block [ i ] = static_cast < uint8_t > ( ( at + i < size ? in [ at + i ] : pad ) ^ previous [ i ] );

		aes_encrypt_block ( key, block, out + at );

		for ( int32_t i = 0; i < 16; i++ )
			previous [ i ] = out [ at + i ];

	}

	return padded;

}

bool wire::aes_gcm_open ( const aes_key& key, const uint8_t* nonce, const uint8_t* in, int32_t size, const uint8_t* tag, uint8_t* out ) {

	uint8_t zero [ 16 ] = { };
	uint8_t h [ 16 ];
	uint8_t state [ 16 ] = { };
	uint8_t counter [ 16 ] = { };
	uint8_t lengths [ 16 ] = { };
	uint8_t first [ 16 ];
	uint8_t expected [ 16 ];

	aes_encrypt_block ( key, zero, h );
	gcm_hash ( h, in, size, state );

	uint64_t bits = static_cast < uint64_t > ( size ) * 8;

	for ( int32_t i = 0; i < 8; i++ )
		lengths [ 15 - i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

	gcm_hash ( h, lengths, 16, state );

	for ( int32_t i = 0; i < 12; i++ )
		counter [ i ] = nonce [ i ];

	counter [ 15 ] = 1;
	aes_encrypt_block ( key, counter, first );

	for ( int32_t i = 0; i < 16; i++ )
		expected [ i ] = static_cast < uint8_t > ( state [ i ] ^ first [ i ] );

	uint8_t difference = 0;

	for ( int32_t i = 0; i < 16; i++ )
		difference |= static_cast < uint8_t > ( expected [ i ] ^ tag [ i ] );

	if ( difference )
		return false;

	if ( !out )
		return true;

	for ( int32_t at = 0, block_number = 2; at < size; at += 16, block_number++ ) {

		uint8_t stream [ 16 ];

		counter [ 12 ] = static_cast < uint8_t > ( block_number >> 24 );
		counter [ 13 ] = static_cast < uint8_t > ( block_number >> 16 );
		counter [ 14 ] = static_cast < uint8_t > ( block_number >> 8 );
		counter [ 15 ] = static_cast < uint8_t > ( block_number );
		aes_encrypt_block ( key, counter, stream );

		for ( int32_t i = 0; i < 16 && at + i < size; i++ )
			out [ at + i ] = static_cast < uint8_t > ( in [ at + i ] ^ stream [ i ] );

	}

	return true;

}