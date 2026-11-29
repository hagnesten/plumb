#pragma once

#include "base/types/types.h"
#include "arm64/instruction/instruction.h"

namespace arm64 {

	int32_t self_test ( wchar_t* report, int32_t room );

	struct text_case {

		uint32_t code;
		const wchar_t* text;

	};

	struct flow_case {

		uint32_t code;
		flow control;
		uint64_t target;

	};

	extern const text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	constexpr uint64_t test_base = 0x400000;

	bool test_name ( void* context, uint64_t address, wchar_t* out, int32_t room );

	bool decode_word ( uint32_t code, uint64_t address, instruction& out );

}
