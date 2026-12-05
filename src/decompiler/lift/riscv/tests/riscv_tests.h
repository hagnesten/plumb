#pragma once

#include "base/types/types.h"
#include "decompiler/lift/arm32/tests/arm32_tests.h"

namespace decompiler {

	extern const uint8_t riscv_sample_bytes [ ];

	extern const int32_t riscv_sample_size;

	extern const uint64_t riscv_sample_functions [ ];

	extern const int32_t riscv_sample_function_count;

	extern const arm32_case riscv_sample_cases [ ];

	extern const int32_t riscv_sample_case_count;

	int32_t riscv_self_test ( wchar_t* report, int32_t room );

}