#pragma once

#include "decompiler/builder/builder.h"
#include "decompiler/lift/described/operands/described_operands.h"

namespace decompiler {

	const dcpu* described_table ( const analysis::database& db );

	uint64_t described_call_uses ( builder& b, const dcpu& cpu, const dins& ins, uint64_t written );

	uint64_t described_call_mask ( builder& b, const dcpu& cpu, const dins& ins, uint64_t written );

}