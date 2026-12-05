#pragma once

#include "loader/crash/testing/testing.h"

namespace loader {

	void objc_test_image ( crash_bytes& out );

	void objc_test_section ( binary& file, const wchar_t* name, uint64_t address, uint64_t size, bool code );

	void objc_test_names ( crash_report& report );

	void objc_test_pointers ( crash_report& report );

	int32_t objc_self_test ( wchar_t* report, int32_t room );

}