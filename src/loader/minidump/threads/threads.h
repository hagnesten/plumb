#pragma once

#include "loader/minidump/reader/reader.h"
#include "loader/crash/image/image.h"

namespace loader {

	extern const crash_layout minidump_x64_layout [ ];

	extern const int32_t minidump_x64_count;

	extern const crash_layout minidump_x86_layout [ ];

	extern const int32_t minidump_x86_count;

	extern const crash_layout minidump_arm64_layout [ ];

	extern const int32_t minidump_arm64_count;

	extern const crash_layout minidump_arm_layout [ ];

	extern const int32_t minidump_arm_count;

	bool minidump_read_context ( const minidump_reader& r, machine arch, uint32_t size, uint32_t at, crash_image& image, crash_thread& thread );

	void minidump_read_threads ( const minidump_reader& r, machine arch, crash_image& image );

}
