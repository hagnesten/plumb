#pragma once

#include "procinfo/model/model.h"

namespace procinfo {

	int32_t list_regions ( uint32_t id, base::list < region_row >& out );

	int32_t list_heaps ( uint32_t id, base::list < heap_row >& out );

}
