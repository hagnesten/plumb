#pragma once

#include "base/types/types.h"

namespace platform {

	constexpr int32_t embedded_library_base = 201;

	constexpr int32_t embedded_library_count = 10;

	bool embedded_library ( int32_t index, const uint8_t*& data, uint64_t& size );

}