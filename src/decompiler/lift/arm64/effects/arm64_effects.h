#pragma once

#include "base/types/types.h"
#include "arm64/instruction/instruction.h"

namespace decompiler {

	enum class a64 : uint8_t {

		OTHER,
		NOP,
		MOV,
		MVN,
		MOVZ,
		MOVN,
		MOVK,
		ADR,
		ADRP,
		ADD,
		ADDS,
		SUB,
		SUBS,
		CMP,
		CMN,
		NEG,
		NEGS,
		ADC,
		ADCS,
		SBC,
		SBCS,
		NGC,
		AND,
		ANDS,
		ORR,
		EOR,
		BIC,
		BICS,
		ORN,
		EON,
		TST,
		LSL,
		LSR,
		ASR,
		ROR,
		EXTR,
		SXTB,
		SXTH,
		SXTW,
		UXTB,
		UXTH,
		UBFX,
		SBFX,
		UBFIZ,
		SBFIZ,
		BFI,
		BFXIL,
		BFC,
		MUL,
		MNEG,
		MADD,
		MSUB,
		SMULL,
		UMULL,
		SMADDL,
		UMADDL,
		SMSUBL,
		UMSUBL,
		SMNEGL,
		UMNEGL,
		SMULH,
		UMULH,
		UDIV,
		SDIV,
		CSEL,
		CSINC,
		CSINV,
		CSNEG,
		CSET,
		CSETM,
		CINC,
		CINV,
		CNEG,
		CCMP,
		CCMN,
		CLZ,
		CLS,
		RBIT,
		REV,
		REV16,
		REV32,
		CTZ,
		CNT,
		ABS,
		LOAD,
		STORE,
		B,
		BL,
		BR,
		BLR,
		RET,
		CBZ,
		CBNZ,
		TBZ,
		TBNZ,
		BCOND,
		FMOV,
		FADD,
		FSUB,
		FMUL,
		FDIV,
		FNMUL,
		FNEG,
		FABS,
		FSQRT,
		FMADD,
		FMSUB,
		FNMADD,
		FNMSUB,
		FMAX,
		FMIN,
		FMAXNM,
		FMINNM,
		FCVT,
		SCVTF,
		UCVTF,
		FCVTZS,
		FCVTZU,
		FCVTAS,
		FCVTAU,
		FCVTMS,
		FCVTMU,
		FCVTPS,
		FCVTPU,
		FCVTNS,
		FCVTNU,
		FRINTM,
		FRINTP,
		FRINTZ,
		FRINTA,
		FRINTN,
		FRINTX,
		FRINTI,
		FCMP,
		FCMPE,
		FCCMP,
		FCCMPE,
		FCSEL,
		MOVI,
		SVC,
		BRK,
		UDF,
		HLT,
		MRS,
		MSR,

	};

	struct a64_name {

		const char* text;
		a64 kind;

	};

	struct a64_access {

		uint8_t size = 0;
		uint8_t bits = 0;
		bool load = false;
		bool pair = false;

	};

	constexpr uint64_t a64_vectors = 0xFFFFFFFF00000000ull;

	constexpr uint64_t a64_arguments = 0xFFull | ( 0xFFull << 32 );

	constexpr uint64_t a64_clobbered = 0x7FFFFull | ( 1ull << 30 ) | ( 0xFFull << 32 ) | ( 0xFFFFull << 48 );

	extern const a64_name a64_names [ ];

	extern const int32_t a64_name_count;

	extern const char* const a64_load_bases [ ];

	extern const int32_t a64_load_base_count;

	extern const char* const a64_store_bases [ ];

	extern const int32_t a64_store_base_count;

	extern const char* const a64_suffixes [ 6 ];

	extern const char* const a64_merging_names [ ];

	extern const int32_t a64_merging_count;

	bool a64_merging ( const char* name );

	bool a64_same_name ( const char* a, const char* b );

	bool a64_joined_name ( const char* text, const char* head, const char* tail );

	void a64_operand_regs ( const arm64::operand& item, uint64_t& mask );

	a64 a64_kind ( const arm64::instruction& ins );

	bool a64_memory ( const arm64::instruction& ins, a64_access& out );

	int32_t a64_slot ( const arm64::operand& item );

	uint8_t a64_width ( arm64::bank size );

	bool a64_zero ( const arm64::operand& item );

	bool a64_stack ( const arm64::operand& item );

	int32_t a64_memory_index ( const arm64::instruction& ins );

	void a64_effects ( const arm64::instruction& ins, a64 kind, uint64_t& use, uint64_t& def );

	uint64_t a64_bit ( int32_t slot );

}
