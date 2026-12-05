#pragma once

#include "decompiler/builder/builder.h"
#include "mips/instruction/instruction.h"

namespace decompiler {

	uint64_t mips_call_uses ( builder& b, const mips::instruction& ins, uint64_t written );

	bool mips_tail_jump ( const builder& b, const mips::instruction& ins );

	int32_t mips_branch_index ( const base::list < mips::instruction >& list );

	void mips_direct_calls ( builder& b );

}