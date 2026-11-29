#pragma once

#include "isa/testing/testing.h"

namespace cpus::m6502 {

	extern const isa::text_case base_cases [ ];

	extern const int32_t base_case_count;

	extern const isa::text_case short_cases [ ];

	extern const int32_t short_case_count;

	extern const isa::text_case cmos_cases [ ];

	extern const int32_t cmos_case_count;

	extern const isa::text_case rockwell_cases [ ];

	extern const int32_t rockwell_case_count;

	extern const isa::text_case native_cases [ ];

	extern const int32_t native_case_count;

	extern const isa::text_case wide_cases [ ];

	extern const int32_t wide_case_count;

	extern const isa::text_case nmos_invalid [ ];

	extern const int32_t nmos_invalid_count;

	extern const isa::flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	extern const isa::flow_case cmos_flows [ ];

	extern const int32_t cmos_flow_count;

	extern const isa::flow_case native_flows [ ];

	extern const int32_t native_flow_count;

	void mode_stream ( isa::test_report& report );

	int32_t self_test ( wchar_t* report, int32_t room );

}
