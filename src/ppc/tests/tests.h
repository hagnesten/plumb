#pragma once

#include "base/types/types.h"
#include "ppc/instruction/instruction.h"

namespace ppc {

	int32_t self_test ( wchar_t* report, int32_t room );

	enum test_mode : uint8_t {

		P32 = 0,
		P64 = 1,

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
		bool conditional;
		uint64_t target;

	};

	extern const text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	constexpr uint64_t test_base = 0x10000000;

	variant test_variant ( uint8_t mode, bool big );

	bool decode_word ( uint32_t code, const variant& mode, uint64_t address, instruction& out );

}
