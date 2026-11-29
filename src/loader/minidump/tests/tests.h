#pragma once

#include "loader/crash/testing/testing.h"

namespace loader {

	struct minidump_builder {

		crash_bytes out;
		uint32_t directory = 32;
		uint32_t slots = 0;
		uint32_t used = 0;
		uint32_t open_at = 0;

		void start ( uint32_t count );

		void begin ( uint32_t type );

		void end ( );

		uint32_t string ( const wchar_t* text );

	};

	void minidump_test_context ( crash_bytes& out, uint16_t architecture, uint64_t pc, uint64_t sp, uint64_t first );

	void minidump_test_image ( crash_bytes& out );

	void minidump_build_full ( crash_bytes& result );

	void minidump_build_small ( crash_bytes& result, uint16_t architecture, uint64_t pc, uint64_t sp );

	void minidump_test_full ( crash_report& report );

	void minidump_test_small ( crash_report& report );

	int32_t minidump_self_test ( wchar_t* report, int32_t room );

}
