#include "platform/threads/threads.h"

#if defined ( _WIN32 )

#include <windows.h>

void platform::lock::enter ( ) {

	AcquireSRWLockExclusive ( reinterpret_cast < PSRWLOCK > ( &state ) );

}

void platform::lock::leave ( ) {

	ReleaseSRWLockExclusive ( reinterpret_cast < PSRWLOCK > ( &state ) );

}

void platform::lock::enter_shared ( ) {

	AcquireSRWLockShared ( reinterpret_cast < PSRWLOCK > ( &state ) );

}

void platform::lock::leave_shared ( ) {

	ReleaseSRWLockShared ( reinterpret_cast < PSRWLOCK > ( &state ) );

}

void platform::signal::prepare ( ) {

	if ( !handle )
		handle = CreateEventW ( nullptr, FALSE, FALSE, nullptr );

}

void platform::signal::raise ( ) {

	prepare ( );
	SetEvent ( handle );

}

void platform::signal::wait ( ) {

	prepare ( );
	WaitForSingleObject ( handle, INFINITE );

}

void* platform::start_thread ( thread_body body, void* argument ) {

	return CreateThread ( nullptr, 0, reinterpret_cast < LPTHREAD_START_ROUTINE > ( body ), argument, 0, nullptr );

}

void platform::join_threads ( void* const* threads, int32_t count ) {

	for ( int32_t at = 0; at < count; at += MAXIMUM_WAIT_OBJECTS ) {

		int32_t batch = count - at < MAXIMUM_WAIT_OBJECTS ? count - at : MAXIMUM_WAIT_OBJECTS;

		WaitForMultipleObjects ( static_cast < DWORD > ( batch ), const_cast < HANDLE* > ( threads + at ), TRUE, INFINITE );

	}

	for ( int32_t i = 0; i < count; i++ )
		CloseHandle ( threads [ i ] );

}

int32_t platform::processors ( ) {

	SYSTEM_INFO system = { };

	GetSystemInfo ( &system );

	return static_cast < int32_t > ( system.dwNumberOfProcessors );

}

#elif defined ( __linux__ )

#include "platform/syscalls/syscalls.h"

using namespace platform::kernel;

void platform::lock::enter ( ) {

	while ( true ) {

		int32_t expected = 0;

		if ( __atomic_compare_exchange_n ( &word, &expected, -1, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED ) )
			return;

		wait_on ( &word, expected );

	}

}

void platform::lock::leave ( ) {

	__atomic_store_n ( &word, 0, __ATOMIC_RELEASE );
	wake_all ( &word );

}

void platform::lock::enter_shared ( ) {

	while ( true ) {

		int32_t seen = __atomic_load_n ( &word, __ATOMIC_RELAXED );

		if ( seen >= 0 && __atomic_compare_exchange_n ( &word, &seen, seen + 1, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED ) )
			return;

		if ( seen < 0 )
			wait_on ( &word, seen );

	}

}

void platform::lock::leave_shared ( ) {

	if ( __atomic_sub_fetch ( &word, 1, __ATOMIC_RELEASE ) == 0 )
		wake_all ( &word );

}

void platform::signal::prepare ( ) {

}

void platform::signal::raise ( ) {

	__atomic_store_n ( &word, 1, __ATOMIC_RELEASE );
	wake_all ( &word );

}

void platform::signal::wait ( ) {

	while ( true ) {

		int32_t expected = 1;

		if ( __atomic_compare_exchange_n ( &word, &expected, 0, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED ) )
			return;

		wait_on ( &word, 0 );

	}

}

void* platform::start_thread ( thread_body body, void* argument ) {

	const uint64_t size = 8ull * 1024 * 1024;
	long mapped = call ( MMAP, 0, static_cast < long > ( size ), PROTECT_READ | PROTECT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_STACK, -1, 0 );

	if ( failed ( mapped ) )
		return nullptr;

	uint8_t* stack = reinterpret_cast < uint8_t* > ( mapped );
	thread_start* start = reinterpret_cast < thread_start* > ( stack + size - 256 );
	void** top = reinterpret_cast < void** > ( stack + size - 512 );

	start->body = body;
	start->argument = argument;
	start->stack = stack;
	start->stack_size = size;
	start->id = 0;
	top [ 0 ] = start;

	const unsigned long flags = 0x100 | 0x200 | 0x400 | 0x800 | 0x10000 | 0x40000 | 0x100000 | 0x200000;
	long made = platform_clone ( flags, top, &start->id, &start->id );

	if ( made <= 0 ) {

		call ( MUNMAP, mapped, static_cast < long > ( size ) );

		return nullptr;

	}

	return start;

}

void platform::join_threads ( void* const* threads, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		thread_start* start = static_cast < thread_start* > ( threads [ i ] );

		if ( !start )
			continue;

		while ( true ) {

			int32_t id = __atomic_load_n ( &start->id, __ATOMIC_ACQUIRE );

			if ( !id )
				break;

			wait_shared ( &start->id, id );

		}

		call ( MUNMAP, reinterpret_cast < long > ( start->stack ), static_cast < long > ( start->stack_size ) );

	}

}

int32_t platform::processors ( ) {

	uint64_t mask [ 16 ] = { };
	long got = call ( AFFINITY, 0, sizeof ( mask ), reinterpret_cast < long > ( mask ) );
	int32_t count = 0;

	if ( failed ( got ) )
		return 1;

	for ( long i = 0; i < got / 8; i++ )
		count += __builtin_popcountll ( mask [ i ] );

	return count > 0 ? count : 1;

}

#endif
