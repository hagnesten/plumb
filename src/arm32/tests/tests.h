#pragma once

#include "base/types/types.h"
#include "arm32/instruction/instruction.h"

namespace arm32 {

	int32_t self_test ( wchar_t* report, int32_t room );

	struct text_case {

		mode state;
		uint8_t it;
		uint32_t code;
		const wchar_t* text;

	};

	struct flow_case {

		mode state;
		uint32_t code;
		flow control;
		uint64_t target;
		uint64_t reference;

	};

	struct block_case {

		uint32_t code;
		uint8_t it;
		const wchar_t* text;

	};

	extern const text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	extern const block_case block_cases [ ];

	extern const int32_t block_case_count;

	constexpr uint64_t test_base = 0x400000;

	bool test_name ( void* context, uint64_t address, wchar_t* out, int32_t room );

	bool decode_word ( mode state, uint32_t code, uint64_t address, uint8_t it, instruction& out );

}
