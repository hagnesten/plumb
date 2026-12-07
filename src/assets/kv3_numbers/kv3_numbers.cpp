#include "assets/kv3_numbers/kv3_numbers.h"

void assets::kv3_big_trim ( kv3_big& value ) {

	while ( value.count > 0 && value.words [ value.count - 1 ] == 0 )
		value.count--;

}

void assets::kv3_big_multiply ( kv3_big& value, uint32_t factor ) {

	uint64_t carry = 0;

	for ( int32_t i = 0; i < value.count; i++ ) {

		uint64_t product = static_cast < uint64_t > ( value.words [ i ] ) * factor + carry;

		value.words [ i ] = static_cast < uint32_t > ( product );
		carry = product >> 32;

	}

	if ( carry && value.count < kv3_big_words )
		value.words [ value.count++ ] = static_cast < uint32_t > ( carry );

}

void assets::kv3_big_shift ( kv3_big& value, int32_t bits ) {

	if ( bits <= 0 || value.count == 0 )
		return;

	int32_t whole = bits / 32;
	int32_t part = bits % 32;
	int32_t total = value.count + whole + 1;

	if ( total > kv3_big_words )
		total = kv3_big_words;

	for ( int32_t i = total - 1; i >= 0; i-- ) {

		int32_t from = i - whole;
		uint64_t high = from >= 0 && from < value.count ? value.words [ from ] : 0u;
		uint64_t low = from - 1 >= 0 && from - 1 < value.count ? value.words [ from - 1 ] : 0u;

		value.words [ i ] = part ? static_cast < uint32_t > ( ( high << part ) | ( low >> ( 32 - part ) ) ) : static_cast < uint32_t > ( high );

	}

	value.count = total;
	kv3_big_trim ( value );

}

int32_t assets::kv3_big_bits ( const kv3_big& value ) {

	if ( value.count == 0 )
		return 0;

	uint32_t top = value.words [ value.count - 1 ];
	int32_t bits = ( value.count - 1 ) * 32;

	while ( top ) {

		bits++;
		top >>= 1;

	}

	return bits;

}

int32_t assets::kv3_big_compare ( const kv3_big& a, const kv3_big& b ) {

	if ( a.count != b.count )
		return a.count < b.count ? -1 : 1;

	for ( int32_t i = a.count - 1; i >= 0; i-- )
		if ( a.words [ i ] != b.words [ i ] )
			return a.words [ i ] < b.words [ i ] ? -1 : 1;

	return 0;

}

void assets::kv3_big_subtract ( kv3_big& a, const kv3_big& b ) {

	int64_t borrow = 0;

	for ( int32_t i = 0; i < a.count; i++ ) {

		int64_t difference = static_cast < int64_t > ( a.words [ i ] ) - ( i < b.count ? static_cast < int64_t > ( b.words [ i ] ) : 0 ) - borrow;

		borrow = difference < 0 ? 1 : 0;
		a.words [ i ] = static_cast < uint32_t > ( difference + ( borrow ? 0x100000000ll : 0 ) );

	}

	kv3_big_trim ( a );

}

double assets::kv3_exact_decimal ( uint64_t mantissa, int32_t scale ) {

	if ( mantissa == 0 )
		return 0.0;

	if ( scale > 300 || scale < -340 )
		return scale > 0 ? 1e308 : 0.0;

	kv3_big top;
	kv3_big bottom;

	top.words [ 0 ] = static_cast < uint32_t > ( mantissa );
	top.words [ 1 ] = static_cast < uint32_t > ( mantissa >> 32 );
	top.count = 2;
	kv3_big_trim ( top );
	bottom.words [ 0 ] = 1;
	bottom.count = 1;

	for ( int32_t i = 0; i < ( scale < 0 ? -scale : scale ); i++ )
		kv3_big_multiply ( scale < 0 ? bottom : top, 10 );

	int32_t shift = 55 - ( kv3_big_bits ( top ) - kv3_big_bits ( bottom ) );

	if ( shift > 0 )
		kv3_big_shift ( top, shift );
	else
		kv3_big_shift ( bottom, -shift );

	uint64_t quotient = 0;

	for ( int32_t bit = 57; bit >= 0; bit-- ) {

		kv3_big step = bottom;

		kv3_big_shift ( step, bit );

		if ( kv3_big_compare ( top, step ) >= 0 ) {

			kv3_big_subtract ( top, step );
			quotient |= 1ull << bit;

		}

	}

	bool sticky = top.count > 0;
	int32_t length = 0;

	for ( uint64_t probe = quotient; probe; probe >>= 1 )
		length++;

	int32_t drop = length - 53;
	uint64_t kept = drop > 0 ? quotient >> drop : quotient << -drop;

	if ( drop > 0 ) {

		uint64_t rest = quotient & ( ( 1ull << drop ) - 1 );
		uint64_t half = 1ull << ( drop - 1 );

		if ( rest > half || ( rest == half && ( sticky || ( kept & 1 ) ) ) )
			kept++;

		if ( kept == ( 1ull << 53 ) ) {

			kept >>= 1;
			drop++;

		}

	}

	int32_t exponent = drop - shift + 52 + 1023;

	if ( exponent <= 0 || exponent >= 2047 )
		return static_cast < double > ( mantissa ) * kv3_power_of_ten ( scale );

	uint64_t bits = ( static_cast < uint64_t > ( exponent ) << 52 ) | ( kept & ( ( 1ull << 52 ) - 1 ) );
	double result = 0.0;

	for ( int32_t i = 0; i < 8; i++ )
		reinterpret_cast < uint8_t* > ( &result ) [ i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

	return result;

}

double assets::kv3_power_of_ten ( int32_t exponent ) {

	double result = 1.0;
	double step = 10.0;
	int32_t left = exponent < 0 ? -exponent : exponent;

	while ( left ) {

		if ( left & 1 )
			result *= step;

		step *= step;
		left >>= 1;

	}

	return exponent < 0 ? 1.0 / result : result;

}

bool assets::kv3_parse_real ( const wchar_t* text, int32_t length, double& out ) {

	int32_t at = 0;
	bool negative = false;
	uint64_t mantissa = 0;
	int32_t digits = 0;
	int32_t scale = 0;
	bool any = false;

	if ( at < length && ( text [ at ] == L'-' || text [ at ] == L'+' ) )
		negative = text [ at++ ] == L'-';

	while ( at < length && text [ at ] >= L'0' && text [ at ] <= L'9' ) {

		if ( digits < 19 ) {

			mantissa = mantissa * 10u + static_cast < uint64_t > ( text [ at ] - L'0' );
			digits += mantissa ? 1 : 0;

		} else
			scale++;

		any = true;
		at++;

	}

	if ( at < length && text [ at ] == L'.' ) {

		at++;

		while ( at < length && text [ at ] >= L'0' && text [ at ] <= L'9' ) {

			if ( digits < 19 ) {

				mantissa = mantissa * 10u + static_cast < uint64_t > ( text [ at ] - L'0' );
				digits += mantissa ? 1 : 0;
				scale--;

			}

			any = true;
			at++;

		}

	}

	if ( !any )
		return false;

	if ( at < length && ( text [ at ] == L'e' || text [ at ] == L'E' ) ) {

		at++;

		bool down = false;
		int32_t power = 0;

		if ( at < length && ( text [ at ] == L'-' || text [ at ] == L'+' ) )
			down = text [ at++ ] == L'-';

		while ( at < length && text [ at ] >= L'0' && text [ at ] <= L'9' && power < 10000 )
			power = power * 10 + ( text [ at++ ] - L'0' );

		scale += down ? -power : power;

	}

	if ( at != length )
		return false;

	double value = static_cast < double > ( mantissa );

	if ( mantissa > ( 1ull << 53 ) || scale < -22 || scale > 22 )
		value = kv3_exact_decimal ( mantissa, scale );
	else if ( scale < 0 )
		value /= kv3_power_of_ten ( -scale );
	else if ( scale > 0 )
		value *= kv3_power_of_ten ( scale );

	out = negative ? -value : value;

	return true;

}

void assets::kv3_real_text ( double value, bool single, base::writer& out ) {

	if ( value != value ) {

		out.add ( L"0.0" );

		return;

	}

	if ( value == 0.0 ) {

		out.add ( L"0.0" );

		return;

	}

	double magnitude = value < 0.0 ? -value : value;
	int32_t exponent = 0;

	while ( magnitude >= kv3_power_of_ten ( exponent + 1 ) && exponent < 308 )
		exponent++;

	while ( magnitude < kv3_power_of_ten ( exponent ) && exponent > -320 )
		exponent--;

	wchar_t best [ 64 ] = { };
	int32_t best_length = 0;

	auto build = [ & ] ( uint64_t digits_value, int32_t count, int32_t point, wchar_t* text ) {

		wchar_t digit_text [ 24 ];
		int32_t length = 0;
		int32_t at = 0;

		for ( int32_t i = count - 1; i >= 0; i-- ) {

			digit_text [ i ] = static_cast < wchar_t > ( L'0' + digits_value % 10u );
			digits_value /= 10u;

		}

		while ( count > 1 && digit_text [ count - 1 ] == L'0' && count > point )
			count--;

		if ( value < 0.0 )
			text [ length++ ] = L'-';

		bool scientific = point > 17 || point < -6;

		if ( scientific ) {

			text [ length++ ] = digit_text [ 0 ];
			text [ length++ ] = L'.';

			if ( count > 1 )
				for ( int32_t i = 1; i < count; i++ )
					text [ length++ ] = digit_text [ i ];
			else
				text [ length++ ] = L'0';

			text [ length++ ] = L'e';

			int32_t power = point - 1;

			if ( power < 0 ) {

				text [ length++ ] = L'-';
				power = -power;

			}

			wchar_t power_text [ 8 ];
			int32_t power_length = 0;

			do {

				power_text [ power_length++ ] = static_cast < wchar_t > ( L'0' + power % 10 );
				power /= 10;

			} while ( power );

			while ( power_length )
				text [ length++ ] = power_text [ --power_length ];

		} else if ( point <= 0 ) {

			text [ length++ ] = L'0';
			text [ length++ ] = L'.';

			for ( int32_t i = 0; i < -point; i++ )
				text [ length++ ] = L'0';

			for ( int32_t i = 0; i < count; i++ )
				text [ length++ ] = digit_text [ i ];

		} else {

			for ( int32_t i = 0; i < point; i++ )
				text [ length++ ] = i < count ? digit_text [ i ] : L'0';

			text [ length++ ] = L'.';

			if ( count > point )
				for ( int32_t i = point; i < count; i++ )
					text [ length++ ] = digit_text [ i ];
			else
				text [ length++ ] = L'0';

		}

		text [ length ] = 0;

		return length;

	};

	for ( int32_t count = 1; count <= 17 && !best_length; count++ ) {

		int32_t shift = exponent - count + 1;
		double scaled = shift < 0 ? magnitude * kv3_power_of_ten ( -shift ) : magnitude / kv3_power_of_ten ( shift );
		uint64_t rounded = static_cast < uint64_t > ( scaled + 0.5 );

		for ( int32_t step = 0; step < 5 && !best_length; step++ ) {

			int32_t nudge = ( step + 1 ) / 2 * ( step % 2 ? -1 : 1 );
			uint64_t candidate = static_cast < uint64_t > ( static_cast < int64_t > ( rounded ) + nudge );
			int32_t point = exponent + 1;
			int32_t width = count;

			if ( candidate >= static_cast < uint64_t > ( kv3_power_of_ten ( count ) ) ) {

				width = count + 1;
				point = exponent + 2;

			}

			wchar_t text [ 64 ];
			int32_t length = build ( candidate, width, point, text );
			double parsed = 0.0;

			if ( !kv3_parse_real ( text, length, parsed ) )
				continue;

			bool same = single ? static_cast < float > ( parsed ) == static_cast < float > ( value ) : parsed == value;

			if ( same ) {

				for ( int32_t i = 0; i <= length; i++ )
					best [ i ] = text [ i ];

				best_length = length;

			}

		}

	}

	if ( !best_length ) {

		double scaled = magnitude / kv3_power_of_ten ( exponent - 16 );

		best_length = build ( static_cast < uint64_t > ( scaled + 0.5 ), 17, exponent + 1, best );

	}

	out.add ( best );

}

double assets::kv3_float_canonical ( double value ) {

	base::writer text;
	double parsed = value;

	kv3_real_text ( value, true, text );

	if ( !kv3_parse_real ( text.text ( ), text.size ( ), parsed ) || static_cast < float > ( parsed ) != static_cast < float > ( value ) )
		return value;

	return parsed;

}