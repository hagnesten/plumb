#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "typelib/targets/targets.h"

namespace host {

	extern const char windows_library_source [ ];

	extern const char linux_library_source [ ];

	extern const char android_library_source [ ];

	extern const char macos_library_source [ ];

	extern const char driver_library_source [ ];

	bool build_one_library ( typelib::target_kind target, const char* source, const wchar_t* root, const wchar_t* folder, base::list < char >& log );

	bool check_names_mode ( );

	bool typelibs_mode ( );

}