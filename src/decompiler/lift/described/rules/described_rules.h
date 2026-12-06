#pragma once

#include "base/types/types.h"

namespace decompiler {

	enum class dop : uint8_t {

		OTHER,
		MOVE,
		LOAD,
		STORE,
		ADD,
		SUB,
		AND,
		OR,
		XOR,
		SHL,
		SHR,
		SAR,
		MUL,
		DIV,
		MOD,
		NEG,
		NOT,
		SWAP,
		BRANCH,
		JUMP,
		CALL,
		RETURN,
		NOP,
		XADD,
		XCHG,
		CMPXCHG,
		SET,
		EXTRACT,
		FIELD,
		SEXT,
		ADDX,
		ABS,
		HIGH,
		NOR,
		ANDN,
		ORN,
		CMP,
		TEST,
		PUSH,
		POP,
		DT,
		MOVT,
		SAVE,
		RESTORE,
		CLEAR,
		LEA,
		PEA,
		LINK,
		UNLK,
		MOVEM,
		STM,
		LM,

	};

	enum class dform : uint8_t {

		NONE,
		TWO,
		THREE,
		UNARY,
		MEMORY_LOAD,
		MEMORY_STORE,
		COMPARE_BRANCH,
		ZERO_BRANCH,
		TARGET,
		FLAG_BRANCH,
		PAIR,

	};

	enum class dcond : uint8_t {

		ALWAYS,
		EQ,
		NE,
		LT,
		LE,
		GT,
		GE,
		TEST,
		NOTEST,
		MINUS,
		PLUS,
		FLAG,
		NOFLAG,
		MASKED,

	};

	struct drule {

		const char* name;
		dop kind;
		dform form;
		uint8_t size;
		dcond cond;
		bool sign;
		bool fetch;
		uint8_t amount;
		bool flags;
		const char* implied = nullptr;

	};

	struct dhelper {

		int32_t number;
		const wchar_t* name;
		int8_t count;

	};

	struct dcpu {

		const char* cpu;
		const drule* rules;
		int32_t count;
		const char* const* registers;
		int32_t register_count;
		int8_t stack;
		int8_t result;
		int8_t first_argument;
		int8_t arguments;
		int8_t zero;
		uint8_t width;
		uint64_t saved;
		uint64_t clobbered;
		const dhelper* helpers;
		int32_t helper_count;
		bool extend_signed;
		bool windowed;
		bool destination_last;
		bool hash_immediates;
		bool alu_flags;
		bool window_save;
		int8_t stack_arguments;
		bool compare_signs;
		int8_t argument_step = 0;
		const char* const* pointers = nullptr;
		int8_t pointer_base = 0;
		int8_t split = 0;
		int8_t second_bank = 0;
		bool file_registers = false;
		bool operand_rules = false;
		bool indexed_suffix = false;
		bool assignment_syntax = false;

	};

	constexpr int32_t described_helper_base = 70000;

	constexpr int32_t described_helper_limit = 512;

	extern const drule ebpf_rules [ ];

	extern const int32_t ebpf_rule_count;

	extern const dhelper ebpf_helpers [ ];

	extern const int32_t ebpf_helper_count;

	extern const drule loongarch_rules [ ];

	extern const int32_t loongarch_rule_count;

	extern const drule nios2_rules [ ];

	extern const int32_t nios2_rule_count;

	extern const drule xtensa_rules [ ];

	extern const int32_t xtensa_rule_count;

	extern const drule msp430_rules [ ];

	extern const int32_t msp430_rule_count;

	extern const drule superh_rules [ ];

	extern const int32_t superh_rule_count;

	extern const drule sparc_rules [ ];

	extern const int32_t sparc_rule_count;

	extern const char* const hexagon_registers [ 36 ];

	extern const drule hexagon_rules [ ];

	extern const int32_t hexagon_rule_count;

	extern const char* const z80_registers [ 13 ];

	extern const drule z80_rules [ ];

	extern const int32_t z80_rule_count;

	extern const char* const sm83_registers [ 11 ];

	extern const drule sm83_rules [ ];

	extern const int32_t sm83_rule_count;

	extern const char* const m6502_registers [ 4 ];

	extern const drule m6502_rules [ ];

	extern const int32_t m6502_rule_count;

	extern const char* const i8051_registers [ 13 ];

	extern const drule i8051_rules [ ];

	extern const int32_t i8051_rule_count;

	extern const char* const pic_registers [ 3 ];

	extern const drule pic_rules [ ];

	extern const int32_t pic_rule_count;

	extern const char* const tricore_registers [ 32 ];

	extern const drule tricore_rules [ ];

	extern const int32_t tricore_rule_count;

	extern const char* const avr_registers [ 33 ];

	extern const char* const avr_pointers [ 3 ];

	extern const drule avr_rules [ ];

	extern const int32_t avr_rule_count;

	extern const drule sparcv9_rules [ ];

	extern const int32_t sparcv9_rule_count;

	extern const char* const m68k_registers [ 16 ];

	extern const drule m68k_rules [ ];

	extern const int32_t m68k_rule_count;

	extern const drule s390x_rules [ ];

	extern const int32_t s390x_rule_count;

	extern const drule arc_rules [ ];

	extern const int32_t arc_rule_count;

	extern const drule v850_rules [ ];

	extern const int32_t v850_rule_count;

	extern const drule m32r_rules [ ];

	extern const int32_t m32r_rule_count;

	extern const dcpu described_cpus [ ];

	extern const int32_t described_cpu_count;

	const dcpu* described_rules_for ( const char* name );

	const drule* described_rule ( const dcpu& cpu, const char* mnemonic );

	int32_t described_register ( const dcpu& cpu, const char* text, int32_t length );

	int32_t described_argument ( const dcpu& cpu, int32_t index );

	const dhelper* described_helper ( const dcpu& cpu, int64_t number, int32_t& id );

	const wchar_t* described_helper_name ( int32_t id );

}