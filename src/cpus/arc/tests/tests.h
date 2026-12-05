#pragma once

#include "isa/testing/testing.h"

namespace cpus::arc {

	extern const isa::text_case text_cases [ ];

	extern const int32_t text_case_count;

	int32_t self_test ( wchar_t* report, int32_t room );

}