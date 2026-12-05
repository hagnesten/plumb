#pragma once

#include "base/types/types.h"
#include "mips/instruction/instruction.h"

namespace decompiler {

	struct mips_fields {

		uint32_t opcode = 0;
		uint32_t rs = 0;
		uint32_t rt = 0;
		uint32_t rd = 0;
		uint32_t shamt = 0;
		uint32_t funct = 0;
		int64_t imm = 0;
		uint32_t uimm = 0;

	};

	constexpr uint64_t mips_float_bits = 0xFFFFFFFF00000000ull;

	mips_fields mips_split ( const mips::instruction& ins );

	uint64_t mips_gpr_bit ( uint32_t reg );

	uint64_t mips_fpr_bit ( uint32_t reg );

	bool mips_is_call ( const mips::instruction& ins );

	bool mips_is_return ( const mips::instruction& ins );

	bool mips_is_branch ( const mips::instruction& ins );

	bool mips_is_jump ( const mips::instruction& ins );

	void mips_effects ( const mips::instruction& ins, uint64_t& use, uint64_t& def );

}