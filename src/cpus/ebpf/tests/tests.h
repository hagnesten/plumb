#pragma once

#include "isa/testing/testing.h"

namespace cpus::ebpf {

	extern const isa::text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const isa::flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	extern const isa::text_case classic_cases [ ];

	extern const int32_t classic_case_count;

	extern const isa::flow_case classic_flows [ ];

	extern const int32_t classic_flow_count;

	extern const isa::text_case big_cases [ ];

	extern const int32_t big_case_count;

	void fork_cases ( isa::test_report& report );

	int32_t self_test ( wchar_t* report, int32_t room );

}
