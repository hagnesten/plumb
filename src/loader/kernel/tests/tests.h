#pragma once

#include "loader/crash/testing/testing.h"

namespace loader {

	void kernel_gzip ( crash_bytes& out, const uint8_t* data, uint32_t count, bool named );

	void kernel_symbol_text ( int32_t index, int32_t total, char* out, int32_t room );

	uint64_t kernel_symbol_address ( int32_t index, int32_t total );

	void kernel_kallsyms ( crash_bytes& out, int32_t layout, int32_t total );

	void kernel_test_unpack ( crash_report& report );

	void kernel_test_kallsyms ( crash_report& report );

	void kernel_test_modinfo ( crash_report& report );

	int32_t kernel_self_test ( wchar_t* report, int32_t room );

}