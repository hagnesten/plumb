#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "idc/host/host.h"

namespace idc {

	struct test_case {

		const wchar_t* name;
		const wchar_t* source;
		const wchar_t* expected;
		int64_t step_limit;

	};

	struct test_host : host {

		base::list < wchar_t > output;

		void print ( const wchar_t* text, int32_t length ) override;

	};

	extern const test_case test_cases [ ];

	extern const int32_t test_case_count;

	void run_case ( const test_case& item, base::list < wchar_t >& output, bool jit, int32_t* compiled = nullptr );

	int32_t self_test ( wchar_t* report, int32_t room );

}