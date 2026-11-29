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

	int32_t binary = static_cast < int32_t > ( bits >> 52 ) - 1023;
	int32_t exponent = static_cast < int32_t > ( static_cast < double > ( binary ) * 0.30102999566398120 );

	for ( int32_t guard = 0; guard < 4; guard++ ) {

		double probe = reals_scale ( magnitude, -exponent );

		if ( probe >= 10.0 )
			exponent++;
		else if ( probe < 1.0 )
			exponent--;
		else
			break;

	}

	int32_t limit = single ? 9 : 17;
	int32_t digits = 1;
	uint64_t mantissa = 0;

	for ( digits = 1; digits <= limit; digits++ ) {

		double scaled = reals_scale ( magnitude, digits - 1 - exponent );
		uint64_t whole = static_cast < uint64_t > ( scaled + 0.5 );
		double back = reals_scale ( static_cast < double > ( whole ), exponent - digits + 1 );

		mantissa = whole;

		if ( single ? static_cast < float > ( back ) == static_cast < float > ( magnitude ) : back == magnitude )
			break;

	}

	if ( digits > limit )
		digits = limit;

	if ( mantissa >= reals_whole_power ( digits ) ) {

		mantissa /= 10;
		exponent++;

	}

	wchar_t figures [ 24 ];

	for ( int32_t i = digits - 1; i >= 0; i-- ) {

		figures [ i ] = static_cast < wchar_t > ( L'0' + mantissa % 10 );
		mantissa /= 10;

	}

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
