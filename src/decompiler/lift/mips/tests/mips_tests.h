#pragma once

#include "base/types/types.h"
#include "decompiler/lift/arm32/tests/arm32_tests.h"

namespace decompiler {

	extern const uint8_t mips_abs_bytes [ ];

	extern const uint8_t mips_search_bytes [ ];

	extern const uint64_t mips_abs_functions [ ];

	extern const uint64_t mips_search_functions [ ];

	extern const arm32_case mips_abs_cases [ ];

	extern const arm32_case mips_search_cases [ ];

	int32_t mips_self_test ( wchar_t* report, int32_t room );

}