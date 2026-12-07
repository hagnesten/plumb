#pragma once

#include "assets/model/model.h"

namespace assets {

	constexpr int32_t iostore_header = 144;

	constexpr int32_t iostore_magic_length = 16;

	uint64_t read_u40_big ( const uint8_t* data );

	bool open_iostore ( const uint8_t* data, uint64_t size, asset_archive& out );

	bool extract_iostore ( const asset_archive& archive, const asset_entry& entry, base::list < uint8_t >& out );

}