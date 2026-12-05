#pragma once

#include "procinfo/model/model.h"

namespace procinfo {

	constexpr int32_t handle_limit = 20000;

	constexpr uint32_t handle_entry_size = 0x28;

	int32_t list_handles ( uint32_t id, base::list < handle_row >& out );

}
