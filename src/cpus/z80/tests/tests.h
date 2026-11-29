#pragma once

#include "isa/testing/testing.h"

namespace cpus::z80 {

	extern const isa::text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const isa::flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	bool prefix_rows ( isa::test_report& report );

	int32_t self_test ( wchar_t* report, int32_t room );

}
