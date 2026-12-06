#pragma once

#include "base/types/types.h"

namespace debugger {

	constexpr int32_t tap_bytes = 16;

	struct tap_finding {

		uint64_t pc = 0;
		int32_t length = 0;
		bool wrote = false;
		bool verified = false;
		bool inferred = false;
		uint8_t bytes [ tap_bytes ] = { };

	};

	int32_t gpr_number ( uint8_t reg );

	bool find_accessor ( const uint8_t* before, int32_t available, uint64_t after, const uint64_t* registers, uint64_t address, int32_t size, bool want_write, tap_finding& out );

}