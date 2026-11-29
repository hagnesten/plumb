#pragma once

#include "analysis/machine/machine.h"

namespace analysis {

	int64_t riscv_extend ( uint64_t value, int32_t width );

	void riscv_immediate ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	void riscv_register ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	void riscv_branch ( const machine_regs& regs, const machine_ins& ins, machine_effect& out );

	void riscv_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	word_kind riscv_classify ( const uint8_t* bytes, size_t room );

}
