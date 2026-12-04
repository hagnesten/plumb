#pragma once

#include "gauge/source/source.h"

namespace gauge {

	source live_source ( int32_t pointer_size );

	int32_t live_regions ( void* context, base::list < region >& out );

	bool live_read ( void* context, uint64_t address, void* out, size_t size );

	bool live_write ( void* context, uint64_t address, const void* data, size_t size );

	int32_t live_modules ( void* context, base::list < module_span >& out );

}
