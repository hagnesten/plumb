#pragma once

#include "base/types/types.h"
#include "riscv/instruction/instruction.h"

namespace decompiler {

	enum class rv : uint8_t {

		OTHER,
		LUI,
		AUIPC,
		JAL,
		JALR,
		BRANCH,
		LOAD,
		STORE,
		ALU_IMM,
		ALU_IMM_WORD,
		ALU,
		ALU_WORD,
		FP_LOAD,
		FP_STORE,
		FP_OP,
		FP_FUSED,
		SYSTEM,
		FENCE,
		ATOMIC,

	};

	struct rv_fields {

		uint32_t opcode = 0;
		uint32_t rd = 0;
		uint32_t rs1 = 0;
		uint32_t rs2 = 0;
		uint32_t rs3 = 0;
		uint32_t funct3 = 0;
		uint32_t funct7 = 0;
		int64_t imm_i = 0;
		int64_t imm_s = 0;
		int64_t imm_u = 0;

	};

	constexpr uint64_t rv_float_bits = 0xFFFFFFFF00000000ull;

	rv_fields riscv_fields ( const riscv::instruction& ins );

	rv riscv_kind ( const riscv::instruction& ins );

	uint64_t riscv_gpr_bit ( uint32_t reg );

	uint64_t riscv_fpr_bit ( uint32_t reg );

	bool riscv_is_call ( const riscv::instruction& ins, rv kind );

	bool riscv_is_return ( const riscv::instruction& ins, rv kind );

	bool riscv_fp_to_integer ( const rv_fields& f );

	bool riscv_fp_from_integer ( const rv_fields& f );

	void riscv_effects ( const riscv::instruction& ins, rv kind, uint64_t& use, uint64_t& def );

}