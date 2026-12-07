#pragma once

#include "assets/model/model.h"
#include "loader/images/images.h"

namespace assets {

	constexpr int32_t vtex_dxt1 = 1;

	constexpr int32_t vtex_dxt5 = 2;

	constexpr int32_t vtex_rgba8888 = 4;

	constexpr int32_t vtex_bgra8888 = 28;

	bool find_resource_block ( const uint8_t* data, uint64_t size, const char* name, uint64_t& offset, uint64_t& length );

	uint64_t vtex_mip_bytes ( int32_t format, int32_t width, int32_t height );

	bool decode_vtex ( const uint8_t* data, uint64_t size, loader::picture& out, base::text& problem );

}