#pragma once

#include "decompiler/builder/builder.h"
#include "decompiler/lift/arm64/effects/arm64_effects.h"
#include "arm64/instruction/instruction.h"
#include "base/list/list.h"

namespace decompiler {

	uint64_t arm64_register_target ( const base::list < arm64::instruction >& list, int32_t at, uint8_t reg, bool& slot );

	uint64_t arm64_call_uses ( builder& b, const base::list < arm64::instruction >& list, int32_t at, a64 kind, uint64_t written );

	uint32_t arm64_write_bits ( uint64_t def );

	void arm64_fold_quotients ( builder& b );

}
