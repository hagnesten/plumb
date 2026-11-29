#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace typelib {

	struct literal_value {

		uint64_t value = 0;
		bool is_unsigned = false;
		bool floating = false;
		bool ok = false;
		int32_t longs = 0;

	};

	literal_value parse_number ( const char* text, int32_t length );

	literal_value parse_character ( const char* text, int32_t length );

	int32_t escape_value ( const char* text, int32_t length, int32_t& at );

	void decode_string ( const char* text, int32_t length, base::list < char >& out );

	int32_t string_units ( const char* text, int32_t length, int32_t& unit );

}
