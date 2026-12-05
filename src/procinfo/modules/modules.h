#pragma once

#include "procinfo/model/model.h"

namespace procinfo {

	int32_t list_modules ( uint32_t id, base::list < module_row >& out, bool versions );

	bool file_version ( const wchar_t* path, module_row& row );

}
