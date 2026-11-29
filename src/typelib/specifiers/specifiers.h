#pragma once

#include "typelib/parser/parser.h"

namespace typelib {

	extern const char* const sal_prefixes [ ];

	extern const int32_t sal_prefix_count;

	bool attribute_named ( const char* text, int32_t length, const char* wanted );

	int32_t mode_bytes ( const char* text, int32_t length, int32_t pointer_size );

}
