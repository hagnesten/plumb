#pragma once

#include "base/types/types.h"
#include "riscv/instruction/instruction.h"

namespace riscv {

	int32_t self_test ( wchar_t* report, int32_t room );

	struct text_case {

		uint32_t code;
		uint8_t xlen;
		const wchar_t* text;

	};

	struct flow_case {

		uint32_t code;
		uint8_t xlen;
		flow control;
		uint64_t target;

	};

	struct pair_case {

		uint32_t high;
		uint32_t low;
		uint8_t xlen;
		uint64_t target;

	};

	extern const text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	extern const pair_case pair_cases [ ];

	extern const int32_t pair_case_count;

	constexpr uint64_t test_base = 0x10000;

	bool decode_word ( uint32_t code, uint32_t xlen, uint64_t address, instruction& out );

}
