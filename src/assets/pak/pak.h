#pragma once

#include "assets/model/model.h"

namespace assets {

	constexpr uint32_t pak_magic = 0x5A6F12E1;

	constexpr int32_t pak_footer = 44;

	bool open_pak ( const uint8_t* data, uint64_t size, asset_archive& out );

	bool extract_pak ( const asset_archive& archive, const asset_entry& entry, base::list < uint8_t >& out );

	bool read_fstring ( const uint8_t* data, uint64_t size, uint64_t& at, base::text& out );

	uint64_t pak_entry_header ( int32_t version, uint32_t compression, uint32_t blocks );

}