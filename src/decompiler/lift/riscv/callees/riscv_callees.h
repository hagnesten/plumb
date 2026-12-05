#pragma once

#include "base/types/types.h"
#include "analysis/database/database.h"
#include "riscv/instruction/instruction.h"

namespace decompiler {

	uint64_t riscv_arguments ( );

	uint64_t riscv_clobbered ( );

	uint64_t riscv_argument_mask ( int32_t integers, int32_t floats );

	bool riscv_decode_at ( const analysis::database& db, uint64_t address, riscv::instruction& out );

	uint64_t riscv_entry_live ( const analysis::database& db, uint64_t function );

	int32_t riscv_result ( const analysis::database& db, uint64_t function );

}