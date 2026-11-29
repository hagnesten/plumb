#pragma once

#include "loader/crash/testing/testing.h"

namespace loader {

	struct core_segment {

		uint32_t flags = 0;
		uint64_t address = 0;
		uint64_t size = 0;
		const uint8_t* bytes = nullptr;
		uint64_t count = 0;

	};

	void core_test_note ( crash_bytes& out, uint32_t type, const crash_bytes& data );

	void core_build ( crash_bytes& result, uint16_t machine_code, const crash_bytes& notes, const core_segment* segments, int32_t count );

	void core_build_x64 ( crash_bytes& result );

	void core_build_arm64 ( crash_bytes& result );

	void core_test_x64 ( crash_report& report );

	void core_test_arm64 ( crash_report& report );

	int32_t core_self_test ( wchar_t* report, int32_t room );

}
