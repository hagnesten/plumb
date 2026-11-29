#pragma once

#include "base/types/types.h"

namespace base {

	bool read_unsigned ( const uint8_t* data, uint64_t size, uint64_t& at, uint64_t& value, int32_t bits = 64 );

	bool read_signed ( const uint8_t* data, uint64_t size, uint64_t& at, int64_t& value, int32_t bits = 64 );

	bool read_u32 ( const uint8_t* data, uint64_t size, uint64_t& at, uint32_t& value );

}
