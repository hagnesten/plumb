#pragma once

#include "analysis/machine/machine.h"

namespace analysis {

	bool arm32_named ( const arm32::instruction& ins, const char* base );

	bool arm32_starts ( const arm32::instruction& ins, const char* prefix );

	uint32_t arm32_written ( const arm32::instruction& ins );

	uint32_t arm32_width ( const arm32::instruction& ins, bool& sign );

	bool arm32_value ( const machine_regs& regs, uint64_t pc, uint32_t reg, uint64_t& value );

	void arm32_limit ( machine_regs& regs, const arm32::instruction& ins, machine_effect& out );

	void arm32_literal ( const database& db, machine_regs& regs, const machine_ins& ins, uint64_t label, uint32_t& produced, machine_effect& out );

	void arm32_memory ( const database& db, machine_regs& regs, const machine_ins& ins, uint64_t pc, uint32_t& produced, machine_effect& out );

	void arm32_arithmetic ( const database& db, machine_regs& regs, const machine_ins& ins, uint64_t pc, uint32_t& produced, machine_effect& out );

	void arm32_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	word_kind arm32_classify ( const uint8_t* bytes, size_t room, bool thumb );

}
