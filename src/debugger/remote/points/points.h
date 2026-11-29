#pragma once

#include "base/types/types.h"

namespace debugger::remote {

	bool place ( int32_t type, uint64_t address, int32_t length, bool insert );

	int32_t find_placed ( uint64_t address, int32_t type );

	void sync_points ( );

	bool user_point ( uint64_t address );

	bool add_temporary ( uint64_t address );

	void remove_temporary ( uint64_t address );

}
