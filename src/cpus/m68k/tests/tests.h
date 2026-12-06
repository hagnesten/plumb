#pragma once

#include "isa/testing/testing.h"

namespace cpus::m68k {

	extern const isa::text_case base_cases [ ];

	extern const int32_t base_case_count;

	extern const isa::text_case wide_cases [ ];

	extern const int32_t wide_case_count;

	extern const isa::text_case coldfire_cases [ ];

	extern const int32_t coldfire_case_count;

	extern const isa::text_case base_invalid [ ];

	extern const int32_t base_invalid_count;

	extern const isa::text_case llvm_cases [ ];

	extern const int32_t llvm_case_count;

	extern const isa::text_case llvm_base_invalid [ ];

	extern const int32_t llvm_base_invalid_count;

	extern const isa::flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	int32_t self_test ( wchar_t* report, int32_t room );

}