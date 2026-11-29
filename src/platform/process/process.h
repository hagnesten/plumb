#pragma once

#include "base/types/types.h"

#if defined ( _WIN32 )
struct _EXCEPTION_POINTERS;
#endif

namespace platform {

	void remember_startup ( int32_t count, char** values, char** environment );

	int32_t arguments ( wchar_t**& out );

	char** environment_block ( );

	[[noreturn]] void quit ( int32_t code );

	uint64_t image_base ( );

	int32_t executable_path ( wchar_t* out, int32_t room );

	void report_crashes ( const wchar_t* path );

#if defined ( _WIN32 )
	extern const wchar_t* crash_file;

	int32_t crash_hex_line ( char* out, const char* label, uint64_t value );

	long __stdcall crash_handler ( _EXCEPTION_POINTERS* info );
#elif defined ( __linux__ )
	extern int32_t startup_count;

	extern char** startup_values;

	extern char** startup_environment;

	extern wchar_t** startup_wide;
#endif

}
