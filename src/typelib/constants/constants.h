#pragma once

#include "typelib/parser/parser.h"

namespace typelib {

	int64_t truncate_value ( int64_t value, int64_t size, bool is_unsigned );

	bool comparison_mark ( mark punct );

}
