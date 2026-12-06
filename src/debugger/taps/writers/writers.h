#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "debugger/taps/finder/finder.h"

namespace debugger {

	constexpr int32_t tap_writer_limit = 256;

	struct tap_writer {

		uint64_t pc = 0;
		int32_t length = 0;
		int32_t writes = 0;
		int32_t reads = 0;
		uint64_t value = 0;
		uint64_t first_value = 0;
		uint64_t registers [ 16 ] = { };
		uint64_t flags = 0;
		uint32_t thread = 0;
		bool verified = false;
		bool inferred = false;
		uint8_t bytes [ tap_bytes ] = { };

	};

	struct tap_info {

		bool active = false;
		uint64_t address = 0;
		int32_t size = 0;
		bool reads = false;
		int32_t slot = -1;
		int64_t hits = 0;
		int64_t unknown = 0;

	};

	extern base::list < tap_writer > tap_writers;

	extern tap_info tap_current;

	bool start_tap ( uint64_t address, int32_t size, bool reads );

	void stop_tap ( );

	void record_tap ( void* thread );

	tap_info read_tap ( base::list < tap_writer >& out );

}