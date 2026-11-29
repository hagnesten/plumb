#pragma once

#include "base/types/types.h"
#include "ppc/instruction/instruction.h"

namespace decompiler {

	bool ppc_starts ( const char* name, const char* head );

	bool ppc_same ( const char* name, const char* text );

	bool ppc_defines_first ( const ppc::instruction& ins );

	uint64_t ppc_operand_bits ( const ppc::operand& item, bool wide );

	void ppc_effects ( const ppc::instruction& ins, bool wide, uint64_t& use, uint64_t& def );

	bool ppc_is_call ( const ppc::instruction& ins );

	bool ppc_is_return ( const ppc::instruction& ins );

	bool ppc_counter_branch ( const ppc::instruction& ins );

	uint32_t ppc_xo ( uint32_t code );

}
