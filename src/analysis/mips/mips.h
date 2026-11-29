#pragma once

#include "analysis/machine/machine.h"

namespace analysis {

	int64_t mips_extend ( uint64_t value, int32_t width );

	bool mips_relative ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	void mips_special ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	bool mips_memory (const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	void mips_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	word_kind mips_classify ( const database& db, const uint8_t* bytes, size_t room );

}
