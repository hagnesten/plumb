#pragma once

#include "base/types/types.h"

namespace wire {

	uint32_t rotate_left ( uint32_t value, int32_t count );

	void chacha_block ( const uint8_t* key, uint32_t counter, const uint8_t* nonce, uint8_t* out );

	void chacha_xor ( const uint8_t* key, uint32_t counter, const uint8_t* nonce, const uint8_t* in, uint8_t* out, int32_t size );

	void poly1305_tag ( const uint8_t* key, const uint8_t* data, int32_t size, uint8_t* tag );

	void chacha_poly_seal ( const uint8_t* key, const uint8_t* nonce, const uint8_t* in, int32_t size, uint8_t* out, uint8_t* tag );

	bool chacha_poly_open ( const uint8_t* key, const uint8_t* nonce, const uint8_t* in, int32_t size, const uint8_t* tag, uint8_t* out );

}