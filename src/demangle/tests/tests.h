#pragma once

#include "base/types/types.h"

namespace demangle {

	enum test_mode : uint8_t {

		TEST_FULL,
		TEST_SHORT,
		TEST_DISPLAY,
		TEST_REJECT

	};

	struct test_case {

		const char* mangled;
		const char* expected;
		test_mode mode;

	};

	int32_t self_test ( wchar_t* report, int32_t room );

}
