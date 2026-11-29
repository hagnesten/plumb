#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	constexpr uint32_t flag_has_name = 0x4000;

	constexpr uint32_t flag_dummy_name = 0x8000;

	bool read_flags ( const uint8_t* data, uint64_t size, bool wide, flag_map& out, base::writer& problem );

	bool flags_at ( const flag_map& map, uint64_t address, uint32_t& flags );

}
