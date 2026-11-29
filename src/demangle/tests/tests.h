#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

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

	extern const test_case test_cases [ ];

	extern const int32_t test_case_count;

	void test_append ( wchar_t* report, int32_t room, int32_t& used, const char* text );

	void test_append ( wchar_t* report, int32_t room, int32_t& used, const wchar_t* text );

	void test_append_number ( wchar_t* report, int32_t room, int32_t& used, int32_t value );

	bool test_matches ( const wchar_t* got, const char* want );

	void test_survive ( const char* text );

	void test_push_text ( base::list < char >& text, const char* value );

	int32_t test_stress ( );

}
