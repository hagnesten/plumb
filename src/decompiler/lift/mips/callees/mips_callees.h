#pragma once

#include "base/types/types.h"
#include "analysis/database/database.h"
#include "mips/instruction/instruction.h"

namespace decompiler {

	bool mips_wide_abi ( const analysis::database& db );

	uint64_t mips_arguments ( bool wide_abi );

	uint64_t mips_clobbered ( );

	uint64_t mips_argument_mask ( int32_t integers, int32_t floats, bool wide_abi );

	bool mips_decode_at ( const analysis::database& db, uint64_t address, mips::instruction& out );

	void mips_order ( base::list < mips::instruction >& list );

	uint64_t mips_entry_live ( const analysis::database& db, uint64_t function );

	int32_t mips_result ( const analysis::database& db, uint64_t function );

}