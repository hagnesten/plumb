#include "decompiler/abi/abi.h"

const decompiler::calling_abi* decompiler::active_abi = &decompiler::windows_abi;

const decompiler::calling_abi& decompiler::abi ( ) {

	return *active_abi;

}

void decompiler::use_abi ( bool system_v ) {

	active_abi = system_v ? &system_v_abi : &windows_abi;

}

int32_t decompiler::integer_position ( int32_t family ) {

	for ( int32_t i = 0; i < active_abi->integers; i++ ) {

		if ( active_abi->integer [ i ] == family )
			return i;

	}

	return -1;

}

uint32_t decompiler::written_registers ( uint32_t written, uint32_t defined ) {

	for ( int32_t p = 0; p < active_abi->integers; p++ ) {

		if ( defined & ( 1u << active_abi->integer [ p ] ) )
			written |= 1u << p;

	}

	return written | ( defined & ( 0xFFu << 16 ) );

}

uint32_t decompiler::passed_registers ( int32_t count, uint32_t written, bool variadic ) {

	int32_t highest = -1;
	uint32_t used = 0;

	for ( int32_t p = 0; p < active_abi->integers; p++ ) {

		if ( written & ( 1u << p ) )
			highest = p;

	}

	int32_t fixed = ( count < active_abi->integers ? count : active_abi->integers ) - 1;

	if ( count >= 0 && !variadic )
		highest = fixed;
	else if ( count >= 0 && fixed > highest )
		highest = fixed;

	for ( int32_t p = 0; p <= highest; p++ )
		used |= 1u << active_abi->integer [ p ];

	uint32_t vectors = written & ( 0xFFu << 16 );

	if ( count >= 0 && !variadic ) {

		int32_t room = count - highest - 1;

		vectors &= room <= 0 ? 0u : ( room >= 8 ? 0xFFu << 16 : ( ( 1u << room ) - 1 ) << 16 );

	}

	return used | vectors;

}
