#pragma once

#include "base/list/list.h"

namespace host {

	void isa_line ( const char* line, int32_t length, const wchar_t* arch, base::list < char >& out );

	bool isa_lines_mode ( );

}
