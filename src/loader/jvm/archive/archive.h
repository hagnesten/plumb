#pragma once

#include "base/list/list.h"

namespace loader::jvm {

	struct zip_entry {

		uint64_t name = 0;
		uint32_t name_length = 0;
		uint64_t local = 0;
		uint32_t packed = 0;
		uint32_t size = 0;
		uint32_t crc = 0;
		uint16_t method = 0;
		uint16_t flags = 0;

	};

	uint32_t zip_le16 ( const uint8_t* at );

	uint32_t zip_le32 ( const uint8_t* at );

	bool zip_entries ( const uint8_t* data, uint64_t size, base::list < zip_entry >& out );

	bool zip_extract ( const uint8_t* data, uint64_t size, const zip_entry& item, base::list < uint8_t >& out );

	bool zip_name_ends ( const uint8_t* data, const zip_entry& item, const char* suffix );

}
