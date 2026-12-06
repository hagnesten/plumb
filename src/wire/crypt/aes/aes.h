#pragma once

#include "base/types/types.h"

namespace wire {

	constexpr int32_t aes_block = 16;

	constexpr int32_t aes_schedule_room = 240;

	extern uint8_t aes_sbox [ 256 ];

	extern uint8_t aes_inverse_sbox [ 256 ];

	extern bool aes_ready;

	struct aes_key {

		uint8_t round_keys [ aes_schedule_room ] = { };
		int32_t rounds = 0;

	};

	void aes_prepare ( );

	uint8_t aes_double ( uint8_t value );

	uint8_t aes_multiply ( uint8_t value, uint8_t by );

	bool aes_expand ( const uint8_t* key, int32_t bytes, aes_key& out );

	void aes_encrypt_block ( const aes_key& key, const uint8_t* in, uint8_t* out );

	void aes_decrypt_block ( const aes_key& key, const uint8_t* in, uint8_t* out );

	bool aes_cbc_decrypt ( const aes_key& key, const uint8_t* iv, const uint8_t* in, int32_t size, uint8_t* out, int32_t& produced );

	void gcm_multiply ( const uint8_t* x, const uint8_t* h, uint8_t* out );

	void gcm_hash ( const uint8_t* h, const uint8_t* data, int32_t size, uint8_t* state );

	bool aes_gcm_open ( const aes_key& key, const uint8_t* nonce, const uint8_t* in, int32_t size, const uint8_t* tag, uint8_t* out );

	void aes_gcm_seal ( const aes_key& key, const uint8_t* nonce, const uint8_t* in, int32_t size, uint8_t* out, uint8_t* tag );

	int32_t aes_cbc_encrypt ( const aes_key& key, const uint8_t* iv, const uint8_t* in, int32_t size, uint8_t* out );

}