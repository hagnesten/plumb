#pragma once

#include "isa/testing/testing.h"

namespace cpus::sm83 {

	extern const isa::text_case base_cases [ ];

	extern const int32_t base_case_count;

	extern const isa::text_case prefixed_cases [ ];

	extern const int32_t prefixed_case_count;

	extern const isa::text_case invalid_cases [ ];

	extern const int32_t invalid_case_count;

	extern const isa::flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	int32_t self_test ( wchar_t* report, int32_t room );

}
