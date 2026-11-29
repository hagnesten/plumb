#pragma once

#include "base/types/types.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	constexpr uint64_t root_md5 = 1302;

	constexpr uint64_t root_version = 1303;

	constexpr uint64_t root_sha256 = 1349;

	constexpr uint64_t root_info = 0x41B994;

	constexpr uint64_t type_slot = 0x3000;

	constexpr uint64_t field_slot = 0x3001;

	constexpr uint64_t type_comment_flag = 0x8000;

	uint64_t negative_index ( const database& data, uint32_t back );

	uint64_t address_flags ( const database& data, uint64_t address );

	void read_root ( database& data );

	void read_addresses ( database& data );

}
