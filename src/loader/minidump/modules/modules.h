#pragma once

#include "loader/minidump/reader/reader.h"
#include "loader/crash/image/image.h"

namespace loader {

	bool minidump_read_codeview ( const minidump_reader& r, uint32_t size, uint32_t at, crash_module& item );

	void minidump_read_modules ( const minidump_reader& r, crash_image& image );

	void minidump_read_unloaded ( const minidump_reader& r, crash_image& image );

}
