#include "base/reals/reals.h"

const double base::reals_powers [ 23 ] = { 1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22 };

double base::reals_scale ( double value, int32_t exponent ) {

	while ( exponent > 22 ) {

		value *= 1e22;
		exponent -= 22;

	}

	while ( exponent < -22 ) {

		value /= 1e22;
		exponent += 22;

	}

	return exponent >= 0 ? value * reals_powers [ exponent ] : value / reals_powers [ -exponent ];

}

uint64_t base::reals_whole_power ( int32_t exponent ) {

	uint64_t result = 1;

	for ( int32_t i = 0; i < exponent; i++ )
		result *= 10;

	return result;

}

void base::big_set ( reals_big& out, uint64_t value ) {

	out = reals_big ( );
	out.words [ 0 ] = static_cast < uint32_t > ( value );
	out.words [ 1 ] = static_cast < uint32_t > ( value >> 32 );
	out.used = out.words [ 1 ] ? 2 : ( out.words [ 0 ] ? 1 : 0 );

}

void base::big_shift ( reals_big& value, int32_t bits ) {

	int32_t whole = bits / 32;
	int32_t part = bits % 32;

	if ( !value.used || bits <= 0 )
		return;

	for ( int32_t i = value.used - 1 + whole + 1; i >= 0; i-- ) {

		if ( i >= 48 )
			continue;

		int32_t from = i - whole;
		uint64_t high = from >= 0 && from < value.used ? value.words [ from ] : 0;
		uint64_t low = from - 1 >= 0 && from - 1 < value.used ? value.words [ from - 1 ] : 0;

		value.words [ i ] = part ? static_cast < uint32_t > ( ( high << part ) | ( low >> ( 32 - part ) ) ) : static_cast < uint32_t > ( high );

	}

	value.used = value.used + whole + 1 < 48 ? value.used + whole + 1 : 48;

	while ( value.used > 0 && !value.words [ value.used - 1 ] )
		value.used--;

}

void base::big_multiply ( reals_big& value, uint32_t factor ) {

	uint64_t carry = 0;

	for ( int32_t i = 0; i < value.used; i++ ) {

		uint64_t product = static_cast < uint64_t > ( value.words [ i ] ) * factor + carry;

		value.words [ i ] = static_cast < uint32_t > ( product );
		carry = product >> 32;

	}

	if ( carry && value.used < 48 )
		value.words [ value.used++ ] = static_cast < uint32_t > ( carry );

}

void base::big_add ( reals_big& out, const reals_big& a, const reals_big& b ) {

	int32_t count = a.used > b.used ? a.used : b.used;
	uint64_t carry = 0;
	reals_big made;

	for ( int32_t i = 0; i < count; i++ ) {

		uint64_t sum = static_cast < uint64_t > ( i < a.used ? a.words [ i ] : 0 ) + ( i < b.used ? b.words [ i ] : 0 ) + carry;

		made.words [ i ] = static_cast < uint32_t > ( sum );
		carry = sum >> 32;

	}

	made.used = count;

	if ( carry && count < 48 )
		made.words [ made.used++ ] = static_cast < uint32_t > ( carry );

	out = made;

}

void base::big_subtract ( reals_big& value, const reals_big& other ) {

	int64_t borrow = 0;

	for ( int32_t i = 0; i < value.used; i++ ) {

		int64_t difference = static_cast < int64_t > ( value.words [ i ] ) - ( i < other.used ? other.words [ i ] : 0 ) - borrow;

		borrow = difference < 0 ? 1 : 0;
		value.words [ i ] = static_cast < uint32_t > ( difference + ( borrow << 32 ) );

	}

	while ( value.used > 0 && !value.words [ value.used - 1 ] )
		value.used--;

}

int32_t base::big_compare ( const reals_big& a, const reals_big& b ) {

	if ( a.used != b.used )
		return a.used < b.used ? -1 : 1;

	for ( int32_t i = a.used - 1; i >= 0; i-- ) {

		if ( a.words [ i ] != b.words [ i ] )
			return a.words [ i ] < b.words [ i ] ? -1 : 1;

	}

	return 0;

}

int32_t base::reals_shortest ( double value, bool single, wchar_t* figures, int32_t& exponent ) {

	uint64_t mantissa = 0;
	int32_t power = 0;
	int32_t precision = single ? 24 : 53;
	int32_t lowest = single ? -149 : -1074;

	if ( single ) {

		uint32_t bits = __builtin_bit_cast ( uint32_t, static_cast < float > ( value ) ) & 0x7FFFFFFFu;
		uint32_t field = bits >> 23;

		mantissa = bits & 0x7FFFFF;
		power = field ? static_cast < int32_t > ( field ) - 150 : -149;

		if ( field )
			mantissa |= 0x800000;

	} else {

		uint64_t bits = __builtin_bit_cast ( uint64_t, value ) & 0x7FFFFFFFFFFFFFFFull;
		uint64_t field = bits >> 52;

		mantissa = bits & 0xFFFFFFFFFFFFFull;
		power = field ? static_cast < int32_t > ( field ) - 1075 : -1074;

		if ( field )
			mantissa |= 1ull << 52;

	}

	if ( !mantissa ) {

		figures [ 0 ] = L'0';
		exponent = 0;

		return 1;

	}

	bool even = ( mantissa & 1 ) == 0;
	bool boundary = mantissa == ( 1ull << ( precision - 1 ) ) && power > lowest;
	reals_big r;
	reals_big s;
	reals_big plus;
	reals_big minus;

	big_set ( r, mantissa );

	if ( power >= 0 ) {

		big_set ( plus, 1 );
		big_shift ( plus, power );
		big_set ( minus, 1 );
		big_shift ( minus, power );
		big_shift ( r, power + ( boundary ? 2 : 1 ) );
		big_set ( s, boundary ? 4 : 2 );

		if ( boundary )
			big_shift ( plus, 1 );

	} else {

		big_shift ( r, boundary ? 2 : 1 );
		big_set ( s, 1 );
		big_shift ( s, -power + ( boundary ? 2 : 1 ) );
		big_set ( plus, boundary ? 2 : 1 );
		big_set ( minus, 1 );

	}

	int32_t length = 0;

	for ( uint64_t probe = mantissa; probe; probe >>= 1 )
		length++;

	int32_t k = static_cast < int32_t > ( static_cast < double > ( power + length - 1 ) * 0.30102999566398114 );

	if ( k >= 0 ) {

		for ( int32_t i = 0; i < k; i++ )
			big_multiply ( s, 10 );

	} else {

		for ( int32_t i = 0; i < -k; i++ ) {

			big_multiply ( r, 10 );
			big_multiply ( plus, 10 );
			big_multiply ( minus, 10 );

		}

	}

	for ( int32_t guard = 0; guard < 8; guard++ ) {

		reals_big high;

		big_add ( high, r, plus );

		int32_t test = big_compare ( high, s );

		if ( even ? test >= 0 : test > 0 ) {

			big_multiply ( s, 10 );
			k++;

			continue;

		}

		reals_big scaled = high;

		big_multiply ( scaled, 10 );
		test = big_compare ( scaled, s );

		if ( even ? test < 0 : test <= 0 ) {

			big_multiply ( r, 10 );
			big_multiply ( plus, 10 );
			big_multiply ( minus, 10 );
			k--;

			continue;

		}

		break;

	}

	int32_t count = 0;

	for ( int32_t guard = 0; guard < 40; guard++ ) {

		big_multiply ( r, 10 );
		big_multiply ( plus, 10 );
		big_multiply ( minus, 10 );

		int32_t digit = 0;

		while ( big_compare ( r, s ) >= 0 && digit < 10 ) {

			big_subtract ( r, s );
			digit++;

		}

		reals_big high;

		big_add ( high, r, plus );

		int32_t low_test = big_compare ( r, minus );
		int32_t high_test = big_compare ( high, s );
		bool low = even ? low_test <= 0 : low_test < 0;
		bool up = even ? high_test >= 0 : high_test > 0;

		if ( !low && !up ) {

			figures [ count++ ] = static_cast < wchar_t > ( L'0' + digit );

			continue;

		}

		if ( low && up ) {

			reals_big twice = r;

			big_shift ( twice, 1 );

			int32_t half = big_compare ( twice, s );

			if ( half > 0 || ( half == 0 && ( digit & 1 ) ) )
				digit++;

		} else if ( up )
			digit++;

		figures [ count++ ] = static_cast < wchar_t > ( L'0' + digit );

		break;

	}

	exponent = k - 1;

	return count;

}

int32_t base::real_text ( double value, bool single, wchar_t* out, int32_t room ) {

	int32_t length = 0;

	if ( room <= 0 )
		return 0;

	out [ 0 ] = 0;

	auto put = [ & ] ( wchar_t c ) {

		if ( length < room - 1 )
			out [ length++ ] = c;

		out [ length ] = 0;

	};

	auto put_text = [ & ] ( const wchar_t* text ) {

		while ( *text )
			put ( *text++ );

	};

	uint64_t raw = __builtin_bit_cast ( uint64_t, value );
	uint64_t bits = raw & 0x7FFFFFFFFFFFFFFFull;
	bool negative = ( raw >> 63 ) != 0;

	if ( ( bits >> 52 ) == 0x7FF && ( bits & 0xFFFFFFFFFFFFFull ) ) {

		put_text ( L"NaN" );

		return length;

	}

	double magnitude = __builtin_bit_cast ( double, bits );

	if ( negative )
		put ( L'-' );

	if ( ( bits >> 52 ) == 0x7FF ) {

		put_text ( L"Infinity" );

		return length;

	}

	if ( !bits ) {

		put_text ( L"0.0" );

		return length;

	}

	wchar_t figures [ 48 ];
	int32_t exponent = 0;
	int32_t digits = reals_shortest ( magnitude, single, figures, exponent );

	while ( digits > 1 && figures [ digits - 1 ] == L'0' )
		digits--;

	if ( exponent >= -3 && exponent < 7 ) {

		if ( exponent < 0 ) {

			put_text ( L"0." );

			for ( int32_t i = 0; i < -exponent - 1; i++ )
				put ( L'0' );

			for ( int32_t i = 0; i < digits; i++ )
				put ( figures [ i ] );

			return length;

		}

		for ( int32_t i = 0; i <= exponent; i++ )
			put ( i < digits ? figures [ i ] : L'0' );

		put ( L'.' );

		if ( digits <= exponent + 1 )
			put ( L'0' );
		else {

			for ( int32_t i = exponent + 1; i < digits; i++ )
				put ( figures [ i ] );

		}

		return length;

	}

	put ( figures [ 0 ] );
	put ( L'.' );

	if ( digits == 1 )
		put ( L'0' );

	for ( int32_t i = 1; i < digits; i++ )
		put ( figures [ i ] );

	put ( L'E' );

	if ( exponent < 0 ) {

		put ( L'-' );
		exponent = -exponent;

	}

	wchar_t number [ 8 ];
	int32_t count = 0;

	do {

		number [ count++ ] = static_cast < wchar_t > ( L'0' + exponent % 10 );
		exponent /= 10;

	} while ( exponent && count < 8 );

	while ( count )
		put ( number [ --count ] );

	return length;

}
