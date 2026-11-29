#include "decompiler/abi/abi.h"

namespace {

	constexpr uint32_t windows_clobbered = ( 1u << 0 ) | ( 1u << 1 ) | ( 1u << 2 ) | ( 1u << 8 ) | ( 1u << 9 ) | ( 1u << 10 ) | ( 1u << 11 ) | ( 0x3Fu << 16 );
	constexpr uint32_t system_v_clobbered = ( 1u << 0 ) | ( 1u << 1 ) | ( 1u << 2 ) | ( 1u << 6 ) | ( 1u << 7 ) | ( 1u << 8 ) | ( 1u << 9 ) | ( 1u << 10 ) | ( 1u << 11 ) | ( 0xFFFFu << 16 );

	constexpr decompiler::calling_abi windows_abi = { false, 4, { 1, 2, 8, 9, -1, -1 }, 4, windows_clobbered, 0x20 };
	constexpr decompiler::calling_abi system_v_abi = { true, 6, { 7, 6, 2, 1, 8, 9 }, 8, system_v_clobbered, 0 };
	const decompiler::calling_abi* active = &windows_abi;

}

const decompiler::calling_abi& decompiler::abi ( ) {

	return *active;

}

void decompiler::use_abi ( bool system_v ) {

	active = system_v ? &system_v_abi : &windows_abi;

}

int32_t decompiler::integer_position ( int32_t family ) {

	for ( int32_t i = 0; i < active->integers; i++ ) {

		if ( active->integer [ i ] == family )
			return i;

	}

	return -1;

}

uint32_t decompiler::written_registers ( uint32_t written, uint32_t defined ) {

	for ( int32_t p = 0; p < active->integers; p++ ) {

		if ( defined & ( 1u << active->integer [ p ] ) )
			written |= 1u << p;

	}

	return written | ( defined & ( 0xFFu << 16 ) );

}

uint32_t decompiler::passed_registers ( int32_t count, uint32_t written, bool variadic ) {

	int32_t highest = -1;
	uint32_t used = 0;

	for ( int32_t p = 0; p < active->integers; p++ ) {

		if ( written & ( 1u << p ) )
			highest = p;

	}

	int32_t fixed = ( count < active->integers ? count : active->integers ) - 1;

	if ( count >= 0 && !variadic )
		highest = fixed;
	else if ( count >= 0 && fixed > highest )
		highest = fixed;

	for ( int32_t p = 0; p <= highest; p++ )
		used |= 1u << active->integer [ p ];

	uint32_t vectors = written & ( 0xFFu << 16 );

	if ( count >= 0 && !variadic ) {

		int32_t room = count - highest - 1;

		vectors &= room <= 0 ? 0u : ( room >= 8 ? 0xFFu << 16 : ( ( 1u << room ) - 1 ) << 16 );

	}

	return used | vectors;

}
