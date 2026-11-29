#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace typelib {

	bool separator_char ( wchar_t c );

	bool absolute_path ( const wchar_t* path );

	void folder_of ( const wchar_t* path, base::text& out );

	void join_path ( const wchar_t* folder, const char* name, int32_t length, base::list < wchar_t >& out );

	void join_wide ( const wchar_t* folder, const wchar_t* name, base::list < wchar_t >& out );

	void path_key ( const wchar_t* path, base::list < char >& out );

	void widen ( const char* text, int32_t length, base::list < wchar_t >& out );

	void narrow ( const wchar_t* text, base::list < char >& out );

}
