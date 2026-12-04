#include "base/extended/extended.h"
#include "base/math/math.h"

const base::extended base::extended_powers [ 13 ] = {

	{ 0xA000000000000000ull, 0x0000, 0x4002, false },
	{ 0xC800000000000000ull, 0x0000, 0x4005, false },
	{ 0x9C40000000000000ull, 0x0000, 0x400C, false },
	{ 0xBEBC200000000000ull, 0x0000, 0x4019, false },
	{ 0x8E1BC9BF04000000ull, 0x0000, 0x4034, false },
	{ 0x9DC5ADA82B70B59Dull, 0xF020, 0x4069, false },
	{ 0xC2781F49FFCFA6D5ull, 0x3CBF, 0x40D3, false },
	{ 0x93BA47C980E98CDFull, 0xC66F, 0x41A8, false },
	{ 0xAA7EEBFB9DF9DE8Dull, 0xDDBC, 0x4351, false },
	{ 0xE319A0AEA60E91C6ull, 0xCC65, 0x46A3, false },
	{ 0xC976758681750C17ull, 0x650D, 0x4D48, false },
	{ 0x9E8B3B5DC53D5DE4ull, 0xA74D, 0x5A92, false },
	{ 0xC46052028A20979Aull, 0xC94C, 0x7525, false },

};

const base::extended base::extended_inverse_powers [ 13 ] = {

	{ 0xCCCCCCCCCCCCCCCCull, 0xCCCD, 0x3FFB, false },
	{ 0xA3D70A3D70A3D70Aull, 0x3D71, 0x3FF8, false },
	{ 0xD1B71758E219652Bull, 0xD3C3, 0x3FF1, false },
	{ 0xABCC77118461CEFCull, 0xFDC2, 0x3FE4, false },
	{ 0xE69594BEC44DE15Bull, 0x4C2F, 0x3FC9, false },
	{ 0xCFB11EAD453994BAull, 0x67DE, 0x3F94, false },
	{ 0xA87FEA27A539E9A5ull, 0x3F24, 0x3F2A, false },
	{ 0xDDD0467C64BCE4A0ull, 0xAC7D, 0x3E55, false },
	{ 0xC0314325637A1939ull, 0xFA91, 0x3CAC, false },
	{ 0x9049EE32DB23D21Cull, 0x7133, 0x395A, false },
	{ 0xA2A682A5DA57C0BDull, 0x87A6, 0x32B5, false },
	{ 0xCEAE534F34362DE4ull, 0x4925, 0x256B, false },
	{ 0xA6DD04C8D2CE9FDEull, 0x2DE4, 0x0AD8, false },

};

const base::extended base::extended_one = { 0x8000000000000000ull, 0x0000, 0x3FFF, false };

base::extended_work base::extended_unpack ( const extended& value ) {

	extended_work work;

	work.top = value.high >> 32;
	work.bottom = ( value.high << 32 ) | ( static_cast < uint64_t > ( value.low ) << 16 );
	work.exponent = value.exponent;
	work.negative = value.negative;

	return work;

}

base::extended base::extended_pack ( const extended_work& work ) {

	extended value;

	value.high = ( work.top << 32 ) | ( work.bottom >> 32 );
	value.low = static_cast < uint16_t > ( work.bottom >> 16 );
	value.exponent = static_cast < uint16_t > ( work.exponent < 0 ? 0 : ( work.exponent > 0x7FFF ? 0x7FFF : work.exponent ) );
	value.negative = work.negative;

	return value;

}

bool base::extended_region_zero ( const extended_work& work ) {

	return !work.top && !work.bottom;

}

int32_t base::extended_region_compare ( const extended_work& a, const extended_work& b ) {

	if ( a.top != b.top )
		return a.top < b.top ? -1 : 1;

	if ( a.bottom != b.bottom )
		return a.bottom < b.bottom ? -1 : 1;

	return 0;

}

void base::extended_region_add ( extended_work& to, const extended_work& from ) {

	uint64_t bottom = to.bottom + from.bottom;
	uint64_t carry = bottom < to.bottom ? 1 : 0;

	to.top = ( to.top + from.top + carry ) & 0xFFFFFFFFFFFFull;
	to.bottom = bottom;

}

void base::extended_region_subtract ( extended_work& to, const extended_work& from ) {

	uint64_t borrow = to.bottom < from.bottom ? 1 : 0;

	to.bottom -= from.bottom;
	to.top = ( to.top - from.top - borrow ) & 0xFFFFFFFFFFFFull;

}

void base::extended_shift_up ( extended_work& work, int32_t count ) {

	if ( count <= 0 )
		return;

	if ( count >= 112 ) {

		work.top = 0;
		work.bottom = 0;

		return;

	}

	if ( count >= 64 ) {

		work.top = work.bottom << ( count - 64 );
		work.bottom = 0;

	} else {

		work.top = ( work.top << count ) | ( work.bottom >> ( 64 - count ) );
		work.bottom <<= count;

	}

	work.top &= 0xFFFFFFFFFFFFull;

}

bool base::extended_shift_down ( extended_work& work, int32_t count ) {

	if ( count <= 0 )
		return false;

	bool lost = false;

	if ( count >= 112 ) {

		lost = !extended_region_zero ( work );
		work.top = 0;
		work.bottom = 0;

		return lost;

	}

	if ( count >= 64 ) {

		int32_t rest = count - 64;

		lost = work.bottom != 0 || ( rest && ( work.top & ( ( 1ull << rest ) - 1 ) ) );
		work.bottom = work.top >> rest;
		work.top = 0;

		return lost;

	}

	lost = ( work.bottom & ( ( 1ull << count ) - 1 ) ) != 0;
	work.bottom = ( work.bottom >> count ) | ( work.top << ( 64 - count ) );
	work.top >>= count;

	return lost;

}

void base::extended_times_ten ( extended_work& work ) {

	extended_work eight = work;

	extended_shift_up ( work, 1 );
	extended_shift_up ( eight, 3 );
	extended_region_add ( work, eight );

}

int32_t base::extended_normalize ( extended_work& work ) {

	if ( extended_region_zero ( work ) )
		return 96;

	if ( work.top >> 32 ) {

		int32_t count = 32 - __builtin_clzll ( work.top );

		extended_shift_down ( work, count );

		return -count;

	}

	int32_t position = work.top ? 127 - __builtin_clzll ( work.top ) : 63 - __builtin_clzll ( work.bottom );
	int32_t count = 95 - position;

	extended_shift_up ( work, count );

	return count;

}

base::extended_trouble base::extended_finish ( extended_work& work, bool lost, bool subtract, int32_t exponent, bool round ) {

	int32_t shift = extended_normalize ( work );

	if ( shift > 80 ) {

		work.top = 0;
		work.bottom = 0;
		work.exponent = 0;

		return extended_trouble::CLEAN;

	}

	exponent -= shift;

	if ( exponent >= 0x7FFF ) {

		work.top = 0;
		work.bottom = 0;
		work.exponent = 0;

		return extended_trouble::TOO_LARGE;

	}

	extended_trouble trouble = exponent <= 0 ? extended_trouble::TOO_SMALL : extended_trouble::CLEAN;

	if ( exponent < 0 ) {

		if ( exponent > -81 ) {

			if ( extended_shift_down ( work, -exponent ) )
				lost = true;

		} else {

			work.top = 0;
			work.bottom = 0;
			work.exponent = 0;

			return extended_trouble::TOO_SMALL;

		}

	}

	if ( round ) {

		uint32_t guard = static_cast < uint32_t > ( work.bottom & 0xFFFF );

		work.bottom &= ~0xFFFFull;

		if ( guard & 0x8000 ) {

			bool up = true;

			if ( guard == 0x8000 )
				up = lost ? !subtract : ( ( work.bottom >> 16 ) & 1 ) != 0;

			if ( up ) {

				extended_work unit;

				unit.bottom = 0x10000;
				extended_region_add ( work, unit );

			}

		}

		if ( work.top >> 32 ) {

			extended_shift_down ( work, 1 );
			exponent++;

		}

	}

	work.bottom &= ~0xFFFFull;

	if ( exponent >= 0x7FFF ) {

		work.top = 0;
		work.bottom = 0;
		work.exponent = 0;

		return extended_trouble::TOO_LARGE;

	}

	work.exponent = exponent < 0 ? 0 : exponent;

	return trouble;

}

void base::extended_accumulate ( uint64_t* words, uint64_t low, uint64_t high, int32_t shift ) {

	uint64_t parts [ 3 ] = { low, high, 0 };

	if ( shift ) {

		parts [ 2 ] = high >> ( 64 - shift );
		parts [ 1 ] = ( high << shift ) | ( low >> ( 64 - shift ) );
		parts [ 0 ] = low << shift;

	}

	uint64_t carry = 0;

	for ( int32_t i = 0; i < 3; i++ ) {

		uint64_t sum = words [ i ] + parts [ i ];
		uint64_t next = sum < words [ i ] ? 1 : 0;

		sum += carry;

		if ( sum < carry )
			next = 1;

		words [ i ] = sum;
		carry = next;

	}

}

bool base::extended_multiply_region ( extended_work& to, const extended_work& by ) {

	uint64_t a_high = ( ( to.top & 0xFFFFFFFFull ) << 32 ) | ( to.bottom >> 32 );
	uint64_t a_low = ( to.bottom >> 16 ) & 0xFFFF;
	uint64_t b_high = ( ( by.top & 0xFFFFFFFFull ) << 32 ) | ( by.bottom >> 32 );
	uint64_t b_low = ( by.bottom >> 16 ) & 0xFFFF;
	uint64_t words [ 3 ] = { 0, 0, 0 };
	uint64_t low = 0;
	uint64_t high = 0;

	math::multiply_wide ( a_high, b_high, low, high );
	extended_accumulate ( words, low, high, 32 );
	math::multiply_wide ( a_high, b_low, low, high );
	extended_accumulate ( words, low, high, 16 );
	math::multiply_wide ( a_low, b_high, low, high );
	extended_accumulate ( words, low, high, 16 );
	extended_accumulate ( words, a_low * b_low, 0, 0 );

	to.bottom = words [ 1 ];
	to.top = words [ 2 ] & 0xFFFFFFFFFFFFull;

	return words [ 0 ] != 0;

}

bool base::extended_divide_region ( const extended_work& divisor, extended_work& number ) {

	uint64_t d_low = ( divisor.top << 48 ) | ( divisor.bottom >> 16 );
	uint64_t d_high = ( divisor.top >> 16 ) & 0xFFFF;
	uint64_t x_low = ( number.bottom >> 1 ) | ( number.top << 63 );
	uint64_t x_high = number.top >> 1;
	uint64_t r_low = 0;
	uint64_t r_high = 0;
	uint64_t q_low = 0;
	uint64_t q_high = 0;

	for ( int32_t at = 190; at >= 0; at-- ) {

		uint64_t bit = 0;

		if ( at >= 80 ) {

			int32_t place = at - 80;

			bit = place >= 64 ? ( x_high >> ( place - 64 ) ) & 1 : ( x_low >> place ) & 1;

		}

		r_high = ( r_high << 1 ) | ( r_low >> 63 );
		r_low = ( r_low << 1 ) | bit;

		uint64_t taken = 0;

		if ( r_high > d_high || ( r_high == d_high && r_low >= d_low ) ) {

			uint64_t borrow = r_low < d_low ? 1 : 0;

			r_low -= d_low;
			r_high -= d_high + borrow;
			taken = 1;

		}

		q_high = ( ( q_high << 1 ) | ( q_low >> 63 ) ) & 0xFFFFFFFFFFFFull;
		q_low = ( q_low << 1 ) | taken;

	}

	number.top = q_high;
	number.bottom = q_low;

	return r_low != 0 || r_high != 0;

}

uint32_t base::extended_remainder ( extended_work& divisor, extended_work& number ) {

	int32_t low = divisor.exponent - extended_normalize ( divisor );
	int32_t at = number.exponent - extended_normalize ( number );
	uint64_t quotient = 0;

	while ( at >= low ) {

		uint64_t bit = 0;

		if ( extended_region_compare ( divisor, number ) <= 0 ) {

			extended_region_subtract ( number, divisor );
			bit = 1;

		}

		quotient = ( quotient << 1 ) | bit;
		extended_shift_up ( number, 1 );
		at--;

	}

	if ( extended_finish ( number, false, false, at, false ) == extended_trouble::TOO_SMALL ) {

		number.top = 0;
		number.bottom = 0;
		number.exponent = 0;

	}

	return static_cast < uint32_t > ( quotient & 0xFFFF );

}

bool base::extended_is_zero ( const extended& value ) {

	return !value.exponent && !value.high && !value.low;

}

bool base::extended_is_special ( const extended& value ) {

	return value.exponent == 0x7FFF || ( value.exponent && !( value.high >> 63 ) );

}

bool base::extended_is_infinite ( const extended& value ) {

	return value.exponent == 0x7FFF && value.high == 0x8000000000000000ull && !value.low;

}

bool base::extended_is_integer ( const extended& value ) {

	int32_t whole = static_cast < int32_t > ( value.exponent ) - 0x3FFE;

	if ( whole <= 0 )
		return !value.high && !value.low;

	int32_t fraction = 80 - whole;

	if ( fraction <= 0 )
		return true;

	if ( fraction <= 16 )
		return !( value.low & ( ( 1u << fraction ) - 1 ) );

	return !value.low && !( value.high & ( ( 1ull << ( fraction - 16 ) ) - 1 ) );

}

base::extended base::extended_from_long ( int64_t value ) {

	extended made;

	if ( !value )
		return made;

	uint64_t magnitude = value < 0 ? 0 - static_cast < uint64_t > ( value ) : static_cast < uint64_t > ( value );
	int32_t lead = __builtin_clzll ( magnitude );

	made.high = magnitude << lead;
	made.exponent = static_cast < uint16_t > ( 0x3FFF + 63 - lead );
	made.negative = value < 0;

	return made;

}

bool base::extended_to_long ( const extended& value, int64_t& out ) {

	out = 0;

	int32_t whole = static_cast < int32_t > ( value.exponent ) - 0x3FFE;

	if ( !value.exponent || whole <= 0 )
		return true;

	if ( whole > 63 )
		return false;

	int64_t magnitude = static_cast < int64_t > ( value.high >> ( 64 - whole ) );

	out = value.negative ? -magnitude : magnitude;

	return true;

}

int64_t base::extended_clamp_long ( const extended& value ) {

	int64_t out = 0;

	if ( !extended_to_long ( value, out ) )
		return static_cast < int64_t > ( 0x8000000000000000ull );

	return out;

}

bool base::extended_from_double ( double value, extended& out ) {

	uint64_t bits = __builtin_bit_cast ( uint64_t, value );
	uint32_t field = static_cast < uint32_t > ( ( bits >> 52 ) & 0x7FF );
	uint64_t fraction = bits & 0xFFFFFFFFFFFFFull;

	out = extended ( );
	out.negative = ( bits >> 63 ) != 0;

	if ( !field ) {

		if ( fraction ) {

			out = extended ( );

			return false;

		}

		return true;

	}

	out.high = 0x8000000000000000ull | ( fraction << 11 );
	out.exponent = static_cast < uint16_t > ( field == 0x7FF ? 0x7FFF : field - 1023 + 0x3FFF );

	return true;

}

bool base::extended_from_float ( float value, extended& out ) {

	uint32_t bits = __builtin_bit_cast ( uint32_t, value );
	uint32_t field = ( bits >> 23 ) & 0xFF;
	uint64_t fraction = bits & 0x7FFFFF;

	out = extended ( );
	out.negative = ( bits >> 31 ) != 0;

	if ( !field ) {

		if ( fraction ) {

			out = extended ( );

			return false;

		}

		return true;

	}

	out.high = 0x8000000000000000ull | ( fraction << 40 );
	out.exponent = static_cast < uint16_t > ( field == 0xFF ? 0x7FFF : field - 127 + 0x3FFF );

	return true;

}

double base::extended_to_double ( const extended& value ) {

	uint64_t sign = value.negative ? 0x8000000000000000ull : 0;

	if ( extended_is_zero ( value ) )
		return __builtin_bit_cast ( double, sign );

	if ( value.exponent == 0x7FFF ) {

		uint64_t rest = ( value.high << 1 ) | value.low;

		return __builtin_bit_cast ( double, sign | 0x7FF0000000000000ull | ( rest ? 0x8000000000000ull | ( ( value.high << 1 ) >> 12 ) : 0 ) );

	}

	extended_work work = extended_unpack ( value );
	int32_t exponent = value.exponent;

	if ( !exponent )
		exponent -= extended_normalize ( work );

	uint64_t mantissa = ( work.top << 32 ) | ( work.bottom >> 32 );
	bool sticky = ( work.bottom & 0xFFFFFFFFull ) != 0;
	int32_t field = exponent - 0x3FFF + 1023;
	int32_t drop = 11;

	if ( field <= 0 ) {

		drop += 1 - field;
		field = 0;

	}

	if ( drop > 64 ) {

		sticky = sticky || mantissa;
		mantissa = 0;
		drop = 64;

	}

	uint64_t kept = drop >= 64 ? 0 : mantissa >> drop;
	uint64_t rest = drop >= 64 ? mantissa : mantissa & ( ( 1ull << drop ) - 1 );
	uint64_t half = 1ull << ( drop - 1 );

	if ( rest > half || ( rest == half && ( sticky || ( kept & 1 ) ) ) )
		kept++;

	if ( field && kept >> 53 ) {

		kept >>= 1;
		field++;

	}

	if ( field >= 2047 )
		return __builtin_bit_cast ( double, sign | 0x7FF0000000000000ull );

	uint64_t bits = field ? ( static_cast < uint64_t > ( field ) << 52 ) + ( kept & 0xFFFFFFFFFFFFFull ) : kept;

	return __builtin_bit_cast ( double, sign | bits );

}

base::extended base::extended_sum ( const extended& a, const extended& b, bool subtract, extended_trouble& trouble ) {

	trouble = extended_trouble::CLEAN;

	extended_work small = extended_unpack ( a );
	extended_work large = extended_unpack ( b );

	if ( subtract )
		large.negative = !large.negative;

	int32_t gap = small.exponent - large.exponent;

	if ( gap > 0 ) {

		extended_work swap = small;

		small = large;
		large = swap;
		gap = -gap;

	}

	bool lost = false;

	if ( gap ) {

		if ( gap < -81 )
			return extended_pack ( large );

		lost = extended_shift_down ( small, -gap );

	} else {

		int32_t order = extended_region_compare ( small, large );

		if ( !order ) {

			if ( small.negative != large.negative )
				return extended ( );

			if ( !large.exponent && !( ( large.top >> 31 ) & 1 ) )
				extended_shift_up ( large, 1 );
			else if ( large.exponent || !extended_region_zero ( large ) ) {

				large.exponent++;

				if ( large.exponent >= 0x7FFF ) {

					if ( subtract )
						trouble = extended_trouble::TOO_LARGE;

					return extended ( );

				}

			}

			extended made = extended_pack ( large );

			if ( extended_is_zero ( made ) )
				return extended ( );

			return made;

		}

		if ( order > 0 ) {

			extended_work swap = small;

			small = large;
			large = swap;

		}

	}

	bool minus = small.negative != large.negative;

	if ( minus )
		extended_region_subtract ( large, small );
	else
		extended_region_add ( large, small );

	extended_trouble state = extended_finish ( large, lost, minus, large.exponent, true );

	if ( state == extended_trouble::TOO_LARGE )
		return extended ( );

	trouble = state;

	extended made = extended_pack ( large );

	if ( extended_is_zero ( made ) )
		return extended ( );

	return made;

}

base::extended base::extended_add ( const extended& a, const extended& b, extended_trouble& trouble ) {

	return extended_sum ( a, b, false, trouble );

}

base::extended base::extended_subtract ( const extended& a, const extended& b, extended_trouble& trouble ) {

	return extended_sum ( a, b, true, trouble );

}

base::extended base::extended_multiply ( const extended& a, const extended& b, extended_trouble& trouble ) {

	trouble = extended_trouble::CLEAN;

	if ( extended_is_zero ( a ) || extended_is_zero ( b ) )
		return extended ( );

	extended_work left = extended_unpack ( a );
	extended_work right = extended_unpack ( b );
	int32_t left_exponent = left.exponent;
	int32_t right_exponent = right.exponent;

	if ( !left_exponent )
		left_exponent -= extended_normalize ( left );

	if ( !right_exponent )
		right_exponent -= extended_normalize ( right );

	bool sticky = extended_multiply_region ( right, left );
	extended_trouble state = extended_finish ( right, sticky, false, left_exponent + right_exponent - 0x3FFE, true );

	if ( state == extended_trouble::TOO_LARGE ) {

		extended zero;

		zero.negative = a.negative;

		return zero;

	}

	trouble = state;
	right.negative = a.negative != b.negative;

	return extended_pack ( right );

}

base::extended base::extended_divide ( const extended& a, const extended& b, extended_trouble& trouble ) {

	trouble = extended_trouble::CLEAN;

	if ( extended_is_zero ( b ) ) {

		trouble = extended_trouble::TOO_LARGE;

		return extended ( );

	}

	if ( extended_is_zero ( a ) )
		return extended ( );

	extended_work number = extended_unpack ( a );
	extended_work divisor = extended_unpack ( b );
	int32_t number_exponent = number.exponent;
	int32_t divisor_exponent = divisor.exponent;

	if ( !divisor_exponent )
		divisor_exponent -= extended_normalize ( divisor );

	if ( !number_exponent )
		number_exponent -= extended_normalize ( number );

	bool sticky = extended_divide_region ( divisor, number );
	extended_trouble state = extended_finish ( number, sticky, false, number_exponent - divisor_exponent + 0x3FFF, true );

	if ( state == extended_trouble::TOO_LARGE ) {

		extended zero;

		zero.negative = b.negative;

		return zero;

	}

	trouble = state;
	number.negative = a.negative != b.negative;

	return extended_pack ( number );

}

base::extended base::extended_negate ( const extended& value ) {

	extended_trouble trouble = extended_trouble::CLEAN;

	return extended_sum ( extended ( ), value, true, trouble );

}

int32_t base::extended_magnitude_compare ( const extended& a, const extended& b ) {

	if ( a.exponent != b.exponent )
		return a.exponent < b.exponent ? -1 : 1;

	if ( a.high != b.high )
		return a.high < b.high ? -1 : 1;

	if ( a.low != b.low )
		return a.low < b.low ? -1 : 1;

	return 0;

}

int32_t base::extended_compare ( const extended& a, const extended& b ) {

	if ( a.negative != b.negative )
		return a.negative ? -1 : 1;

	int32_t order = extended_magnitude_compare ( a, b );

	return a.negative ? -order : order;

}

base::extended base::extended_power_of_ten ( int32_t count ) {

	extended result = extended_one;
	extended_trouble trouble = extended_trouble::CLEAN;

	for ( int32_t k = 0; k < 13; k++ ) {

		if ( count & ( 1 << k ) )
			result = extended_multiply ( extended_powers [ k ], result, trouble );

	}

	return result;

}

bool base::extended_parse ( const wchar_t* chars, int32_t length, extended& out ) {

	out = extended ( );

	int32_t at = 0;

	while ( at < length && ( chars [ at ] == L' ' || ( chars [ at ] >= 9 && chars [ at ] <= 13 ) ) )
		at++;

	bool negative = false;

	if ( at < length && ( chars [ at ] == L'-' || chars [ at ] == L'+' ) )
		negative = chars [ at++ ] == L'-';

	uint64_t acc_low = 0;
	uint64_t acc_high = 0;
	int32_t places = 0;
	int32_t whole = 0;
	int32_t zeros = 0;
	int32_t power = 0;
	bool point = false;
	bool started = false;
	bool nonzero = false;
	bool lost = false;

	for ( ; at < length; at++ ) {

		wchar_t c = chars [ at ];

		if ( c >= L'0' && c <= L'9' ) {

			uint64_t digit = static_cast < uint64_t > ( c - L'0' );

			started = true;

			if ( !nonzero && !digit ) {

				if ( point ) {

					zeros++;
					places++;

				}

				continue;

			}

			nonzero = true;

			if ( !point )
				whole++;

			if ( acc_high < 0x10000 ) {

				uint64_t twice_low = acc_low << 1;
				uint64_t twice_high = ( acc_high << 1 ) | ( acc_low >> 63 );
				uint64_t eight_low = acc_low << 3;
				uint64_t eight_high = ( acc_high << 3 ) | ( acc_low >> 61 );
				uint64_t sum = twice_low + eight_low;

				acc_high = twice_high + eight_high + ( sum < twice_low ? 1 : 0 );
				acc_low = sum + digit;

				if ( acc_low < sum )
					acc_high++;

				if ( point )
					places++;

			} else if ( digit )
				lost = true;

			continue;

		}

		if ( c == L'.' ) {

			if ( point )
				return false;

			point = true;
			started = true;

			continue;

		}

		if ( c == L'e' || c == L'E' ) {

			int32_t k = at + 1;
			bool down = false;

			if ( k < length && ( chars [ k ] == L'-' || chars [ k ] == L'+' ) )
				down = chars [ k++ ] == L'-';

			if ( k >= length || chars [ k ] < L'0' || chars [ k ] > L'9' )
				return false;

			while ( k < length && chars [ k ] >= L'0' && chars [ k ] <= L'9' ) {

				if ( power < 100000 )
					power = power * 10 + ( chars [ k ] - L'0' );

				k++;

			}

			if ( down )
				power = -power;

			break;

		}

		if ( c == L'z' )
			return false;

		if ( c == L'-' || c == L'+' )
			break;

		if ( !started )
			return false;

		break;

	}

	if ( !nonzero ) {

		out.negative = negative;

		return true;

	}

	int32_t decimal = power + ( whole ? whole - 1 : -( zeros + 1 ) );

	if ( decimal > 4956 || decimal < -4956 )
		return false;

	int32_t scale = power - places;

	while ( scale > 0 ) {

		uint64_t twice_low = acc_low << 1;
		uint64_t twice_high = ( acc_high << 1 ) | ( acc_low >> 63 );
		uint64_t eight_low = acc_low << 3;
		uint64_t eight_high = ( acc_high << 3 ) | ( acc_low >> 61 );
		uint64_t sum = twice_low + eight_low;
		uint64_t high = twice_high + eight_high + ( sum < twice_low ? 1 : 0 );

		if ( high >= 0x10000 )
			break;

		acc_low = sum;
		acc_high = high;
		scale--;

	}

	extended_work work;

	work.top = ( acc_high << 16 ) | ( acc_low >> 48 );
	work.bottom = acc_low << 16;
	extended_finish ( work, lost, false, 0x3FFE + 80, true );

	extended result = extended_pack ( work );
	extended_trouble trouble = extended_trouble::CLEAN;

	if ( scale > 0 )
		result = extended_multiply ( result, extended_power_of_ten ( scale ), trouble );
	else if ( scale < 0 ) {

		int32_t count = -scale;
		int32_t exponent = work.exponent;

		if ( count > 4096 ) {

			extended_work divisor = extended_unpack ( extended_powers [ 12 ] );

			exponent -= divisor.exponent;
			extended_divide_region ( divisor, work );
			exponent += 0x3FFF;
			count -= 4096;

		}

		extended_work divisor = extended_unpack ( extended_power_of_ten ( count ) );

		exponent -= divisor.exponent;

		bool sticky = extended_divide_region ( divisor, work );

		exponent += 0x3FFF;
		trouble = extended_finish ( work, sticky, false, exponent, true );

		if ( trouble == extended_trouble::TOO_SMALL )
			return false;

		result = trouble == extended_trouble::TOO_LARGE ? extended ( ) : extended_pack ( work );

	}

	if ( trouble == extended_trouble::TOO_SMALL )
		return false;

	out = result;
	out.negative = negative;

	return true;

}

int32_t base::extended_digits ( const extended& value, int32_t count, uint8_t* digits, int32_t& exponent ) {

	if ( count > 23 )
		count = 23;

	if ( count < 0 )
		count = 0;

	exponent = 0;

	extended y = value;
	extended t = extended_one;
	extended_trouble trouble = extended_trouble::CLEAN;
	int32_t expon = 0;

	y.negative = false;

	if ( extended_is_zero ( y ) ) {

		digits [ 0 ] = 0;

		return 1;

	}

	int32_t order = extended_magnitude_compare ( extended_one, y );

	if ( order < 0 ) {

		extended u = y;
		int32_t step = 16;

		u.exponent = 0x3FFF + 79;

		for ( int32_t k = 4; k >= 0; k-- ) {

			extended part = extended_divide ( u, extended_powers [ k ], trouble );

			if ( extended_is_integer ( part ) ) {

				u = part;
				expon += step;

			}

			step >>= 1;

		}

		u.exponent = static_cast < uint16_t > ( u.exponent + y.exponent - ( 0x3FFF + 79 ) );
		y = u;
		step = 4096;

		for ( int32_t k = 12; extended_magnitude_compare ( extended_powers [ 0 ], u ) <= 0; k-- ) {

			if ( extended_magnitude_compare ( extended_powers [ k ], u ) <= 0 ) {

				u = extended_divide ( u, extended_powers [ k ], trouble );
				t = extended_multiply ( extended_powers [ k ], t, trouble );
				expon += step;

			}

			step >>= 1;

			if ( !step )
				break;

		}

	} else if ( order > 0 ) {

		if ( !y.exponent ) {

			while ( !( y.high >> 63 ) ) {

				y = extended_multiply ( extended_powers [ 0 ], y, trouble );
				expon--;

			}

		} else {

			extended_work w = extended_unpack ( y );

			for ( int32_t i = 0; i < 24; i++ ) {

				if ( w.bottom & 7 )
					break;

				extended_work u = w;

				extended_shift_down ( u, 2 );
				extended_region_add ( u, w );
				u.exponent += 3;

				while ( u.top >> 32 ) {

					extended_shift_down ( u, 1 );
					u.exponent++;

				}

				if ( u.bottom & 0xFFFF )
					break;

				if ( u.exponent >= 0x3FFF )
					break;

				w = u;
				expon--;

			}

			y = extended_pack ( w );

		}

		extended w = y;
		int32_t step = -4096;

		for ( int32_t i = 12; extended_magnitude_compare ( extended_one, w ) > 0; i-- ) {

			if ( extended_magnitude_compare ( extended_inverse_powers [ i ], w ) >= 0 ) {

				w = extended_multiply ( extended_powers [ i ], w, trouble );
				t = extended_multiply ( extended_powers [ i ], t, trouble );
				expon += step;

			}

			step /= 2;

			if ( !step )
				break;

		}

		t = extended_divide ( extended_one, t, trouble );

	}

	extended_work divisor = extended_unpack ( t );
	extended_work number = extended_unpack ( y );
	uint32_t digit = extended_remainder ( divisor, number );

	while ( !digit && !extended_region_zero ( number ) ) {

		extended_times_ten ( number );
		digit = extended_remainder ( divisor, number );
		expon--;

	}

	int32_t used = 0;

	if ( digit == 10 ) {

		digits [ used++ ] = 1;
		expon++;

	} else
		digits [ used++ ] = static_cast < uint8_t > ( digit );

	for ( int32_t k = 0; k <= count; k++ ) {

		extended_times_ten ( number );
		digits [ used++ ] = static_cast < uint8_t > ( extended_remainder ( divisor, number ) );

	}

	uint8_t last = digits [ --used ];

	if ( last > 4 ) {

		bool up = true;

		if ( last == 5 && extended_region_zero ( number ) && ( used == 1 || !( digits [ used - 1 ] & 1 ) ) )
			up = false;

		for ( int32_t i = used - 1; up && i >= 1; i-- ) {

			if ( ++digits [ i ] <= 9 )
				up = false;
			else
				digits [ i ] = 0;

		}

		if ( up && ++digits [ 0 ] > 9 ) {

			digits [ 0 ] = 1;
			expon++;

		}

	}

	while ( used > 1 && !digits [ used - 1 ] )
		used--;

	exponent = expon;

	return used;

}

int32_t base::extended_text ( const extended& value, int32_t count, wchar_t* out, int32_t room ) {

	int32_t length = 0;

	if ( room <= 0 )
		return 0;

	auto put = [ & ] ( wchar_t c ) {

		if ( length < room - 1 )
			out [ length++ ] = c;

		out [ length ] = 0;

	};

	auto put_text = [ & ] ( const wchar_t* text ) {

		while ( *text )
			put ( *text++ );

	};

	out [ 0 ] = 0;

	if ( extended_is_infinite ( value ) ) {

		put_text ( value.negative ? L"-Inf" : L"+Inf" );

		return length;

	}

	if ( extended_is_special ( value ) ) {

		put_text ( L"NaN" );

		return length;

	}

	uint8_t digits [ 32 ];
	int32_t exponent = 0;
	int32_t used = extended_digits ( value, count, digits, exponent );

	if ( value.negative )
		put ( L'-' );

	put ( static_cast < wchar_t > ( L'0' + digits [ 0 ] ) );
	put ( L'.' );

	if ( used == 1 )
		put ( L'0' );

	for ( int32_t i = 1; i < used; i++ )
		put ( static_cast < wchar_t > ( L'0' + digits [ i ] ) );

	if ( exponent ) {

		wchar_t number [ 12 ];
		int32_t size = 0;
		uint32_t magnitude = static_cast < uint32_t > ( exponent < 0 ? -exponent : exponent );

		put ( L'e' );

		if ( exponent < 0 )
			put ( L'-' );

		do {

			number [ size++ ] = static_cast < wchar_t > ( L'0' + magnitude % 10 );
			magnitude /= 10;

		} while ( magnitude && size < 12 );

		while ( size )
			put ( number [ --size ] );

	}

	return length;

}
