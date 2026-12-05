#pragma once

#include "base/types/types.h"
#include "analysis/database/database.h"
#include "arm32/instruction/instruction.h"

namespace decompiler {

	bool arm32_hard_float ( const analysis::database& db );

	uint64_t arm32_arguments ( bool hard );

	uint64_t arm32_clobbered ( );

	uint64_t arm32_argument_mask ( int32_t integers, int32_t singles );

	bool arm32_decode_at ( const analysis::database& db, uint64_t address, arm32::instruction& out );

	uint64_t arm32_entry_live ( const analysis::database& db, uint64_t function );

	int32_t arm32_result ( const analysis::database& db, uint64_t function );

}