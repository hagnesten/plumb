#pragma once

#include "loader/minidump/reader/reader.h"
#include "loader/crash/image/image.h"

namespace loader {

	struct minidump_range {

		uint64_t address = 0;
		uint64_t size = 0;
		uint64_t offset = 0;

	};

	struct minidump_region {

		uint64_t address = 0;
		uint64_t size = 0;
		uint32_t protect = 0;
		uint32_t state = 0;
		uint32_t type = 0;

	};

	void minidump_read_ranges ( const minidump_reader& r, base::list < minidump_range >& out );

	void minidump_read_regions ( const minidump_reader& r, base::list < minidump_region >& out );

	kind minidump_kind_of ( uint32_t protect, bool& read, bool& write, bool& execute );

	int32_t minidump_region_at ( const base::list < minidump_region >& regions, uint64_t address );

	void minidump_add_section ( binary& file, const minidump_range& range, uint64_t address, uint64_t length, uint32_t protect, bool known, const crash_image& image );

	void minidump_map_memory ( binary& file, crash_image& image, const base::list < minidump_range >& ranges, const base::list < minidump_region >& regions );

}
