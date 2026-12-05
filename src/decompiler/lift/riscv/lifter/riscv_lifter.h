#pragma once

#include "decompiler/builder/builder.h"
#include "riscv/instruction/instruction.h"
#include "decompiler/lift/riscv/effects/riscv_effects.h"

namespace decompiler {

	uint64_t riscv_call_uses ( builder& b, const riscv::instruction& ins, uint64_t written );

	bool riscv_tail_jump ( const builder& b, const riscv::instruction& ins, rv kind );

}