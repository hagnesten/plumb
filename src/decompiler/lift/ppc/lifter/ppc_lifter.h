#pragma once

#include "decompiler/builder/builder.h"
#include "ppc/instruction/instruction.h"
#include "base/list/list.h"

namespace decompiler {

	uint64_t ppc_call_uses ( builder& b, const ppc::instruction& ins, uint64_t written );

	uint32_t ppc_write_bits ( uint64_t def );

	bool ppc_tail_branch ( const builder& b, const ppc::instruction& ins );

}
