#include "typelib/numbers/numbers.h"

typelib::literal_value typelib::parse_number ( const char* text, int32_t length ) {

	literal_value out;
	int32_t at = 0;
	uint32_t radix = 10;

	if ( length >= 2 && text [ 0 ] == '0' && ( text [ 1 ] == 'x' || text [ 1 ] == 'X' ) ) {

		radix = 16;
		at = 2;

	} else if ( length >= 2 && text [ 0 ] == '0' && ( text [ 1 ] == 'b' || text [ 1 ] == 'B' ) ) {

		radix = 2;
		at = 2;

	} else if ( length >= 1 && text [ 0 ] == '0' )
		radix = 8;

	for ( int32_t i = at; i < length; i++ ) {

		char c = text [ i ];

		if ( c == '.' || ( radix != 16 && ( c == 'e' || c == 'E' ) ) || ( radix == 16 && ( c == 'p' || c == 'P' ) ) )
			out.floating = true;

	}

	if ( out.floating ) {

		uint64_t whole = 0;

		for ( int32_t i = 0; i < length && text [ i ] >= '0' && text [ i ] <= '9'; i++ )
			whole = whole * 10 + static_cast < uint64_t > ( text [ i ] - '0' );

		out.value = whole;
		out.ok = true;

		return out;

	}

	uint64_t value = 0;
	bool any = radix == 8;

	for ( ; at < length; at++ ) {

		char c = text [ at ];

		if ( c == '\'' )
			continue;

		uint32_t digit = 99;

		if ( c >= '0' && c <= '9' )
			digit = static_cast < uint32_t > ( c - '0' );
		else if ( c >= 'a' && c <= 'f' )
			digit = static_cast < uint32_t > ( c - 'a' + 10 );
		else if ( c >= 'A' && c <= 'F' )
			digit = static_cast < uint32_t > ( c - 'A' + 10 );

		if ( digit >= radix )
			break;

		value = value * radix + digit;
		any = true;

	}

	while ( at < length ) {

		char c = text [ at ];

		if ( c == 'u' || c == 'U' ) {

			out.is_unsigned = true;
			at++;

		} else if ( c == 'l' || c == 'L' ) {

			out.longs++;
			at++;

		} else if ( c == 'z' || c == 'Z' ) {

			out.longs = 1;
			at++;

		} else if ( c == 'i' || c == 'I' ) {

			int32_t bits = 0;

			at++;

			while ( at < length && text [ at ] >= '0' && text [ at ] <= '9' )
				bits = bits * 10 + ( text [ at++ ] - '0' );

			if ( bits == 64 )
				out.longs = 2;

		} else
			return out;

	}

	out.value = value;
	out.ok = any;

	return out;

}

int32_t typelib::escape_value ( const char* text, int32_t length, int32_t& at ) {

	char c = text [ at++ ];

	if ( c != '\\' || at >= length )
		return static_cast < uint8_t > ( c );

	char e = text [ at++ ];

	switch ( e ) {

		case 'n': return '\n';
		case 't': return '\t';
		case 'r': return '\r';
		case 'a': return 7;
		case 'b': return 8;
		case 'f': return 12;
		case 'v': return 11;
		case 'e': return 27;
		case '\\': return '\\';
		case '\'': return '\'';
		case '"': return '"';
		case '?': return '?';

		case 'x': {

			int32_t value = 0;

			while ( at < length ) {

				char h = text [ at ];
				int32_t digit = h >= '0' && h <= '9' ? h - '0' : ( h >= 'a' && h <= 'f' ? h - 'a' + 10 : ( h >= 'A' && h <= 'F' ? h - 'A' + 10 : -1 ) );

				if ( digit < 0 )
					break;

				value = ( value << 4 ) | digit;
				at++;

			}

			return value;

		}

		case 'u':
		case 'U': {

			int32_t value = 0;
			int32_t digits = e == 'u' ? 4 : 8;

			for ( int32_t i = 0; i < digits && at < length; i++ ) {

				char h = text [ at ];
				int32_t digit = h >= '0' && h <= '9' ? h - '0' : ( h >= 'a' && h <= 'f' ? h - 'a' + 10 : ( h >= 'A' && h <= 'F' ? h - 'A' + 10 : -1 ) );

				if ( digit < 0 )
					break;

				value = ( value << 4 ) | digit;
				at++;

			}

			return value;

		}

		default:

			if ( e >= '0' && e <= '7' ) {

				int32_t value = e - '0';

				for ( int32_t i = 0; i < 2 && at < length && text [ at ] >= '0' && text [ at ] <= '7'; i++ )
					value = value * 8 + ( text [ at++ ] - '0' );

				return value;

			}

			return static_cast < uint8_t > ( e );

	}

}

typelib::literal_value typelib::parse_character ( const char* text, int32_t length ) {

	literal_value out;
	int32_t at = 0;
	bool wide = false;

	while ( at < length && text [ at ] != '\'' ) {

		wide = true;
		at++;

	}

	if ( at >= length )
		return out;

	at++;

	uint64_t value = 0;
	int32_t count = 0;

	while ( at < length && text [ at ] != '\'' ) {

		int32_t unit = escape_value ( text, length, at );

		if ( wide )
			value = static_cast < uint64_t > ( unit );
		else
			value = ( value << 8 ) | static_cast < uint8_t > ( unit );

		count++;

	}

	if ( !wide && count == 1 && value >= 0x80 )
		value = static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int8_t > ( value ) ) );

	out.value = value;
	out.ok = count > 0;

	return out;

}

void typelib::decode_string ( const char* text, int32_t length, base::list < char >& out ) {

	int32_t at = 0;

	while ( at < length && text [ at ] != '"' )
		at++;

	at++;

	while ( at < length && text [ at ] != '"' ) {

		int32_t unit = escape_value ( text, length, at );

		out.push ( static_cast < char > ( unit ) );

	}

}

int32_t typelib::string_units ( const char* text, int32_t length, int32_t& unit ) {

	int32_t at = 0;

	unit = 1;

	if ( length > 0 && text [ 0 ] == 'L' )
		unit = 0;
	else if ( length > 0 && text [ 0 ] == 'u' && !( length > 1 && text [ 1 ] == '8' ) )
		unit = 2;
	else if ( length > 0 && text [ 0 ] == 'U' )
		unit = 4;

	while ( at < length && text [ at ] != '"' )
		at++;

	at++;

	int32_t count = 0;

	while ( at < length && text [ at ] != '"' ) {

		escape_value ( text, length, at );
		count++;

	}

	return count + 1;

}
