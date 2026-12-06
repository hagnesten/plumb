#pragma once

#include "base/list/list.h"

namespace debugger {

	struct memory_region {

		uint64_t base = 0;
		uint64_t size = 0;
		bool writable = false;
		bool executable = false;
		bool image = false;
		wchar_t name [ 16 ] = { };

	};

	int32_t regions ( base::list < memory_region >& out );

}