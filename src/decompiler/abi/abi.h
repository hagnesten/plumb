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

	constexpr uint32_t windows_clobbered = ( 1u << 0 ) | ( 1u << 1 ) | ( 1u << 2 ) | ( 1u << 8 ) | ( 1u << 9 ) | ( 1u << 10 ) | ( 1u << 11 ) | ( 0x3Fu << 16 );
	constexpr uint32_t system_v_clobbered = ( 1u << 0 ) | ( 1u << 1 ) | ( 1u << 2 ) | ( 1u << 6 ) | ( 1u << 7 ) | ( 1u << 8 ) | ( 1u << 9 ) | ( 1u << 10 ) | ( 1u << 11 ) | ( 0xFFFFu << 16 );

	constexpr calling_abi windows_abi = { false, 4, { 1, 2, 8, 9, -1, -1 }, 4, windows_clobbered, 0x20 };
	constexpr calling_abi system_v_abi = { true, 6, { 7, 6, 2, 1, 8, 9 }, 8, system_v_clobbered, 0 };

	extern const calling_abi* active_abi;

	const calling_abi& abi ( );
	void use_abi ( bool system_v );
	int32_t integer_position ( int32_t family );
	uint32_t written_registers ( uint32_t written, uint32_t defined );
	uint32_t passed_registers ( int32_t count, uint32_t written, bool variadic );

}
