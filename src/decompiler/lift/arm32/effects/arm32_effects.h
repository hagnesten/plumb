#pragma once

#include "base/types/types.h"
#include "arm32/instruction/instruction.h"

namespace decompiler {

	enum class a32 : uint8_t {

		OTHER,
		MOV,
		MVN,
		ADD,
		ADC,
		SUB,
		SBC,
		RSB,
		RSC,
		AND,
		ORR,
		EOR,
		BIC,
		ORN,
		CMP,
		CMN,
		TST,
		TEQ,
		LSL,
		LSR,
		ASR,
		ROR,
		RRX,
		MUL,
		MLA,
		MLS,
		UMULL,
		SMULL,
		UMLAL,
		SMLAL,
		SDIV,
		UDIV,
		CLZ,
		REV,
		REV16,
		RBIT,
		UXTB,
		UXTH,
		SXTB,
		SXTH,
		UXTAB,
		UXTAH,
		SXTAB,
		SXTAH,
		UBFX,
		SBFX,
		BFI,
		BFC,
		MOVW,
		MOVT,
		ADR,
		LOAD,
		STORE,
		LDM,
		STM,
		PUSH,
		POP,
		B,
		BL,
		BX,
		BLX,
		CBZ,
		CBNZ,
		TBB,
		TBH,
		IT,
		NOP,
		VLDR,
		VSTR,
		VMOV,
		VADD,
		VSUB,
		VMUL,
		VDIV,
		VNEG,
		VABS,
		VSQRT,
		VCVT,
		VCMP,
		VMRS,
		VPUSH,
		VPOP,
		VMLA,
		VMLS,
		VLDM,
		VSTM,
		SVC,
		BARRIER,

	};

	struct a32_access {

		uint8_t size = 4;
		bool sign = false;
		bool pair = false;
		bool exclusive = false;

	};

	constexpr uint64_t a32_float_bits = 0xFFFFFFFF00000000ull;

	constexpr uint64_t a32_lr = 1ull << 14;

	a32 arm32_kind ( const arm32::instruction& ins );

	a32_access arm32_access ( const arm32::instruction& ins );

	bool arm32_base_is ( const arm32::instruction& ins, const char* base );

	uint64_t arm32_reg_bit ( const arm32::operand& item );

	uint64_t arm32_fp_bits ( arm32::bank size, uint32_t number );

	bool arm32_writes_flags ( const arm32::instruction& ins, a32 kind );

	bool arm32_is_return ( const arm32::instruction& ins, a32 kind );

	bool arm32_is_call ( a32 kind );

	void arm32_effects ( const arm32::instruction& ins, a32 kind, uint64_t& use, uint64_t& def );

}