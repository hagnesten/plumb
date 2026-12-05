#pragma once

#include "procinfo/model/model.h"
#include "loader/images/images.h"

namespace procinfo {

	int32_t list_modules ( uint32_t id, base::list < module_row >& out, bool versions );

	bool file_version ( const wchar_t* path, module_row& row );

	bool file_icon ( const wchar_t* path, int32_t edge, loader::picture& out );

}
