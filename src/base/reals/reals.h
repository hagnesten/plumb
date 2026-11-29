#pragma once

#include "base/types/types.h"

namespace base {

	extern const double reals_powers [ 23 ];

	double reals_scale ( double value, int32_t exponent );

	uint64_t reals_whole_power ( int32_t exponent );

	int32_t real_text ( double value, bool single, wchar_t* out, int32_t room );

}
