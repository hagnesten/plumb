#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace python {

	struct big {

		bool negative = false;
		base::list < uint32_t > limbs;

	};

	void big_trim ( big& item );

	void big_from_signed ( big& out, int64_t number );

	void big_from_unsigned ( big& out, uint64_t number );

	bool big_fits ( const big& item, int64_t& out );

	bool big_zero ( const big& item );

	int64_t big_bit_length ( const big& item );

	int32_t big_compare_magnitude ( const big& a, const big& b );

	int32_t big_compare ( const big& a, const big& b );

	void big_add ( big& out, const big& a, const big& b );

	void big_subtract ( big& out, const big& a, const big& b );

	void big_multiply ( big& out, const big& a, const big& b );

	bool big_divide ( big& quotient, big& remainder, const big& a, const big& b );

	void big_multiply_small ( big& item, uint32_t factor, uint32_t addend );

	uint32_t big_divide_small ( big& item, uint32_t divisor );

	void big_shift_left ( big& out, const big& a, int64_t bits );

	void big_shift_right ( big& out, const big& a, int64_t bits );

	void big_power ( big& out, const big& base_value, uint64_t exponent );

	void big_power_of_ten ( big& out, int32_t exponent );

	void big_negate ( big& item );

	void big_bitwise ( big& out, const big& a, const big& b, int32_t operation );

	void big_to_text ( const big& item, int32_t radix, bool upper, base::list < wchar_t >& out );

	bool big_from_text ( big& out, const wchar_t* text, int32_t length, int32_t radix );

	double big_to_double ( const big& item );

	double compose_double ( const big& mantissa, int64_t exponent, bool sticky, bool negative );

	bool big_from_double ( big& out, double number );

	uint64_t big_hash ( const big& item );

	void big_add_magnitude ( big& out, const big& a, const big& b );

	void big_subtract_magnitude ( big& out, const big& a, const big& b );

	void big_add_signed ( big& out, const big& a, const big& b, bool flip );

	void big_divide_magnitude ( big& quotient, big& remainder, const big& a, const big& b );

	void big_shift_magnitude_right ( big& out, const big& a, int64_t bits );

	void big_twos ( const big& item, int32_t count, base::list < uint32_t >& out );

	double scale_two ( double number, int64_t exponent );

}
