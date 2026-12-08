#pragma once

#include "base/types/types.h"

namespace base {

	constexpr uint32_t murmur_seed = 0x31415926u;

	uint32_t murmur2 ( const uint8_t* data, int32_t length, uint32_t seed );

	uint32_t murmur2_lower ( const wchar_t* text, uint32_t seed );

}