#pragma once

#include "base/types/types.h"

namespace platform {

	constexpr int32_t embedded_library_base = 201;

	constexpr int32_t embedded_library_count = 10;

	bool embedded_library ( int32_t index, const uint8_t*& data, uint64_t& size );

	constexpr int32_t embedded_data_base = 301;

	constexpr int32_t embedded_data_count = 3;

	constexpr int32_t embedded_particle_schema = 0;

	constexpr int32_t embedded_particle_help = 1;

	constexpr int32_t embedded_brand_icon = 2;

	bool embedded_data ( int32_t index, const uint8_t*& data, uint64_t& size );

	extern void* resource_module;

}