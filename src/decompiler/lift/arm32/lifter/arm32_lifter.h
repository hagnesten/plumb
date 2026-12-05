#pragma once

#include "decompiler/builder/builder.h"
#include "arm32/instruction/instruction.h"
#include "decompiler/lift/arm32/effects/arm32_effects.h"

namespace decompiler {

	struct a32_split {

		base::list < int32_t > guard;
		base::list < uint8_t > guarded;
		base::list < int32_t > flags_from;

	};

	void arm32_split_predicated ( builder& b, a32_split& out );

	uint64_t arm32_call_uses ( builder& b, const arm32::instruction& ins, uint64_t written );

	bool arm32_tail_branch ( const builder& b, const arm32::instruction& ins, a32 kind );

	bool arm32_conditional_return ( const arm32::instruction& ins, a32 kind );

}