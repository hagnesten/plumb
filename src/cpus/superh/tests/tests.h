#pragma once

#include "isa/testing/testing.h"

namespace cpus::superh {

	extern const isa::text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const isa::text_case big_cases [ ];

	extern const int32_t big_case_count;

	extern const isa::text_case older_invalid [ ];

	extern const int32_t older_invalid_count;

	extern const isa::flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	int32_t self_test ( wchar_t* report, int32_t room );

}
