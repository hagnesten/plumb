#pragma once

#include "base/types/types.h"

namespace base {

	int64_t find_bytes ( const uint8_t* data, uint64_t size, const uint8_t* needle, uint64_t length, uint64_t start = 0 );

	int64_t find_text ( const uint8_t* data, uint64_t size, const char* text, uint64_t start = 0 );

	uint8_t fold_byte ( uint8_t value );

}
