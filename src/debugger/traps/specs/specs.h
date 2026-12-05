#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "debugger/control/session/session.h"

namespace debugger {

	struct spec_address {

		uint64_t address = 0;
		int32_t spec = -1;

	};

	void resolve_specs ( base::list < spec_address >& out );

	bool spec_reached ( int32_t spec, uint64_t at, void* thread, wchar_t* note );

	bool memory_reader ( void* context, uint64_t address, void* out, size_t size );

}
