#pragma once

#include "loader/macho/macho.h"

namespace loader {

	struct dyld_mapping {

		uint64_t address = 0;
		uint64_t size = 0;
		uint64_t offset = 0;
		uint32_t protection = 0;

	};

	struct dyld_image {

		uint64_t address = 0;
		base::text path;

	};

	struct dyld_layout {

		base::list < dyld_mapping > mappings;
		base::list < dyld_image > images;
		machine arch = machine::UNKNOWN;
		wchar_t arch_name [ 16 ] = { };
		uint32_t subcaches = 0;

	};

	bool dyld_cache_file ( const uint8_t* data, uint64_t size );

	bool dyld_header ( const uint8_t* data, uint64_t size, dyld_layout& out );

	bool dyld_offset ( const dyld_layout& layout, uint64_t address, uint64_t& offset );

	int32_t dyld_image_exports ( const macho_reader& r, const dyld_layout& layout, uint64_t image, int32_t& budget, base::list < exported >& out );

	bool dyld_parse ( binary& file );

}