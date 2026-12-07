#pragma once

#include "base/types/types.h"

namespace platform {

	void* open_library ( const wchar_t* path );

	void* library_symbol ( void* library, const char* name );

	void close_library ( void* library );

}