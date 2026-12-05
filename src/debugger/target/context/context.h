#pragma once

#include "base/types/types.h"
#include "debugger/control/session/session.h"

namespace debugger {

	struct register_write {

		int32_t index = 0;
		bool vector = false;
		uint64_t value = 0;
		uint8_t bytes [ 32 ] = { };
		int32_t size = 0;

	};

	bool read_vectors ( void* thread, snapshot& out );

	bool apply_writes ( void* thread );

	bool write_general ( void* thread, int32_t index, uint64_t value );

	bool write_wide_vector ( void* thread, int32_t index, const uint8_t* bytes, int32_t size );

}
