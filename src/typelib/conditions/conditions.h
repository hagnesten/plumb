#pragma once

#include "typelib/preprocess/preprocess.h"

namespace typelib {

	int32_t binary_level ( mark punct );

	pp_value apply_binary ( mark punct, pp_value left, pp_value right, bool& ok );

	pp_value boolean_value ( bool value );

}
