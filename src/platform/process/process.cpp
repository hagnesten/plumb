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

const wchar_t* platform::crash_file = nullptr;

int32_t platform::crash_hex_line ( char* out, const char* label, uint64_t value ) {

	int32_t n = 0;

	for ( const char* c = label; *c; c++ )
		out [ n++ ] = *c;

	char digits [ 16 ];
	int32_t count = 0;

	do {

		uint32_t nibble = static_cast < uint32_t > ( value & 15 );

		digits [ count++ ] = static_cast < char > ( nibble < 10 ? '0' + nibble : 'A' + nibble - 10 );
		value >>= 4;

	} while ( value );

	while ( count )
		out [ n++ ] = digits [ --count ];

	out [ n++ ] = '\n';

	return n;

}

long __stdcall platform::crash_handler ( EXCEPTION_POINTERS* info ) {

	if ( !crash_file || info->ExceptionRecord->ExceptionCode != 0xC0000005u )
		return EXCEPTION_CONTINUE_SEARCH;

	char text [ 32 * 404 ];
	int32_t used = 0;
	uint64_t base_address = reinterpret_cast < uint64_t > ( GetModuleHandleW ( nullptr ) );

#if defined ( _M_X64 )
	uint64_t pc = info->ContextRecord->Rip;
	uint64_t* stack = reinterpret_cast < uint64_t* > ( info->ContextRecord->Rsp );
#elif defined ( _M_IX86 )
	uint64_t pc = info->ContextRecord->Eip;
	uint64_t* stack = reinterpret_cast < uint64_t* > ( static_cast < uintptr_t > ( info->ContextRecord->Esp ) );
#else
	uint64_t pc = info->ContextRecord->Pc;
	uint64_t* stack = reinterpret_cast < uint64_t* > ( info->ContextRecord->Sp );
#endif

	used += crash_hex_line ( text + used, "rip ", pc - base_address + 0x140000000ull );

	ULONG_PTR stack_low = 0;
	ULONG_PTR stack_high = 0;

	GetCurrentThreadStackLimits ( &stack_low, &stack_high );

	for ( int32_t i = 0; i < 400 && reinterpret_cast < ULONG_PTR > ( stack + i + 1 ) <= stack_high; i++ ) {

		uint64_t value = stack [ i ];

		if ( value > base_address && value < base_address + 0x4000000 )
			used += crash_hex_line ( text + used, "ret ", value - base_address + 0x140000000ull );

	}

	HANDLE handle = CreateFileW ( crash_file, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr );

	if ( handle != INVALID_HANDLE_VALUE ) {

		DWORD written = 0;

		WriteFile ( handle, text, static_cast < DWORD > ( used ), &written, nullptr );
		CloseHandle ( handle );

	}

	return EXCEPTION_CONTINUE_SEARCH;

}

void platform::report_crashes ( const wchar_t* path ) {

	crash_file = path;

	if ( path )
		AddVectoredExceptionHandler ( 1, crash_handler );

}

#elif defined ( __linux__ )

#include "platform/syscalls/syscalls.h"
#include "platform/memory/memory.h"
#include "base/utf8/utf8.h"

int32_t platform::startup_count = 0;

char** platform::startup_values = nullptr;

char** platform::startup_environment = nullptr;

wchar_t** platform::startup_wide = nullptr;

extern "C" char __ehdr_start;

void platform::remember_startup ( int32_t count, char** values, char** environment ) {

	startup_count = count;
	startup_values = values;
	startup_environment = environment;

}

int32_t platform::arguments ( wchar_t**& out ) {

	if ( !startup_wide && startup_count > 0 ) {

		startup_wide = static_cast < wchar_t** > ( heap_allocate ( sizeof ( wchar_t* ) * static_cast < size_t > ( startup_count + 1 ), true ) );

		for ( int32_t i = 0; i < startup_count; i++ ) {

			int32_t length = base::wide_from_utf8 ( startup_values [ i ], -1, nullptr, 0 );
			wchar_t* text = static_cast < wchar_t* > ( heap_allocate ( sizeof ( wchar_t ) * static_cast < size_t > ( length + 1 ), true ) );

			base::wide_from_utf8 ( startup_values [ i ], -1, text, length + 1 );
			startup_wide [ i ] = text;

		}

	}

	out = startup_wide;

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

void platform::report_crashes ( const wchar_t* ) {

}

#endif