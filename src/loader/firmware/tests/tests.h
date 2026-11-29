#pragma once

#include "loader/crash/testing/testing.h"
#include "loader/firmware/options/options.h"

namespace loader {

	struct raw_case {

		const wchar_t* text;
		bool valid;
		machine arch;
		uint64_t base;
		bool big;
		bool wide;
		bool thumb;

	};

	extern const raw_case raw_cases [ ];

	extern const int32_t raw_case_count;

	void raw_test_parse ( crash_report& report );

	void raw_test_reload ( crash_report& report );

	void raw_test_cortex ( crash_report& report );

	void raw_test_hex ( crash_report& report );

	void raw_hex_record ( crash_bytes& out, uint32_t address, uint8_t type, const uint8_t* bytes, int32_t count );

	void raw_test_hex_detect ( crash_report& report );

	int32_t raw_self_test ( wchar_t* report, int32_t room );

}
