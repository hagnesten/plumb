#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct module_info {

		base::text name;
		base::text description;
		base::text license;
		base::text author;
		base::text depends;
		base::text vermagic;
		base::text version;
		int32_t aliases = 0;
		int32_t parameters = 0;
		bool found = false;

	};

	bool read_modinfo ( const uint8_t* data, uint64_t size, module_info& out );

	int32_t module_exports ( binary& file );

	void module_details ( binary& file );

}