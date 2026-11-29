#pragma once

#include "analysis/database/database.h"

namespace analysis {

	const real_regs* real_regs_at ( const database& db, uint64_t address );

	uint64_t real_cs_base ( const database& db, uint64_t address );

	bool real_operand ( const database& db, const x86::instruction& ins, const x86::operand& item, bool whole, uint64_t& linear );

	bool real_far ( const x86::operand& item, uint64_t& linear );

}
