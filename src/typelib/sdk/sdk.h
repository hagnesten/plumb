#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace typelib {

	bool newest_folder ( const wchar_t* parent, base::list < wchar_t >& out, bool versions );

	int32_t windows_sdk_includes ( base::list < base::text >& out );

	void linux_includes ( const wchar_t* root, base::list < base::text >& out, bool arm64 = false );

}
