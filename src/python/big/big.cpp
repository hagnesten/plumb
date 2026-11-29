#include "python/big/big.h"
#include "base/utility/utility.h"

void python::big_trim ( big& item ) {

	while ( !item.limbs.empty ( ) && item.limbs.back ( ) == 0 )
		item.limbs.pop ( );

	if ( item.limbs.empty ( ) )
		item.negative = false;

}

void python::big_from_unsigned ( big& out, uint64_t number ) {

	out.limbs.clear ( );
	out.negative = false;

	while ( number ) {

		out.limbs.push ( static_cast < uint32_t > ( number ) );
		number >>= 32;

	}

}

void python::big_from_signed ( big& out, int64_t number ) {

	bool negative = number < 0;

	big_from_unsigned ( out, negative ? static_cast < uint64_t > ( 0 ) - static_cast < uint64_t > ( number ) : static_cast < uint64_t > ( number ) );
	out.negative = negative;

}

bool python::big_zero ( const big& item ) {

	return item.limbs.empty ( );

}

bool python::big_fits ( const big& item, int64_t& out ) {

	if ( item.limbs.count ( ) > 2 )
		return false;

	uint64_t magnitude = 0;

	if ( item.limbs.count ( ) > 0 )
		magnitude = item.limbs [ 0 ];

	if ( item.limbs.count ( ) > 1 )
		magnitude |= static_cast < uint64_t > ( item.limbs [ 1 ] ) << 32;

	if ( !item.negative ) {

		if ( magnitude > 0x7FFFFFFFFFFFFFFFull )
			return false;

		out = static_cast < int64_t > ( magnitude );

		return true;

	}

	if ( magnitude > 0x8000000000000000ull )
		return false;

	out = static_cast < int64_t > ( static_cast < uint64_t > ( 0 ) - magnitude );

	return true;

}

int64_t python::big_bit_length ( const big& item ) {

	if ( item.limbs.empty ( ) )
		return 0;

	return static_cast < int64_t > ( item.limbs.count ( ) - 1 ) * 32 + ( 32 - __builtin_clz ( item.limbs.back ( ) ) );

}

int32_t python::big_compare_magnitude ( const big& a, const big& b ) {

	if ( a.limbs.count ( ) != b.limbs.count ( ) )
		return a.limbs.count ( ) < b.limbs.count ( ) ? -1 : 1;

	for ( int32_t i = a.limbs.count ( ) - 1; i >= 0; i-- ) {

		uint32_t x = a.limbs [ static_cast < size_t > ( i ) ];
		uint32_t y = b.limbs [ static_cast < size_t > ( i ) ];

		if ( x != y )
			return x < y ? -1 : 1;

	}

	return 0;

}

int32_t python::big_compare ( const big& a, const big& b ) {

	if ( a.negative != b.negative )
		return a.negative ? -1 : 1;

	int32_t order = big_compare_magnitude ( a, b );

	return a.negative ? -order : order;

}

void python::big_add_magnitude ( big& out, const big& a, const big& b ) {

	big made;
	int32_t longest = base::max ( a.limbs.count ( ), b.limbs.count ( ) );
	uint64_t carry = 0;

	made.limbs.reserve ( static_cast < size_t > ( longest + 1 ) );

	for ( int32_t i = 0; i < longest; i++ ) {

		uint64_t sum = carry;

		if ( i < a.limbs.count ( ) )
			sum += a.limbs [ static_cast < size_t > ( i ) ];

		if ( i < b.limbs.count ( ) )
			sum += b.limbs [ static_cast < size_t > ( i ) ];

		made.limbs.push ( static_cast < uint32_t > ( sum ) );
		carry = sum >> 32;

	}

	if ( carry )
		made.limbs.push ( static_cast < uint32_t > ( carry ) );

	out.limbs = base::move ( made.limbs );

}

void python::big_subtract_magnitude ( big& out, const big& a, const big& b ) {

	big made;
	int64_t borrow = 0;

	made.limbs.reserve ( a.limbs.size ( ) );

	for ( int32_t i = 0; i < a.limbs.count ( ); i++ ) {

		int64_t difference = static_cast < int64_t > ( a.limbs [ static_cast < size_t > ( i ) ] ) - borrow;

		if ( i < b.limbs.count ( ) )
			difference -= b.limbs [ static_cast < size_t > ( i ) ];

		borrow = 0;

		if ( difference < 0 ) {

			difference += 0x100000000ll;
			borrow = 1;

		}

		made.limbs.push ( static_cast < uint32_t > ( difference ) );

	}

	out.limbs = base::move ( made.limbs );

}

void python::big_add_signed ( big& out, const big& a, const big& b, bool flip ) {

	bool a_negative = a.negative;
	bool b_negative = flip ? !b.negative && !b.limbs.empty ( ) : b.negative;

	if ( a_negative == b_negative ) {

		big_add_magnitude ( out, a, b );
		out.negative = a_negative;

	} else {

		int32_t order = big_compare_magnitude ( a, b );

		if ( order >= 0 ) {

			big_subtract_magnitude ( out, a, b );
			out.negative = a_negative;

		} else {

			big_subtract_magnitude ( out, b, a );
			out.negative = b_negative;

		}

	}

	big_trim ( out );

}

void python::big_add ( big& out, const big& a, const big& b ) {

	big_add_signed ( out, a, b, false );

}

void python::big_subtract ( big& out, const big& a, const big& b ) {

	big_add_signed ( out, a, b, true );

}

void python::big_multiply ( big& out, const big& a, const big& b ) {

	big made;

	if ( a.limbs.empty ( ) || b.limbs.empty ( ) ) {

		out.limbs.clear ( );
		out.negative = false;

		return;

	}

	made.limbs.fill ( a.limbs.size ( ) + b.limbs.size ( ), 0 );

	for ( int32_t i = 0; i < a.limbs.count ( ); i++ ) {

		uint64_t carry = 0;
		uint64_t x = a.limbs [ static_cast < size_t > ( i ) ];

		for ( int32_t j = 0; j < b.limbs.count ( ); j++ ) {

			uint64_t sum = x * b.limbs [ static_cast < size_t > ( j ) ] + made.limbs [ static_cast < size_t > ( i + j ) ] + carry;

			made.limbs [ static_cast < size_t > ( i + j ) ] = static_cast < uint32_t > ( sum );
			carry = sum >> 32;

		}

		int32_t at = i + b.limbs.count ( );

		while ( carry ) {

			uint64_t sum = static_cast < uint64_t > ( made.limbs [ static_cast < size_t > ( at ) ] ) + carry;

			made.limbs [ static_cast < size_t > ( at ) ] = static_cast < uint32_t > ( sum );
			carry = sum >> 32;
			at++;

		}

	}

	made.negative = a.negative != b.negative;
	big_trim ( made );
	out.limbs = base::move ( made.limbs );
	out.negative = made.negative;

}

void python::big_multiply_small ( big& item, uint32_t factor, uint32_t addend ) {

	uint64_t carry = addend;

	for ( uint32_t& limb : item.limbs ) {

		uint64_t product = static_cast < uint64_t > ( limb ) * factor + carry;

		limb = static_cast < uint32_t > ( product );
		carry = product >> 32;

	}

	if ( carry )
		item.limbs.push ( static_cast < uint32_t > ( carry ) );

	big_trim ( item );

}

uint32_t python::big_divide_small ( big& item, uint32_t divisor ) {

	uint64_t remainder = 0;

	for ( int32_t i = item.limbs.count ( ) - 1; i >= 0; i-- ) {

		uint64_t current = ( remainder << 32 ) | item.limbs [ static_cast < size_t > ( i ) ];

		item.limbs [ static_cast < size_t > ( i ) ] = static_cast < uint32_t > ( current / divisor );
		remainder = current % divisor;

	}

	big_trim ( item );

	return static_cast < uint32_t > ( remainder );

}

void python::big_divide_magnitude ( big& quotient, big& remainder, const big& a, const big& b ) {

	big q;
	big r;

	if ( big_compare_magnitude ( a, b ) < 0 ) {

		remainder.limbs = a.limbs;
		quotient.limbs.clear ( );

		return;

	}

	if ( b.limbs.count ( ) == 1 ) {

		q.limbs = a.limbs;

		uint32_t rest = big_divide_small ( q, b.limbs [ 0 ] );

		big_from_unsigned ( r, rest );
		quotient.limbs = base::move ( q.limbs );
		remainder.limbs = base::move ( r.limbs );

		return;

	}

	int64_t bits = big_bit_length ( a );

	q.limbs.fill ( a.limbs.size ( ), 0 );
	r.limbs.reserve ( b.limbs.size ( ) + 1 );

	for ( int64_t bit = bits - 1; bit >= 0; bit-- ) {

		uint32_t carry = ( a.limbs [ static_cast < size_t > ( bit / 32 ) ] >> ( bit % 32 ) ) & 1;

		for ( uint32_t& limb : r.limbs ) {

			uint32_t next = limb >> 31;

			limb = ( limb << 1 ) | carry;
			carry = next;

		}

		if ( carry )
			r.limbs.push ( carry );

		if ( big_compare_magnitude ( r, b ) >= 0 ) {

			big_subtract_magnitude ( r, r, b );

			while ( !r.limbs.empty ( ) && r.limbs.back ( ) == 0 )
				r.limbs.pop ( );

			q.limbs [ static_cast < size_t > ( bit / 32 ) ] |= 1u << ( bit % 32 );

		}

	}

	q.negative = false;
	big_trim ( q );
	quotient.limbs = base::move ( q.limbs );
	remainder.limbs = base::move ( r.limbs );

}

bool python::big_divide ( big& quotient, big& remainder, const big& a, const big& b ) {

	if ( b.limbs.empty ( ) )
		return false;

	bool a_negative = a.negative;
	bool b_negative = b.negative;
	big q;
	big r;

	big_divide_magnitude ( q, r, a, b );
	q.negative = false;
	r.negative = false;
	big_trim ( q );
	big_trim ( r );

	if ( a_negative != b_negative && !r.limbs.empty ( ) ) {

		big one;

		big_from_unsigned ( one, 1 );
		big_add_magnitude ( q, q, one );
		big_subtract_magnitude ( r, b, r );
		r.negative = false;
		big_trim ( r );

	}

	q.negative = a_negative != b_negative;
	big_trim ( q );
	r.negative = b_negative;
	big_trim ( r );
	quotient.limbs = base::move ( q.limbs );
	quotient.negative = q.negative;
	remainder.limbs = base::move ( r.limbs );
	remainder.negative = r.negative;

	return true;

}

void python::big_shift_left ( big& out, const big& a, int64_t bits ) {

	big made;
	int64_t whole = bits / 32;
	int32_t part = static_cast < int32_t > ( bits % 32 );

	if ( a.limbs.empty ( ) ) {

		out.limbs.clear ( );
		out.negative = false;

		return;

	}

	made.limbs.fill ( static_cast < size_t > ( whole ), 0 );

	uint32_t carry = 0;

	for ( uint32_t limb : a.limbs ) {

		made.limbs.push ( part ? ( limb << part ) | carry : limb );
		carry = part ? limb >> ( 32 - part ) : 0;

	}

	if ( carry )
		made.limbs.push ( carry );

	made.negative = a.negative;
	out.limbs = base::move ( made.limbs );
	out.negative = made.negative;
	big_trim ( out );

}

void python::big_shift_magnitude_right ( big& out, const big& a, int64_t bits ) {

	big made;
	int64_t whole = bits / 32;
	int32_t part = static_cast < int32_t > ( bits % 32 );

	for ( int64_t i = whole; i < a.limbs.count ( ); i++ ) {

		uint32_t low = a.limbs [ static_cast < size_t > ( i ) ] >> part;
		uint32_t high = part && i + 1 < a.limbs.count ( ) ? a.limbs [ static_cast < size_t > ( i + 1 ) ] << ( 32 - part ) : 0;

		made.limbs.push ( low | high );

	}

	out.limbs = base::move ( made.limbs );
	out.negative = false;
	big_trim ( out );

}

void python::big_shift_right ( big& out, const big& a, int64_t bits ) {

	if ( !a.negative ) {

		big_shift_magnitude_right ( out, a, bits );

		return;

	}

	big one;
	big work;

	big_from_unsigned ( one, 1 );
	big_subtract_magnitude ( work, a, one );
	big_trim ( work );
	big_shift_magnitude_right ( work, work, bits );
	big_add_magnitude ( work, work, one );
	work.negative = true;
	big_trim ( work );
	out.limbs = base::move ( work.limbs );
	out.negative = work.negative;

}

void python::big_power ( big& out, const big& base_value, uint64_t exponent ) {

	big result;
	big square = base_value;

	big_from_unsigned ( result, 1 );

	while ( exponent ) {

		if ( exponent & 1 )
			big_multiply ( result, result, square );

		exponent >>= 1;

		if ( exponent )
			big_multiply ( square, square, square );

	}

	out.limbs = base::move ( result.limbs );
	out.negative = result.negative;

}

void python::big_power_of_ten ( big& out, int32_t exponent ) {

	big_from_unsigned ( out, 1 );

	while ( exponent >= 9 ) {

		big_multiply_small ( out, 1000000000u, 0 );
		exponent -= 9;

	}

	uint32_t rest = 1;

	while ( exponent-- > 0 )
		rest *= 10;

	big_multiply_small ( out, rest, 0 );

}

void python::big_negate ( big& item ) {

	if ( !item.limbs.empty ( ) )
		item.negative = !item.negative;

}

void python::big_twos ( const big& item, int32_t count, base::list < uint32_t >& out ) {

	out.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t i = 0; i < item.limbs.count ( ); i++ )
		out [ static_cast < size_t > ( i ) ] = item.limbs [ static_cast < size_t > ( i ) ];

	if ( !item.negative )
		return;

	uint64_t borrow = 1;

	for ( int32_t i = 0; i < count; i++ ) {

		uint64_t limb = out [ static_cast < size_t > ( i ) ];
		uint64_t taken = limb - borrow;

		borrow = limb < borrow ? 1 : 0;
		out [ static_cast < size_t > ( i ) ] = ~static_cast < uint32_t > ( taken );

	}

}

void python::big_bitwise ( big& out, const big& a, const big& b, int32_t operation ) {

	int32_t count = base::max ( a.limbs.count ( ), b.limbs.count ( ) ) + 1;
	base::list < uint32_t > x;
	base::list < uint32_t > y;

	big_twos ( a, count, x );
	big_twos ( b, count, y );

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t left = x [ static_cast < size_t > ( i ) ];
		uint32_t right = y [ static_cast < size_t > ( i ) ];

		x [ static_cast < size_t > ( i ) ] = operation == 0 ? left & right : ( operation == 1 ? left | right : left ^ right );

	}

	bool negative = ( x.back ( ) >> 31 ) != 0;

	if ( negative ) {

		uint64_t carry = 1;

		for ( int32_t i = 0; i < count; i++ ) {

			uint64_t sum = static_cast < uint64_t > ( ~x [ static_cast < size_t > ( i ) ] ) + carry;

			x [ static_cast < size_t > ( i ) ] = static_cast < uint32_t > ( sum );
			carry = sum >> 32;

		}

	}

	out.limbs = base::move ( x );
	out.negative = negative;
	big_trim ( out );

}

void python::big_to_text ( const big& item, int32_t radix, bool upper, base::list < wchar_t >& out ) {

	if ( item.limbs.empty ( ) ) {

		out.push ( L'0' );

		return;

	}

	uint32_t chunk = static_cast < uint32_t > ( radix );
	int32_t digits = 1;

	while ( static_cast < uint64_t > ( chunk ) * static_cast < uint64_t > ( radix ) <= 0xFFFFFFFFull ) {

		chunk *= static_cast < uint32_t > ( radix );
		digits++;

	}

	big work;
	base::list < wchar_t > reverse;
	const wchar_t* table = upper ? L"0123456789ABCDEF" : L"0123456789abcdef";

	work.limbs = item.limbs;

	while ( !work.limbs.empty ( ) ) {

		uint32_t part = big_divide_small ( work, chunk );

		for ( int32_t i = 0; i < digits; i++ ) {

			if ( work.limbs.empty ( ) && part == 0 )
				break;

			reverse.push ( table [ part % static_cast < uint32_t > ( radix ) ] );
			part /= static_cast < uint32_t > ( radix );

		}

	}

	if ( item.negative )
		out.push ( L'-' );

	for ( int32_t i = reverse.count ( ) - 1; i >= 0; i-- )
		out.push ( reverse [ static_cast < size_t > ( i ) ] );

}

bool python::big_from_text ( big& out, const wchar_t* text, int32_t length, int32_t radix ) {

	out.limbs.clear ( );
	out.negative = false;

	bool any = false;

	for ( int32_t i = 0; i < length; i++ ) {

		wchar_t c = text [ i ];
		int32_t digit = -1;

		if ( c == L'_' )
			continue;

		if ( c >= L'0' && c <= L'9' )
			digit = c - L'0';
		else if ( c >= L'a' && c <= L'z' )
			digit = c - L'a' + 10;
		else if ( c >= L'A' && c <= L'Z' )
			digit = c - L'A' + 10;

		if ( digit < 0 || digit >= radix )
			return false;

		big_multiply_small ( out, static_cast < uint32_t > ( radix ), static_cast < uint32_t > ( digit ) );
		any = true;

	}

	return any;

}

double python::scale_two ( double number, int64_t exponent ) {

	while ( exponent > 1000 ) {

		number *= __builtin_bit_cast ( double, static_cast < uint64_t > ( 1000 + 1023 ) << 52 );
		exponent -= 1000;

		if ( number > 1.7976931348623157e308 || number < -1.7976931348623157e308 )
			return number;

	}

	while ( exponent < -1000 ) {

		number *= __builtin_bit_cast ( double, static_cast < uint64_t > ( -1000 + 1023 ) << 52 );
		exponent += 1000;

	}

	return number * __builtin_bit_cast ( double, static_cast < uint64_t > ( exponent + 1023 ) << 52 );

}

double python::compose_double ( const big& mantissa, int64_t exponent, bool sticky, bool negative ) {

	double sign = negative ? -1.0 : 1.0;
	double zero = __builtin_bit_cast ( double, negative ? 0x8000000000000000ull : 0ull );

	if ( mantissa.limbs.empty ( ) )
		return zero;

	int64_t bits = big_bit_length ( mantissa );
	int64_t top = bits - 1 + exponent;

	if ( top > 1023 )
		return sign * __builtin_huge_val ( );

	int64_t keep = 53;

	if ( top < -1022 )
		keep = 53 - ( -1022 - top );

	if ( keep < 0 )
		return zero;

	if ( keep == 0 ) {

		bool power = true;

		for ( int32_t i = 0; i < mantissa.limbs.count ( ) - 1 && power; i++ )
			power = mantissa.limbs [ static_cast < size_t > ( i ) ] == 0;

		power = power && ( mantissa.limbs.back ( ) & ( mantissa.limbs.back ( ) - 1 ) ) == 0;

		if ( power && !sticky )
			return zero;

		return sign * __builtin_bit_cast ( double, static_cast < uint64_t > ( 1 ) );

	}

	int64_t shift = bits - keep;
	uint64_t kept = 0;

	if ( shift <= 0 ) {

		for ( int32_t i = mantissa.limbs.count ( ) - 1; i >= 0; i-- )
			kept = ( kept << 32 ) | mantissa.limbs [ static_cast < size_t > ( i ) ];

		return sign * scale_two ( static_cast < double > ( kept ), exponent );

	}

	big high;

	big_shift_magnitude_right ( high, mantissa, shift );

	for ( int32_t i = high.limbs.count ( ) - 1; i >= 0; i-- )
		kept = ( kept << 32 ) | high.limbs [ static_cast < size_t > ( i ) ];

	int64_t half_bit = shift - 1;
	bool half = ( mantissa.limbs [ static_cast < size_t > ( half_bit / 32 ) ] >> ( half_bit % 32 ) ) & 1;
	bool rest = sticky;

	for ( int64_t i = 0; i < half_bit / 32 && !rest; i++ )
		rest = mantissa.limbs [ static_cast < size_t > ( i ) ] != 0;

	if ( !rest && half_bit % 32 )
		rest = ( mantissa.limbs [ static_cast < size_t > ( half_bit / 32 ) ] & ( ( 1u << ( half_bit % 32 ) ) - 1 ) ) != 0;

	if ( half && ( rest || ( kept & 1 ) ) )
		kept++;

	return sign * scale_two ( static_cast < double > ( kept ), exponent + shift );

}

double python::big_to_double ( const big& item ) {

	return compose_double ( item, 0, false, item.negative );

}

bool python::big_from_double ( big& out, double number ) {

	uint64_t bits = __builtin_bit_cast ( uint64_t, number );
	int32_t biased = static_cast < int32_t > ( ( bits >> 52 ) & 0x7FF );

	if ( biased == 0x7FF )
		return false;

	out.limbs.clear ( );
	out.negative = false;

	if ( biased < 1023 )
		return true;

	uint64_t fraction = ( bits & 0xFFFFFFFFFFFFFull ) | 0x10000000000000ull;
	int64_t exponent = biased - 1075;
	big made;

	big_from_unsigned ( made, fraction );

	if ( exponent >= 0 )
		big_shift_left ( made, made, exponent );
	else
		big_shift_magnitude_right ( made, made, -exponent );

	made.negative = ( bits >> 63 ) != 0;
	big_trim ( made );
	out.limbs = base::move ( made.limbs );
	out.negative = made.negative;

	return true;

}

uint64_t python::big_hash ( const big& item ) {

	uint64_t hash = 0x9E3779B97F4A7C15ull;

	for ( uint32_t limb : item.limbs )
		hash = ( hash ^ limb ) * 0x100000001B3ull;

	return item.negative ? ~hash : hash;

}
