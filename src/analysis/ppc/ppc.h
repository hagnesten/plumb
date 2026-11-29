#pragma once

#include "analysis/machine/machine.h"

namespace analysis {

	int64_t ppc_extend ( uint64_t value, int32_t width );

	uint64_t ppc_rotate ( uint64_t value, uint32_t amount, bool word );

	uint64_t ppc_mask ( uint32_t first, uint32_t last );

	uint32_t ppc_written ( const ppc::instruction& p );

	uint64_t ppc_entry ( const database& db, uint64_t target );

	bool ppc_source ( const database& db, uint64_t address, uint32_t spr, uint32_t& reg );

	void ppc_compare ( machine_regs& regs, uint32_t reg, uint32_t field, uint64_t bound );

	void ppc_bound ( const machine_regs& regs, uint32_t code, machine_effect& out );

	bool ppc_memory ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	bool ppc_indexed ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	bool ppc_rotated ( const database& db, machine_regs& regs, const machine_ins& ins );

	bool ppc_fixed ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	void ppc_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	word_kind ppc_classify ( const database& db, const uint8_t* bytes, size_t room );

	void ppc_tables ( database& db, const loader::binary& file );

	void ppc_absolute ( const database& db, machine_regs& regs, uint32_t to, uint64_t address, uint32_t width, bool sign, machine_effect& out );

	int64_t ppc_displacement ( const ppc::instruction& p );

	bool ppc_prefixed ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	bool ppc_link_value ( const database& db, uint64_t address, uint64_t& value );

	void ppc_constant ( const database& db, machine_regs& regs, uint32_t to, uint64_t address );

	int32_t ppc_stub_import ( const engine& e, uint64_t start );

}
