#pragma once

#include "base/types/types.h"

namespace decompiler {

	struct calling_abi {

		bool system_v = false;
		int32_t integers = 4;
		int32_t integer [ 6 ] = { 1, 2, 8, 9, -1, -1 };
		int32_t floats = 4;
		uint32_t clobbered = 0;
		int32_t shadow = 0x20;

	};

	const calling_abi& abi ( );
	void use_abi ( bool system_v );
	int32_t integer_position ( int32_t family );
	uint32_t written_registers ( uint32_t written, uint32_t defined );
	uint32_t passed_registers ( int32_t count, uint32_t written, bool variadic );

}
