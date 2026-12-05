#pragma once

#include "procinfo/model/model.h"

namespace procinfo {

	int32_t list_threads ( uint32_t id, base::list < thread_row >& out );

}
