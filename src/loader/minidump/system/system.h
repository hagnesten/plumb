#pragma once

#include "loader/minidump/reader/reader.h"
#include "loader/crash/image/image.h"

namespace loader {

	struct minidump_handle_kind {

		base::text name;
		uint32_t count = 0;

	};

	machine minidump_machine ( uint16_t architecture );

	void minidump_read_system ( const minidump_reader& r, binary& file, crash_image& image );

	void minidump_read_misc ( const minidump_reader& r, crash_image& image );

	void minidump_read_handles ( const minidump_reader& r, crash_image& image, base::writer& summary );

	void minidump_read_comments ( const minidump_reader& r, crash_image& image );

}
