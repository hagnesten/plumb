#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace python {

	struct decimal_digits {

		base::list < uint8_t > digits;
		int32_t point = 0;

	};

	bool float_finite ( double number );

	bool float_nan ( double number );

	bool float_negative ( double number );

	double signed_zero ( bool negative );

	void shortest_digits ( double magnitude, decimal_digits& out );

	void exact_digits ( double magnitude, decimal_digits& out );

	void round_digits ( decimal_digits& item, int32_t keep );

	void render_fixed ( const decimal_digits& item, int32_t decimals, bool alternate, base::list < wchar_t >& out );

	void render_exponent ( const decimal_digits& item, int32_t decimals, bool alternate, wchar_t letter, base::list < wchar_t >& out );

	void float_repr ( double number, base::list < wchar_t >& out );

	void float_format ( double magnitude, wchar_t type, int32_t precision, bool alternate, base::list < wchar_t >& out );

	bool float_parse ( const wchar_t* text, int32_t length, double& out );

	double float_fmod ( double a, double b );

	double float_sqrt ( double number );

	double float_floor ( double number );

	double float_ceil ( double number );

	double float_trunc ( double number );

	double float_round ( double number, int32_t digits );

	double float_exp ( double number );

	double float_log ( double number );

	double float_power ( double base_value, double exponent );

}
