#include "platform/libraries/libraries.h"

#if defined ( _WIN32 )

#include <windows.h>

void* platform::open_library ( const wchar_t* path ) {

	return path ? LoadLibraryExW ( path, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH ) : nullptr;

}

void* platform::library_symbol ( void* library, const char* name ) {

	return library && name ? reinterpret_cast < void* > ( GetProcAddress ( static_cast < HMODULE > ( library ), name ) ) : nullptr;

}

void platform::close_library ( void* library ) {

	if ( library )
		FreeLibrary ( static_cast < HMODULE > ( library ) );

}

#else

void* platform::open_library ( const wchar_t* ) {

	return nullptr;

}

void* platform::library_symbol ( void*, const char* ) {

	return nullptr;

}

void platform::close_library ( void* ) {

}

#endif