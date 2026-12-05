#pragma once

#include "base/types/types.h"

namespace decompiler {

	struct arm32_case {

		uint64_t function;
		const wchar_t* text;

	};

	struct arm32_sample {

		const uint8_t* bytes;
		int32_t size;
		const wchar_t* options;
		const uint64_t* functions;
		int32_t function_count;
		const arm32_case* cases;
		int32_t case_count;
		const wchar_t* label;

	};

	extern const uint8_t arm32_thumb_bytes [ ];

	extern const int32_t arm32_thumb_size;

	extern const uint64_t arm32_thumb_functions [ ];

	extern const int32_t arm32_thumb_function_count;

	extern const arm32_case arm32_thumb_cases [ ];

	extern const int32_t arm32_thumb_case_count;

	extern const uint8_t arm32_arm_bytes [ ];

	extern const int32_t arm32_arm_size;

	extern const uint64_t arm32_arm_functions [ ];

	extern const int32_t arm32_arm_function_count;

	extern const arm32_case arm32_arm_cases [ ];

	extern const int32_t arm32_arm_case_count;

	int32_t arm32_self_test ( wchar_t* report, int32_t room );

}