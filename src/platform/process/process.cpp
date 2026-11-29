#include "platform/process/process.h"

#if defined ( _WIN32 )

#include <windows.h>
#include <shellapi.h>

void platform::remember_startup ( int32_t, char**, char** ) {

}

int32_t platform::arguments ( wchar_t**& out ) {

	int32_t count = 0;

	out = CommandLineToArgvW ( GetCommandLineW ( ), &count );

	return out ? count : 0;

}

char** platform::environment_block ( ) {

	return nullptr;

}

void platform::quit ( int32_t code ) {

	ExitProcess ( static_cast < UINT > ( code ) );

}

uint64_t platform::image_base ( ) {

	return reinterpret_cast < uint64_t > ( GetModuleHandleW ( nullptr ) );

}

int32_t platform::executable_path ( wchar_t* out, int32_t room ) {

	DWORD length = GetModuleFileNameW ( nullptr, out, static_cast < DWORD > ( room ) );

	return length >= static_cast < DWORD > ( room ) ? 0 : static_cast < int32_t > ( length );

}

#elif defined ( __linux__ )

#include "platform/syscalls/syscalls.h"
#include "platform/memory/memory.h"
#include "base/utf8/utf8.h"

namespace {

	int32_t startup_count = 0;
	char** startup_values = nullptr;
	char** startup_environment = nullptr;
	wchar_t** wide_values = nullptr;

}

extern "C" char __ehdr_start;

void platform::remember_startup ( int32_t count, char** values, char** environment ) {

	startup_count = count;
	startup_values = values;
	startup_environment = environment;

}

int32_t platform::arguments ( wchar_t**& out ) {

	if ( !wide_values && startup_count > 0 ) {

		wide_values = static_cast < wchar_t** > ( heap_allocate ( sizeof ( wchar_t* ) * static_cast < size_t > ( startup_count + 1 ), true ) );

		for ( int32_t i = 0; i < startup_count; i++ ) {

			int32_t length = base::wide_from_utf8 ( startup_values [ i ], -1, nullptr, 0 );
			wchar_t* text = static_cast < wchar_t* > ( heap_allocate ( sizeof ( wchar_t ) * static_cast < size_t > ( length + 1 ), true ) );

			base::wide_from_utf8 ( startup_values [ i ], -1, text, length + 1 );
			wide_values [ i ] = text;

		}

	}

	out = wide_values;

	return startup_count;

}

char** platform::environment_block ( ) {

	return startup_environment;

}

void platform::quit ( int32_t code ) {

	for ( ;; )
		kernel::call ( kernel::EXIT_GROUP, code );

}

uint64_t platform::image_base ( ) {

	return reinterpret_cast < uint64_t > ( &__ehdr_start );

}

int32_t platform::executable_path ( wchar_t* out, int32_t room ) {

	char bytes [ 1024 ];
	long length = kernel::call ( kernel::READLINKAT, kernel::HERE, reinterpret_cast < long > ( "/proc/self/exe" ), reinterpret_cast < long > ( bytes ), sizeof ( bytes ) - 1 );

	if ( kernel::failed ( length ) || length <= 0 )
		return 0;

	bytes [ length ] = 0;

	int32_t made = base::wide_from_utf8 ( bytes, -1, out, room );

	return made > 0 ? made - 1 : 0;

}

#endif
