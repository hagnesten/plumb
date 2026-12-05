#pragma once

#include "procinfo/model/model.h"

namespace procinfo {

	bool read_environment ( uint32_t id, environment_info& out );

	void split_block ( const wchar_t* block, int32_t length, base::list < base::text >& out );

}
