#pragma once

#include "analysis/machine/machine.h"
#include "isa/tracking/tracking.h"

namespace analysis {

	bool described_machine ( loader::machine arch );

	const ::isa::description* described_cpu ( const database& db );

	const ::isa::description* described_variant ( const database& db, uint8_t state );

	bool described_read ( const database& db, const uint8_t* bytes, size_t size, uint64_t address, uint8_t state, machine_ins& out );

	void described_load ( const machine_regs& regs, ::isa::tracked& state );

	void described_store ( machine_regs& regs, const ::isa::tracked& state );

	void described_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	uint32_t described_count ( const database& db, const jump_table& table, uint64_t jump );

	word_kind described_classify ( const database& db, const uint8_t* bytes, size_t room );

	word_kind described_scan ( const database& db, const uint8_t* bytes, size_t room );

	uint64_t described_unit ( const database& db );

	bool described_modal ( const database& db );

	bool described_delayed ( const database& db );

	uint32_t described_clobbered ( const database& db );

	uint8_t described_mode ( const code_map& map, uint64_t offset );

	void described_mark ( code_map& map, uint64_t offset, uint8_t state );

	bool described_fork ( const machine_ins& ins, uint64_t& to );

	bool described_message ( const database& db, wchar_t* out, int32_t room );

}
