#pragma once

#include "analysis/discovery/discovery.h"

namespace analysis {

	void real_prepare ( engine& e );

	void real_queue ( worker& w, uint64_t address, const real_regs& regs, uint64_t taken );

	void real_refs ( worker& w, const x86::instruction& ins, const real_regs& regs );

	int32_t real_function ( const worker& w, const real_regs& regs, uint8_t vector );

	void real_arguments ( worker& w, const x86::instruction& ins, const real_regs& regs, uint8_t vector, int32_t function );

	bool real_memory_target ( const engine& e, const x86::instruction& ins, const real_regs& regs, uint64_t cs_base, uint64_t& target, uint16_t& segment );

	bool real_code_at ( const database& db, uint64_t target );

	void real_walk ( worker& w, uint64_t seed );

	void real_finish ( database& db, base::list < worker >& workers );

}
