#pragma once

#include "base/types/types.h"
#include "analysis/database/database.h"
#include "ppc/instruction/instruction.h"

namespace decompiler {

	constexpr uint64_t ppc_ctr = 1ull << 1;

	constexpr uint64_t ppc_float_bits = 0xFFFFFFFF00000000ull;

	uint8_t ppc_convention ( const analysis::database& db );

	uint64_t ppc_gpr_bit ( uint32_t reg, bool wide );

	uint64_t ppc_fpr_bit ( uint32_t reg );

	uint64_t ppc_arguments ( bool wide );

	uint64_t ppc_clobbered ( );

	uint64_t ppc_argument_mask ( int32_t integers, int32_t floats );

	bool ppc_decode_at ( const analysis::database& db, uint64_t address, ppc::instruction& out );

	uint64_t ppc_global_entry ( const analysis::database& db, uint64_t address );

	uint64_t ppc_entry_live ( const analysis::database& db, uint64_t function );

	int32_t ppc_result ( const analysis::database& db, uint64_t function );

	uint64_t ppc_stub_slot ( const analysis::database& db, uint64_t address );

}