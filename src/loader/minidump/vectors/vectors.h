#pragma once

#include "loader/minidump/reader/reader.h"
#include "loader/crash/vectors/vectors.h"

namespace loader {

	bool minidump_context_xstate ( const minidump_reader& r, uint32_t size, uint32_t at, uint32_t legacy_size, crash_xstate& out );

	void minidump_read_vectors ( const minidump_reader& r, machine arch, uint32_t size, uint32_t at, crash_image& image, crash_thread& thread );

}
