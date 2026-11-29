#pragma once

#include "base/types/types.h"
#include "analysis/database/database.h"
#include "arm64/instruction/instruction.h"

namespace decompiler {

	uint64_t arm64_entry ( const analysis::database& db, uint64_t function, int32_t depth );

	int32_t arm64_result ( const analysis::database& db, uint64_t function, int32_t depth );

	uint64_t arm64_tail_target ( const analysis::database& db, const arm64::instruction& ins );

	uint64_t arm64_argument_mask ( int32_t integers, int32_t floats );

	uint64_t arm64_stub_slot ( const analysis::database& db, uint64_t address );

}
