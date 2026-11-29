#pragma once

#include "base/types/types.h"

namespace base {

	enum class extended_trouble : uint8_t {

		CLEAN,
		TOO_SMALL,
		TOO_LARGE,

	};

	struct extended {

		uint64_t high = 0;
		uint16_t low = 0;
		uint16_t exponent = 0;
		bool negative = false;

	};

	struct extended_work {

		uint64_t top = 0;
		uint64_t bottom = 0;
		int32_t exponent = 0;
		bool negative = false;

	};

	extern const extended extended_powers [ 13 ];

	extern const extended extended_inverse_powers [ 13 ];

	extern const extended extended_one;

	extended_work extended_unpack ( const extended& value );

	extended extended_pack ( const extended_work& work );

	bool extended_region_zero ( const extended_work& work );

	int32_t extended_region_compare ( const extended_work& a, const extended_work& b );

	void extended_region_add ( extended_work& to, const extended_work& from );

	void extended_region_subtract ( extended_work& to, const extended_work& from );

	void extended_shift_up ( extended_work& work, int32_t count );

	bool extended_shift_down ( extended_work& work, int32_t count );

	void extended_times_ten ( extended_work& work );

	int32_t extended_normalize ( extended_work& work );

	extended_trouble extended_finish ( extended_work& work, bool lost, bool subtract, int32_t exponent, bool round );

	void extended_accumulate ( uint64_t* words, uint64_t low, uint64_t high, int32_t shift );

	bool extended_multiply_region ( extended_work& to, const extended_work& by );

	bool extended_divide_region ( const extended_work& divisor, extended_work& number );

	uint32_t extended_remainder ( extended_work& divisor, extended_work& number );

	bool extended_is_zero ( const extended& value );

	bool extended_is_special ( const extended& value );

	bool extended_is_infinite ( const extended& value );

	bool extended_is_integer ( const extended& value );

	extended extended_from_long ( int64_t value );

	bool extended_to_long ( const extended& value, int64_t& out );

	int64_t extended_clamp_long ( const extended& value );

	bool extended_from_double ( double value, extended& out );

	bool extended_from_float ( float value, extended& out );

	double extended_to_double ( const extended& value );

	extended extended_sum ( const extended& a, const extended& b, bool subtract, extended_trouble& trouble );

	extended extended_add ( const extended& a, const extended& b, extended_trouble& trouble );

	extended extended_subtract ( const extended& a, const extended& b, extended_trouble& trouble );

	extended extended_multiply ( const extended& a, const extended& b, extended_trouble& trouble );

	extended extended_divide ( const extended& a, const extended& b, extended_trouble& trouble );

	extended extended_negate ( const extended& value );

	int32_t extended_magnitude_compare ( const extended& a, const extended& b );

	int32_t extended_compare ( const extended& a, const extended& b );

	extended extended_power_of_ten ( int32_t count );

	bool extended_parse ( const wchar_t* chars, int32_t length, extended& out );

	int32_t extended_digits ( const extended& value, int32_t count, uint8_t* digits, int32_t& exponent );

	int32_t extended_text ( const extended& value, int32_t count, wchar_t* out, int32_t room );

}
