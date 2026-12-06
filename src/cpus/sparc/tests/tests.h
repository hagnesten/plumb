#pragma once

#include "isa/testing/testing.h"

namespace cpus::sparc {

	extern const isa::text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const isa::text_case narrow_cases [ ];

	extern const int32_t narrow_case_count;

	extern const isa::text_case wide_cases [ ];

	extern const int32_t wide_case_count;

	extern const isa::flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	int32_t self_test ( wchar_t* report, int32_t room );

}