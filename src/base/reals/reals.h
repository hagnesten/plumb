#pragma once

#include "base/types/types.h"

namespace base {

	struct reals_big {

		uint32_t words [ 48 ] = { };
		int32_t used = 0;

	};

	extern const double reals_powers [ 23 ];

	double reals_scale ( double value, int32_t exponent );

	uint64_t reals_whole_power ( int32_t exponent );

	void big_set ( reals_big& out, uint64_t value );

	void big_shift ( reals_big& value, int32_t bits );

	void big_multiply ( reals_big& value, uint32_t factor );

	void big_add ( reals_big& out, const reals_big& a, const reals_big& b );

	void big_subtract ( reals_big& value, const reals_big& other );

	int32_t big_compare ( const reals_big& a, const reals_big& b );

	int32_t reals_shortest ( double value, bool single, wchar_t* figures, int32_t& exponent );

	int32_t real_text ( double value, bool single, wchar_t* out, int32_t room );

}
