#pragma once

#include "base/types/types.h"

namespace wire {

	struct rc4_context {

		uint8_t table [ 256 ] = { };
		uint8_t i = 0;
		uint8_t j = 0;

	};

	void rc4_start ( rc4_context& context, const uint8_t* key, int32_t size );

	void rc4_apply ( rc4_context& context, uint8_t* data, int32_t size );

	void xor_rolling ( const uint8_t* key, int32_t key_size, uint64_t position, const uint8_t* in, uint8_t* out, int32_t size );

	uint32_t sha_rotate ( uint32_t value, int32_t count );

	void sha256 ( const uint8_t* data, int32_t size, uint8_t* digest );

	void derive_key ( const uint8_t* key, int32_t key_size, uint32_t generation, uint8_t* out );

}