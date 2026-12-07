#pragma once

#include "base/types/types.h"

namespace base {

	extern const uint32_t md5_sines [ 64 ];

	extern const uint8_t md5_shifts [ 64 ];

	struct md5_state {

		uint32_t words [ 4 ] = { 0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u };
		uint8_t pending [ 64 ] = { };
		uint32_t pending_size = 0;
		uint64_t total = 0;

	};

	void md5_block ( md5_state& state, const uint8_t* block );

	void md5_update ( md5_state& state, const uint8_t* data, uint64_t size );

	void md5_finish ( md5_state& state, uint8_t* digest );

	void md5 ( const uint8_t* data, uint64_t size, uint8_t* digest );

}