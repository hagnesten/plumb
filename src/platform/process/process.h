#pragma once

#include "base/types/types.h"

namespace platform {

	void remember_startup ( int32_t count, char** values, char** environment );

	int32_t arguments ( wchar_t**& out );

	char** environment_block ( );

	[[noreturn]] void quit ( int32_t code );

	uint64_t image_base ( );

	int32_t executable_path ( wchar_t* out, int32_t room );

	void report_crashes ( const wchar_t* path );

}
