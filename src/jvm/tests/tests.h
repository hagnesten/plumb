#pragma once

#include "base/types/types.h"
#include "jvm/instruction/instruction.h"

namespace jvm {

	int32_t self_test ( wchar_t* report, int32_t room );

	struct text_case {

		uint8_t bytes [ 32 ];
		uint8_t length;
		uint8_t at;
		const wchar_t* text;

	};

	extern const text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const uint8_t sample_class [ ];

	extern const int32_t sample_class_size;

	constexpr uint64_t test_base = 0x10000;

}
