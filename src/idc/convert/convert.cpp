#include "idc/convert/convert.h"
#include "base/reals/reals.h"

int64_t idc::parse_long ( const wchar_t* chars, int32_t length, int32_t radix ) {

	int32_t at = 0;

	while ( at < length && ( chars [ at ] == L' ' || chars [ at ] == L'\t' || chars [ at ] == L'\n' || chars [ at ] == L'\r' ) )
		at++;

	bool negative = false;

	if ( at < length && ( chars [ at ] == L'-' || chars [ at ] == L'+' ) )
		negative = chars [ at++ ] == L'-';

	if ( radix == 0 ) {

		radix = 10;

		if ( at + 1 < length && chars [ at ] == L'0' && ( chars [ at + 1 ] == L'x' || chars [ at + 1 ] == L'X' ) ) {

			radix = 16;
			at += 2;

		} else if ( at + 1 < length && chars [ at ] == L'0' && ( chars [ at + 1 ] == L'b' || chars [ at + 1 ] == L'B' ) ) {

			radix = 2;
			at += 2;

		} else if ( at + 1 < length && chars [ at ] == L'0' && chars [ at + 1 ] >= L'0' && chars [ at + 1 ] <= L'7' )
			radix = 8;

	} else if ( radix == 16 && at + 1 < length && chars [ at ] == L'0' && ( chars [ at + 1 ] == L'x' || chars [ at + 1 ] == L'X' ) )
		at += 2;

	uint64_t number = 0;

	for ( ; at < length; at++ ) {

		wchar_t c = chars [ at ];
		int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'z' ? c - L'a' + 10 : ( c >= L'A' && c <= L'Z' ? c - L'A' + 10 : 99 ) );

		if ( digit >= radix )
			break;

		number = number * static_cast < uint64_t > ( radix ) + static_cast < uint64_t > ( digit );

	}

	return negative ? -static_cast < int64_t > ( number ) : static_cast < int64_t > ( number );

}

double idc::parse_real ( const wchar_t* chars, int32_t length ) {

	int32_t at = 0;

	while ( at < length && chars [ at ] == L' ' )
		at++;

	bool negative = false;

	if ( at < length && ( chars [ at ] == L'-' || chars [ at ] == L'+' ) )
		negative = chars [ at++ ] == L'-';

	double number = 0.0;

	while ( at < length && chars [ at ] >= L'0' && chars [ at ] <= L'9' )
		number = number * 10.0 + static_cast < double > ( chars [ at++ ] - L'0' );

	if ( at < length && chars [ at ] == L'.' ) {

		double scale = 0.1;

		at++;

		while ( at < length && chars [ at ] >= L'0' && chars [ at ] <= L'9' ) {

			number += static_cast < double > ( chars [ at++ ] - L'0' ) * scale;
			scale *= 0.1;

		}

	}

	if ( at < length && ( chars [ at ] == L'e' || chars [ at ] == L'E' ) ) {

		at++;

		bool down = false;

		if ( at < length && ( chars [ at ] == L'-' || chars [ at ] == L'+' ) )
			down = chars [ at++ ] == L'-';

		int32_t power = 0;

		while ( at < length && chars [ at ] >= L'0' && chars [ at ] <= L'9' && power < 400 )
			power = power * 10 + ( chars [ at++ ] - L'0' );

		number = base::reals_scale ( number, down ? -power : power );

	}

	return negative ? -number : number;

}

int64_t idc::to_long ( const value& item ) {

	switch ( item.type ) {

		case kind::LONG:
		case kind::FUNCTION:
			return item.number;

		case kind::REAL:
			return item.real >= 9.2233720368547758e18 || item.real <= -9.2233720368547758e18 ? static_cast < int64_t > ( 0x8000000000000000ull ) : static_cast < int64_t > ( item.real );

		case kind::TEXT:
			return parse_long ( item.chars ( ), item.length ( ), 0 );

		default:
			return 0;

	}

}

double idc::to_real ( const value& item ) {

	switch ( item.type ) {

		case kind::LONG:
			return static_cast < double > ( item.number );

		case kind::REAL:
			return item.real;

		case kind::TEXT:
			return parse_real ( item.chars ( ), item.length ( ) );

		default:
			return 0.0;

	}

}

bool idc::truthy ( const value& item ) {

	switch ( item.type ) {

		case kind::LONG:
			return item.number != 0;

		case kind::REAL:
			return item.real != 0.0;

		case kind::TEXT:
			return item.length ( ) > 0;

		case kind::OBJECT:
		case kind::FUNCTION:
			return true;

		default:
			return false;

	}

}

void idc::append ( base::list < wchar_t >& out, const wchar_t* chars, int32_t length ) {

	if ( length < 0 ) {

		for ( int32_t i = 0; chars && chars [ i ]; i++ )
			out.push ( chars [ i ] );

		return;

	}

	for ( int32_t i = 0; i < length; i++ )
		out.push ( chars [ i ] );

}

void idc::append_unsigned ( base::list < wchar_t >& out, uint64_t number, int32_t radix, bool upper ) {

	wchar_t digits [ 72 ];
	int32_t count = 0;

	do {

		uint32_t digit = static_cast < uint32_t > ( number % static_cast < uint64_t > ( radix ) );

		digits [ count++ ] = static_cast < wchar_t > ( digit < 10 ? L'0' + digit : ( upper ? L'A' : L'a' ) + digit - 10 );
		number /= static_cast < uint64_t > ( radix );

	} while ( number && count < 70 );

	while ( count )
		out.push ( digits [ --count ] );

}

void idc::append_signed ( base::list < wchar_t >& out, int64_t number ) {

	if ( number < 0 ) {

		out.push ( L'-' );
		append_unsigned ( out, 0 - static_cast < uint64_t > ( number ), 10, false );

		return;

	}

	append_unsigned ( out, static_cast < uint64_t > ( number ), 10, false );

}

void idc::append_real ( base::list < wchar_t >& out, double number ) {

	if ( number != number ) {

		append ( out, L"nan" );

		return;

	}

	if ( number < 0.0 ) {

		out.push ( L'-' );
		number = -number;

	}

	if ( number > 1.7976931348623157e308 ) {

		append ( out, L"inf" );

		return;

	}

	if ( number == 0.0 ) {

		append ( out, L"0.0" );

		return;

	}

	int32_t exponent = 0;
	double scaled = number;

	while ( scaled >= 10.0 && exponent < 400 ) {

		scaled /= 10.0;
		exponent++;

	}

	while ( scaled < 1.0 && exponent > -400 ) {

		scaled *= 10.0;
		exponent--;

	}

	scaled = base::reals_scale ( number, -exponent );

	uint64_t digits = static_cast < uint64_t > ( scaled * 1e14 + 0.5 );

	if ( digits >= 1000000000000000ull ) {

		digits /= 10;
		exponent++;

	}

	if ( digits < 100000000000000ull )
		digits = 100000000000000ull;

	wchar_t text [ 16 ];

	for ( int32_t i = 14; i >= 0; i-- ) {

		text [ i ] = static_cast < wchar_t > ( L'0' + digits % 10 );
		digits /= 10;

	}

	int32_t last = 14;

	while ( last > 1 && text [ last ] == L'0' )
		last--;

	out.push ( text [ 0 ] );
	out.push ( L'.' );

	for ( int32_t i = 1; i <= last; i++ )
		out.push ( text [ i ] );

	if ( exponent ) {

		out.push ( L'e' );
		append_signed ( out, exponent );

	}

}

void idc::append_text_of ( base::list < wchar_t >& out, const value& item ) {

	switch ( item.type ) {

		case kind::TEXT:
			append ( out, item.chars ( ), item.length ( ) );
			break;

		case kind::REAL:
			append_real ( out, item.real );
			break;

		case kind::LONG:

			if ( item.number & 0xFF )
				out.push ( static_cast < wchar_t > ( item.number & 0xFF ) );

			break;

		case kind::OBJECT:
			append ( out, L"<obj>" );
			break;

		default:
			break;

	}

}

void idc::append_padded ( base::list < wchar_t >& out, const wchar_t* chars, int32_t length, int32_t width, bool left, wchar_t pad ) {

	if ( !left ) {

		for ( int32_t i = length; i < width; i++ )
			out.push ( pad );

	}

	append ( out, chars, length );

	if ( left ) {

		for ( int32_t i = length; i < width; i++ )
			out.push ( L' ' );

	}

}

idc::value idc::text_of ( const value& item ) {

	if ( item.type == kind::TEXT )
		return item;

	base::list < wchar_t > out;

	append_text_of ( out, item );

	return make_text ( out.data ( ), out.count ( ) );

}

void idc::describe ( base::list < wchar_t >& out, const value& item, int32_t indent, int32_t depth ) {

	if ( item.type == kind::LONG ) {

		base::list < wchar_t > part;
		uint64_t bits = static_cast < uint64_t > ( item.number );

		append_signed ( part, item.number );
		append_padded ( out, part.data ( ), part.count ( ), 11, false, L' ' );
		append ( out, L". " );
		part.clear ( );
		append_unsigned ( part, bits, 16, true );
		append_padded ( out, part.data ( ), part.count ( ), 8, false, L' ' );
		append ( out, L"h " );
		part.clear ( );
		append_unsigned ( part, bits, 8, false );
		append_padded ( out, part.data ( ), part.count ( ), 11, false, L' ' );
		append ( out, L"o " );

		for ( int32_t i = 63; i >= 0; i-- )
			out.push ( ( bits >> i ) & 1 ? L'1' : L'0' );

		append ( out, L"b '" );

		for ( int32_t i = 0; i < 8; i++ ) {

			uint32_t byte = static_cast < uint32_t > ( ( bits >> ( i * 8 ) ) & 0xFF );
			bool shown = byte >= 0x20 && byte != 0x7F && byte != 0xFF && !( byte >= 0x80 && byte < 0xA0 );

			out.push ( shown ? static_cast < wchar_t > ( byte ) : L'.' );

		}

		out.push ( L'\'' );

		return;

	}

	if ( item.type == kind::TEXT || item.type == kind::REAL ) {

		out.push ( L'"' );
		append_text_of ( out, item );
		out.push ( L'"' );

		return;

	}

	if ( item.type == kind::FUNCTION ) {

		append ( out, L"function (idx=" );
		append_signed ( out, item.number );
		out.push ( L')' );

		return;

	}

	if ( item.type != kind::OBJECT ) {

		append ( out, L"void" );

		return;

	}

	append ( out, L"object" );

	if ( depth > 8 )
		return;

	for ( const attribute& entry : item.object->attributes ) {

		out.push ( L'\n' );

		for ( int32_t i = 0; i < indent + 2; i++ )
			out.push ( L' ' );

		if ( entry.key.type == kind::LONG )
			append_signed ( out, entry.key.number );
		else
			append ( out, entry.key.chars ( ), entry.key.length ( ) );

		append ( out, L": " );
		describe ( out, entry.item, indent + 2, depth + 1 );

	}

}

wchar_t idc::upper_char ( wchar_t c ) {

	return c >= L'a' && c <= L'z' ? static_cast < wchar_t > ( c - 32 ) : c;

}

wchar_t idc::lower_char ( wchar_t c ) {

	return c >= L'A' && c <= L'Z' ? static_cast < wchar_t > ( c + 32 ) : c;

}
