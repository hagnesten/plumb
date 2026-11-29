#pragma once

#include "analysis/machine/machine.h"

namespace analysis {

	bool described_machine ( loader::machine arch );

	const ::isa::description* described_cpu ( const database& db );

	bool described_read ( const database& db, const uint8_t* bytes, size_t size, uint64_t address, machine_ins& out );

	void described_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	word_kind described_classify ( const database& db, const uint8_t* bytes, size_t room );

	uint64_t described_unit ( const database& db );

	bool described_message ( const database& db, wchar_t* out, int32_t room );

}
