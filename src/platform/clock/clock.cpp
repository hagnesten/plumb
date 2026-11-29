#include "platform/clock/clock.h"

#if defined ( _WIN32 )

#include <windows.h>

uint64_t platform::counter ( ) {

	LARGE_INTEGER now;

	QueryPerformanceCounter ( &now );

	return static_cast < uint64_t > ( now.QuadPart );

}

uint64_t platform::counter_rate ( ) {

	static uint64_t rate = 0;

	if ( !rate ) {

		LARGE_INTEGER value;

		QueryPerformanceFrequency ( &value );
		rate = static_cast < uint64_t > ( value.QuadPart );

	}

	return rate;

}

void platform::sleep ( int32_t milliseconds ) {

	Sleep ( static_cast < DWORD > ( milliseconds ) );

}

#elif defined ( __linux__ )

#include "platform/syscalls/syscalls.h"

uint64_t platform::counter ( ) {

	kernel::time_value now = { };

	kernel::call ( kernel::CLOCK, 1, reinterpret_cast < long > ( &now ) );

	return static_cast < uint64_t > ( now.seconds ) * 1000000000ull + static_cast < uint64_t > ( now.nanoseconds );

}

uint64_t platform::counter_rate ( ) {

	return 1000000000ull;

}

void platform::sleep ( int32_t milliseconds ) {

	kernel::time_value span = { milliseconds / 1000, static_cast < int64_t > ( milliseconds % 1000 ) * 1000000 };

	kernel::call ( kernel::NANOSLEEP, reinterpret_cast < long > ( &span ), 0 );

}

#endif
