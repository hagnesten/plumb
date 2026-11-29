#pragma once

#include "base/types/types.h"
#include "mips/instruction/instruction.h"

namespace mips {

	int32_t self_test ( wchar_t* report, int32_t room );

	enum test_mode : uint8_t {

		M32 = 0,
		M64 = 1,
		R6 = 2,
		R664 = 3,

	};

	struct text_case {

		uint32_t code;
		uint8_t mode;
		const wchar_t* text;

	};

	struct flow_case {

		uint32_t code;
		uint8_t mode;
		flow control;
		bool delay;
		uint64_t target;

	};

	extern const text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	constexpr uint64_t test_base = 0x400000;

	variant test_variant ( uint8_t mode, bool big );

	bool decode_word ( uint32_t code, const variant& mode, uint64_t address, instruction& out );

}
