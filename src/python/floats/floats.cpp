#include "python/floats/floats.h"
#include "python/big/big.h"
#include "runtime/rounding/rounding.h"

bool python::float_finite ( double number ) {

	return ( ( __builtin_bit_cast ( uint64_t, number ) >> 52 ) & 0x7FF ) != 0x7FF;

}

bool python::float_nan ( double number ) {

	return ( __builtin_bit_cast ( uint64_t, number ) & 0x7FFFFFFFFFFFFFFFull ) > 0x7FF0000000000000ull;

}

double python::signed_zero ( bool negative ) {

	return __builtin_bit_cast ( double, negative ? 0x8000000000000000ull : 0ull );

}

bool python::float_negative ( double number ) {

	return ( __builtin_bit_cast ( uint64_t, number ) >> 63 ) != 0;

}

void python::shortest_digits ( double magnitude, decimal_digits& out ) {

	uint64_t bits = __builtin_bit_cast ( uint64_t, magnitude );
	int32_t biased = static_cast < int32_t > ( ( bits >> 52 ) & 0x7FF );
	uint64_t fraction = bits & 0xFFFFFFFFFFFFFull;
	uint64_t mantissa = biased ? fraction | 0x10000000000000ull : fraction;
	int32_t exponent = biased ? biased - 1075 : -1074;
	bool even = ( mantissa & 1 ) == 0;
	bool boundary = biased > 1 && fraction == 0;
	big r;
	big s;
	big plus;
	big minus;
	big sum;

	out.digits.clear ( );
	out.point = 0;
	big_from_unsigned ( r, mantissa );
	big_from_unsigned ( plus, 1 );
	big_from_unsigned ( minus, 1 );
	big_from_unsigned ( s, 1 );

	if ( exponent >= 0 ) {

		big_shift_left ( r, r, exponent + ( boundary ? 2 : 1 ) );
		big_shift_left ( s, s, boundary ? 2 : 1 );
		big_shift_left ( plus, plus, exponent + ( boundary ? 1 : 0 ) );
		big_shift_left ( minus, minus, exponent );

	} else {

		big_shift_left ( r, r, boundary ? 2 : 1 );
		big_shift_left ( s, s, ( boundary ? 2 : 1 ) - exponent );

		if ( boundary )
			big_shift_left ( plus, plus, 1 );

	}

	int64_t top = exponent + 63 - __builtin_clzll ( mantissa );
	double estimate = static_cast < double > ( top ) * 0.30102999566398114;
	int32_t k = static_cast < int32_t > ( estimate );

	if ( static_cast < double > ( k ) < estimate )
		k++;

	big scale;

	if ( k >= 0 ) {

		big_power_of_ten ( scale, k );
		big_multiply ( s, s, scale );

	} else {

		big_power_of_ten ( scale, -k );
		big_multiply ( r, r, scale );
		big_multiply ( plus, plus, scale );
		big_multiply ( minus, minus, scale );

	}

	for ( ;; ) {

		big_add_magnitude ( sum, r, plus );

		int32_t order = big_compare_magnitude ( sum, s );

		if ( even ? order < 0 : order <= 0 )
			break;

		big_multiply_small ( s, 10, 0 );
		k++;

	}

	for ( ;; ) {

		big_add_magnitude ( sum, r, plus );
		big_multiply_small ( sum, 10, 0 );

		int32_t order = big_compare_magnitude ( sum, s );

		if ( even ? order >= 0 : order > 0 )
			break;

		big_multiply_small ( r, 10, 0 );
		big_multiply_small ( plus, 10, 0 );
		big_multiply_small ( minus, 10, 0 );
		k--;

	}

	out.point = k;

	for ( int32_t guard = 0; guard < 40; guard++ ) {

		big_multiply_small ( r, 10, 0 );
		big_multiply_small ( plus, 10, 0 );
		big_multiply_small ( minus, 10, 0 );

		uint8_t digit = 0;

		while ( big_compare_magnitude ( r, s ) >= 0 ) {

			big_subtract_magnitude ( r, r, s );
			big_trim ( r );
			digit++;

		}

		int32_t low_order = big_compare_magnitude ( r, minus );

		big_add_magnitude ( sum, r, plus );

		int32_t high_order = big_compare_magnitude ( sum, s );
		bool low = even ? low_order <= 0 : low_order < 0;
		bool high = even ? high_order >= 0 : high_order > 0;

		if ( !low && !high ) {

			out.digits.push ( digit );

			continue;

		}

		if ( low && high ) {

			big twice;

			big_shift_left ( twice, r, 1 );

			if ( big_compare_magnitude ( twice, s ) >= 0 )
				digit++;

		} else if ( high )
			digit++;

		out.digits.push ( digit );

		break;

	}

	while ( !out.digits.empty ( ) && out.digits.back ( ) == 0 )
		out.digits.pop ( );

}

void python::exact_digits ( double magnitude, decimal_digits& out ) {

	uint64_t bits = __builtin_bit_cast ( uint64_t, magnitude );
	int32_t biased = static_cast < int32_t > ( ( bits >> 52 ) & 0x7FF );
	uint64_t fraction = bits & 0xFFFFFFFFFFFFFull;
	uint64_t mantissa = biased ? fraction | 0x10000000000000ull : fraction;
	int32_t exponent = biased ? biased - 1075 : -1074;
	big number;
	base::list < wchar_t > text;

	out.digits.clear ( );
	out.point = 0;

	if ( !mantissa )
		return;

	big_from_unsigned ( number, mantissa );

	if ( exponent >= 0 )
		big_shift_left ( number, number, exponent );
	else {

		big five;
		big power;

		big_from_unsigned ( five, 5 );
		big_power ( power, five, static_cast < uint64_t > ( -exponent ) );
		big_multiply ( number, number, power );

	}

	big_to_text ( number, 10, false, text );

	for ( wchar_t c : text )
		out.digits.push ( static_cast < uint8_t > ( c - L'0' ) );

	out.point = text.count ( ) + ( exponent < 0 ? exponent : 0 );

	while ( !out.digits.empty ( ) && out.digits.back ( ) == 0 )
		out.digits.pop ( );

}

void python::round_digits ( decimal_digits& item, int32_t keep ) {

	int32_t count = item.digits.count ( );

	if ( keep >= count )
		return;

	if ( keep < 0 ) {

		item.digits.clear ( );

		return;

	}

	uint8_t next = item.digits [ static_cast < size_t > ( keep ) ];
	bool rest = false;

	for ( int32_t i = keep + 1; i < count && !rest; i++ )
		rest = item.digits [ static_cast < size_t > ( i ) ] != 0;

	bool odd = keep > 0 && ( item.digits [ static_cast < size_t > ( keep - 1 ) ] & 1 );
	bool up = next > 5 || ( next == 5 && ( rest || odd ) );

	item.digits.resize ( static_cast < size_t > ( keep ) );

	if ( up ) {

		int32_t at = keep - 1;

		while ( at >= 0 && item.digits [ static_cast < size_t > ( at ) ] == 9 ) {

			item.digits [ static_cast < size_t > ( at ) ] = 0;
			at--;

		}

		if ( at < 0 ) {

			item.digits.clear ( );
			item.digits.push ( 1 );
			item.point++;

		} else
			item.digits [ static_cast < size_t > ( at ) ]++;

	}

	while ( !item.digits.empty ( ) && item.digits.back ( ) == 0 )
		item.digits.pop ( );

}

void python::render_fixed ( const decimal_digits& item, int32_t decimals, bool alternate, base::list < wchar_t >& out ) {

	int32_t count = item.digits.count ( );
	bool zero = count == 0;

	if ( zero || item.point <= 0 )
		out.push ( L'0' );
	else {

		for ( int32_t i = 0; i < item.point; i++ )
			out.push ( static_cast < wchar_t > ( L'0' + ( i < count ? item.digits [ static_cast < size_t > ( i ) ] : 0 ) ) );

	}

	if ( decimals > 0 || alternate )
		out.push ( L'.' );

	for ( int32_t j = 0; j < decimals; j++ ) {

		int32_t at = item.point + j;

		out.push ( static_cast < wchar_t > ( L'0' + ( !zero && at >= 0 && at < count ? item.digits [ static_cast < size_t > ( at ) ] : 0 ) ) );

	}

}

void python::render_exponent ( const decimal_digits& item, int32_t decimals, bool alternate, wchar_t letter, base::list < wchar_t >& out ) {

	int32_t count = item.digits.count ( );
	int32_t exponent = count ? item.point - 1 : 0;

	out.push ( static_cast < wchar_t > ( L'0' + ( count ? item.digits [ 0 ] : 0 ) ) );

	if ( decimals > 0 || alternate )
		out.push ( L'.' );

	for ( int32_t j = 1; j <= decimals; j++ )
		out.push ( static_cast < wchar_t > ( L'0' + ( j < count ? item.digits [ static_cast < size_t > ( j ) ] : 0 ) ) );

	out.push ( letter );
	out.push ( exponent < 0 ? L'-' : L'+' );

	int32_t magnitude = exponent < 0 ? -exponent : exponent;

	if ( magnitude >= 100 )
		out.push ( static_cast < wchar_t > ( L'0' + magnitude / 100 ) );

	out.push ( static_cast < wchar_t > ( L'0' + magnitude / 10 % 10 ) );
	out.push ( static_cast < wchar_t > ( L'0' + magnitude % 10 ) );

}

void python::float_repr ( double number, base::list < wchar_t >& out ) {

	if ( float_nan ( number ) ) {

		for ( const wchar_t* at = L"nan"; *at; at++ )
			out.push ( *at );

		return;

	}

	if ( float_negative ( number ) ) {

		out.push ( L'-' );
		number = -number;

	}

	if ( !float_finite ( number ) ) {

		for ( const wchar_t* at = L"inf"; *at; at++ )
			out.push ( *at );

		return;

	}

	if ( number == 0.0 ) {

		out.push ( L'0' );
		out.push ( L'.' );
		out.push ( L'0' );

		return;

	}

	decimal_digits item;

	shortest_digits ( number, item );

	int32_t exponent = item.point - 1;
	int32_t count = item.digits.count ( );

	if ( exponent >= -4 && exponent < 16 ) {

		int32_t decimals = count - item.point;

		if ( decimals < 1 )
			decimals = 1;

		render_fixed ( item, decimals, false, out );

		return;

	}

	render_exponent ( item, count - 1, false, L'e', out );

}

void python::float_format ( double magnitude, wchar_t type, int32_t precision, bool alternate, base::list < wchar_t >& out ) {

	if ( float_nan ( magnitude ) || !float_finite ( magnitude ) ) {

		bool upper = type == L'F' || type == L'E' || type == L'G';
		const wchar_t* word = float_nan ( magnitude ) ? ( upper ? L"NAN" : L"nan" ) : ( upper ? L"INF" : L"inf" );

		for ( const wchar_t* at = word; *at; at++ )
			out.push ( *at );

		return;

	}

	if ( type == L'r' ) {

		float_repr ( magnitude, out );

		return;

	}

	decimal_digits item;

	if ( type == L'%' )
		magnitude *= 100.0;

	exact_digits ( magnitude, item );

	if ( precision < 0 )
		precision = 6;

	if ( type == L'f' || type == L'F' || type == L'%' ) {

		round_digits ( item, item.point + precision );
		render_fixed ( item, precision, alternate, out );

		if ( type == L'%' )
			out.push ( L'%' );

		return;

	}

	if ( type == L'e' || type == L'E' ) {

		round_digits ( item, precision + 1 );
		render_exponent ( item, precision, alternate, type, out );

		return;

	}

	bool general = type == L'g' || type == L'G';
	int32_t significant = precision == 0 ? 1 : precision;

	round_digits ( item, significant );

	int32_t exponent = item.digits.empty ( ) ? 0 : item.point - 1;
	int32_t start = out.count ( );

	if ( exponent >= -4 && exponent < significant )
		render_fixed ( item, significant - 1 - exponent, alternate, out );
	else
		render_exponent ( item, significant - 1, alternate, type == L'G' ? L'E' : L'e', out );

	if ( alternate )
		return;

	int32_t mark = -1;

	for ( int32_t i = start; i < out.count ( ); i++ ) {

		if ( out [ static_cast < size_t > ( i ) ] == L'e' || out [ static_cast < size_t > ( i ) ] == L'E' )
			mark = i;

	}

	base::list < wchar_t > tail;
	int32_t end = mark >= 0 ? mark : out.count ( );

	for ( int32_t i = end; i < out.count ( ); i++ )
		tail.push ( out [ static_cast < size_t > ( i ) ] );

	out.resize ( static_cast < size_t > ( end ) );

	bool dotted = false;

	for ( int32_t i = start; i < out.count ( ); i++ )
		dotted = dotted || out [ static_cast < size_t > ( i ) ] == L'.';

	if ( dotted ) {

		while ( out.back ( ) == L'0' )
			out.pop ( );

		if ( out.back ( ) == L'.' )
			out.pop ( );

	}

	if ( !general && mark < 0 ) {

		bool has_dot = false;

		for ( int32_t i = start; i < out.count ( ); i++ )
			has_dot = has_dot || out [ static_cast < size_t > ( i ) ] == L'.';

		if ( !has_dot ) {

			out.push ( L'.' );
			out.push ( L'0' );

		}

	}

	for ( wchar_t c : tail )
		out.push ( c );

}

bool python::float_parse ( const wchar_t* text, int32_t length, double& out ) {

	int32_t at = 0;
	bool negative = false;

	if ( at < length && ( text [ at ] == L'+' || text [ at ] == L'-' ) ) {

		negative = text [ at ] == L'-';
		at++;

	}

	auto matches = [ & ] ( const wchar_t* word ) {

		int32_t k = 0;

		for ( ; word [ k ]; k++ ) {

			if ( at + k >= length )
				return false;

			wchar_t c = text [ at + k ];

			if ( c >= L'A' && c <= L'Z' )
				c = static_cast < wchar_t > ( c + 32 );

			if ( c != word [ k ] )
				return false;

		}

		return at + k == length;

	};

	if ( matches ( L"inf" ) || matches ( L"infinity" ) ) {

		out = negative ? -__builtin_huge_val ( ) : __builtin_huge_val ( );

		return true;

	}

	if ( matches ( L"nan" ) ) {

		out = __builtin_nan ( "" );

		return true;

	}

	big number;
	int32_t digits = 0;
	int32_t fraction = 0;
	int32_t significant = 0;
	bool dot = false;

	for ( ; at < length; at++ ) {

		wchar_t c = text [ at ];

		if ( c == L'_' )
			continue;

		if ( c == L'.' && !dot ) {

			dot = true;

			continue;

		}

		if ( c < L'0' || c > L'9' )
			break;

		digits++;

		if ( dot )
			fraction++;

		if ( significant || c != L'0' )
			significant++;

		big_multiply_small ( number, 10, static_cast < uint32_t > ( c - L'0' ) );

	}

	if ( !digits )
		return false;

	int64_t exponent = 0;

	if ( at < length && ( text [ at ] == L'e' || text [ at ] == L'E' ) ) {

		at++;

		bool minus = false;

		if ( at < length && ( text [ at ] == L'+' || text [ at ] == L'-' ) ) {

			minus = text [ at ] == L'-';
			at++;

		}

		int32_t exponent_digits = 0;

		for ( ; at < length && ( ( text [ at ] >= L'0' && text [ at ] <= L'9' ) || text [ at ] == L'_' ); at++ ) {

			if ( text [ at ] == L'_' )
				continue;

			if ( exponent < 100000 )
				exponent = exponent * 10 + ( text [ at ] - L'0' );

			exponent_digits++;

		}

		if ( !exponent_digits )
			return false;

		if ( minus )
			exponent = -exponent;

	}

	if ( at != length )
		return false;

	if ( big_zero ( number ) ) {

		out = signed_zero ( negative );

		return true;

	}

	int64_t scale = exponent - fraction;

	if ( significant + scale > 330 ) {

		out = negative ? -__builtin_huge_val ( ) : __builtin_huge_val ( );

		return true;

	}

	if ( significant + scale < -345 ) {

		out = signed_zero ( negative );

		return true;

	}

	big power;

	if ( scale >= 0 ) {

		big_power_of_ten ( power, static_cast < int32_t > ( scale ) );
		big_multiply ( number, number, power );
		out = compose_double ( number, 0, false, negative );

		return true;

	}

	big_power_of_ten ( power, static_cast < int32_t > ( -scale ) );

	int64_t shift = big_bit_length ( power ) - big_bit_length ( number ) + 66;

	if ( shift < 0 )
		shift = 0;

	big quotient;
	big remainder;

	big_shift_left ( number, number, shift );
	big_divide_magnitude ( quotient, remainder, number, power );
	big_trim ( quotient );
	big_trim ( remainder );
	out = compose_double ( quotient, -shift, !big_zero ( remainder ), negative );

	return true;

}

double python::float_fmod ( double a, double b ) {

	uint64_t x = __builtin_bit_cast ( uint64_t, a );
	uint64_t y = __builtin_bit_cast ( uint64_t, b );
	int32_t ex = static_cast < int32_t > ( ( x >> 52 ) & 0x7FF );
	int32_t ey = static_cast < int32_t > ( ( y >> 52 ) & 0x7FF );
	uint64_t sign = x >> 63;
	uint64_t i = 0;

	if ( ( y << 1 ) == 0 || float_nan ( b ) || ex == 0x7FF )
		return __builtin_nan ( "" );

	if ( ( x << 1 ) <= ( y << 1 ) ) {

		if ( ( x << 1 ) == ( y << 1 ) )
			return signed_zero ( sign != 0 );

		return a;

	}

	if ( !ex ) {

		for ( i = x << 12; ( i >> 63 ) == 0; ex--, i <<= 1 );

		x <<= -ex + 1;

	} else {

		x &= ~0ull >> 12;
		x |= 1ull << 52;

	}

	if ( !ey ) {

		for ( i = y << 12; ( i >> 63 ) == 0; ey--, i <<= 1 );

		y <<= -ey + 1;

	} else {

		y &= ~0ull >> 12;
		y |= 1ull << 52;

	}

	for ( ; ex > ey; ex-- ) {

		i = x - y;

		if ( ( i >> 63 ) == 0 ) {

			if ( i == 0 )
				return signed_zero ( sign != 0 );

			x = i;

		}

		x <<= 1;

	}

	i = x - y;

	if ( ( i >> 63 ) == 0 ) {

		if ( i == 0 )
			return signed_zero ( sign != 0 );

		x = i;

	}

	for ( ; ( x >> 52 ) == 0; x <<= 1, ex-- );

	if ( ex > 0 ) {

		x -= 1ull << 52;
		x |= static_cast < uint64_t > ( ex ) << 52;

	} else
		x >>= -ex + 1;

	x |= sign << 63;

	return __builtin_bit_cast ( double, x );

}

double python::float_sqrt ( double number ) {

	return __builtin_elementwise_sqrt ( number );

}

double python::float_floor ( double number ) {

	return floor ( number );

}

double python::float_ceil ( double number ) {

	return -floor ( -number );

}

double python::float_trunc ( double number ) {

	return number < 0.0 ? -floor ( -number ) : floor ( number );

}

double python::float_round ( double number, int32_t digits ) {

	if ( !float_finite ( number ) || number == 0.0 )
		return number;

	bool negative = float_negative ( number );
	decimal_digits item;
	base::list < wchar_t > text;
	double result = 0.0;

	exact_digits ( negative ? -number : number, item );
	round_digits ( item, item.point + digits );

	if ( item.digits.empty ( ) )
		return signed_zero ( negative );

	for ( uint8_t d : item.digits )
		text.push ( static_cast < wchar_t > ( L'0' + d ) );

	text.push ( L'e' );

	int32_t exponent = item.point - item.digits.count ( );

	if ( exponent < 0 ) {

		text.push ( L'-' );
		exponent = -exponent;

	}

	wchar_t reverse [ 16 ];
	int32_t n = 0;

	do {

		reverse [ n++ ] = static_cast < wchar_t > ( L'0' + exponent % 10 );
		exponent /= 10;

	} while ( exponent );

	while ( n )
		text.push ( reverse [ --n ] );

	float_parse ( text.data ( ), text.count ( ), result );

	return negative ? -result : result;

}

double python::float_exp ( double number ) {

	if ( float_nan ( number ) )
		return number;

	if ( number > 709.782712893384 )
		return __builtin_huge_val ( );

	if ( number < -745.1332191019412 )
		return 0.0;

	double scaled = number * 1.4426950408889634;
	double whole = floor ( scaled + 0.5 );
	double r = number - whole * 6.93147180369123816490e-01 - whole * 1.90821492927058770002e-10;
	double sum = 1.0;
	double term = 1.0;

	for ( int32_t i = 1; i < 30; i++ ) {

		term *= r / static_cast < double > ( i );
		sum += term;

	}

	return scale_two ( sum, static_cast < int64_t > ( whole ) );

}

double python::float_log ( double number ) {

	if ( float_nan ( number ) || number < 0.0 )
		return __builtin_nan ( "" );

	if ( number == 0.0 )
		return -__builtin_huge_val ( );

	if ( !float_finite ( number ) )
		return number;

	int64_t shift = 0;

	if ( number < 2.2250738585072014e-308 ) {

		number *= 18014398509481984.0;
		shift = -54;

	}

	uint64_t bits = __builtin_bit_cast ( uint64_t, number );
	int64_t exponent = static_cast < int64_t > ( ( bits >> 52 ) & 0x7FF ) - 1023 + shift;
	double mantissa = __builtin_bit_cast ( double, ( bits & 0xFFFFFFFFFFFFFull ) | 0x3FF0000000000000ull );

	if ( mantissa > 1.4142135623730951 ) {

		mantissa *= 0.5;
		exponent++;

	}

	double s = ( mantissa - 1.0 ) / ( mantissa + 1.0 );
	double square = s * s;
	double term = s;
	double sum = s;

	for ( int32_t i = 1; i < 40; i++ ) {

		term *= square;
		sum += term / static_cast < double > ( 2 * i + 1 );

	}

	return 2.0 * sum + static_cast < double > ( exponent ) * 6.93147180369123816490e-01 + static_cast < double > ( exponent ) * 1.90821492927058770002e-10;

}

double python::float_power ( double base_value, double exponent ) {

	if ( exponent == 0.0 )
		return 1.0;

	if ( float_finite ( exponent ) && float_trunc ( exponent ) == exponent && exponent > -1e9 && exponent < 1e9 ) {

		int64_t count = static_cast < int64_t > ( exponent < 0.0 ? -exponent : exponent );
		double result = 1.0;
		double square = base_value;

		while ( count ) {

			if ( count & 1 )
				result *= square;

			count >>= 1;

			if ( count )
				square *= square;

		}

		return exponent < 0.0 ? 1.0 / result : result;

	}

	if ( exponent == 0.5 && base_value >= 0.0 )
		return float_sqrt ( base_value );

	if ( base_value < 0.0 )
		return __builtin_nan ( "" );

	if ( base_value == 0.0 )
		return exponent < 0.0 ? __builtin_huge_val ( ) : 0.0;

	return float_exp ( exponent * float_log ( base_value ) );

}
