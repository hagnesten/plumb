#pragma once

#include "base/types/types.h"

namespace base {

	inline int32_t text_length ( const wchar_t* text ) {

		int32_t length = 0;

		while ( text && text [ length ] )
			length++;

		return length;

	}

	inline int32_t text_length ( const char* text ) {

		int32_t length = 0;

		while ( text && text [ length ] )
			length++;

		return length;

	}

	inline bool starts_with ( const char* text, int32_t length, const char* prefix ) {

		int32_t i = 0;

		for ( ; prefix [ i ]; i++ ) {

			if ( i >= length || text [ i ] != prefix [ i ] )
				return false;

		}

		return true;

	}

	inline bool append_text ( char* out, int32_t room, int32_t& used, const char* text, int32_t length ) {

		for ( int32_t i = 0; i < length; i++ ) {

			if ( used >= room - 1 )
				return false;

			out [ used++ ] = text [ i ];

		}

		out [ used ] = 0;

		return true;

	}

	inline bool append_text ( char* out, int32_t room, int32_t& used, const char* text ) {

		int32_t length = 0;

		while ( text [ length ] )
			length++;

		return append_text ( out, room, used, text, length );

	}

	inline int32_t closing_paren ( const char* text, int32_t length, int32_t open ) {

		int32_t depth = 0;

		for ( int32_t i = open; i < length; i++ ) {

			if ( text [ i ] == '(' )
				depth++;
			else if ( text [ i ] == ')' && --depth == 0 )
				return i;

		}

		return -1;

	}

	inline bool starts_with ( const wchar_t* text, int32_t length, const wchar_t* prefix ) {

		int32_t i = 0;

		for ( ; prefix [ i ]; i++ ) {

			if ( i >= length || text [ i ] != prefix [ i ] )
				return false;

		}

		return true;

	}

	inline bool parse_integer ( const wchar_t* text, int64_t& out ) {

		while ( *text == L' ' )
			text++;

		bool negative = *text == L'-';

		if ( negative )
			text++;

		bool hex = text [ 0 ] == L'0' && ( text [ 1 ] == L'x' || text [ 1 ] == L'X' );

		if ( hex )
			text += 2;

		uint64_t value = 0;
		bool any = false;

		for ( ; *text; text++ ) {

			wchar_t c = *text;
			uint32_t digit = c >= L'0' && c <= L'9' ? static_cast < uint32_t > ( c - L'0' ) : ( hex && c >= L'a' && c <= L'f' ? static_cast < uint32_t > ( c - L'a' + 10 ) : ( hex && c >= L'A' && c <= L'F' ? static_cast < uint32_t > ( c - L'A' + 10 ) : 99 ) );

			if ( digit == 99 ) {

				if ( c == L' ' )
					break;

				return false;

			}

			value = value * ( hex ? 16 : 10 ) + digit;
			any = true;

		}

		out = negative ? -static_cast < int64_t > ( value ) : static_cast < int64_t > ( value );

		return any;

	}

	inline bool parse_real ( const wchar_t* text, double& out ) {

		while ( *text == L' ' )
			text++;

		bool negative = *text == L'-' || *text == static_cast < wchar_t > ( 0x2212 );

		if ( negative || *text == L'+' )
			text++;

		double value = 0.0;
		bool any = false;

		while ( *text >= L'0' && *text <= L'9' ) {

			value = value * 10.0 + static_cast < double > ( *text - L'0' );
			any = true;
			text++;

		}

		if ( *text == L'.' ) {

			double scale = 0.1;

			text++;

			while ( *text >= L'0' && *text <= L'9' ) {

				value += static_cast < double > ( *text - L'0' ) * scale;
				scale *= 0.1;
				any = true;
				text++;

			}

		}

		if ( any && ( *text == L'e' || *text == L'E' ) ) {

			text++;

			bool down = *text == L'-';

			if ( down || *text == L'+' )
				text++;

			int32_t power = 0;

			while ( *text >= L'0' && *text <= L'9' && power < 400 )
				power = power * 10 + ( *text++ - L'0' );

			for ( int32_t i = 0; i < power; i++ )
				value = down ? value / 10.0 : value * 10.0;

		}

		while ( *text == L' ' )
			text++;

		out = negative ? -value : value;

		return any && !*text;

	}

	inline bool ends_with_folded ( const wchar_t* text, const wchar_t* suffix ) {

		int32_t length = text_length ( text );
		int32_t tail = text_length ( suffix );

		if ( tail > length )
			return false;

		for ( int32_t i = 0; i < tail; i++ ) {

			wchar_t a = text [ length - tail + i ];
			wchar_t b = suffix [ i ];

			if ( a >= L'A' && a <= L'Z' )
				a = static_cast < wchar_t > ( a + 32 );

			if ( b >= L'A' && b <= L'Z' )
				b = static_cast < wchar_t > ( b + 32 );

			if ( a != b )
				return false;

		}

		return true;

	}

	inline void copy_text ( const wchar_t* source, wchar_t* out, int32_t room ) {

		int32_t i = 0;

		for ( ; source && source [ i ] && i < room - 1; i++ )
			out [ i ] = source [ i ];

		out [ i ] = 0;

	}

	inline bool same_text ( const char* a, const char* b ) {

		while ( *a && *a == *b ) {

			a++;
			b++;

		}

		return *a == *b;

	}

	inline wchar_t fold_case ( wchar_t value ) {

		return value >= L'A' && value <= L'Z' ? static_cast < wchar_t > ( value + 32 ) : value;

	}

	inline int32_t compare_folded ( const wchar_t* a, const wchar_t* b ) {

		while ( *a && fold_case ( *a ) == fold_case ( *b ) ) {

			a++;
			b++;

		}

		return static_cast < int32_t > ( fold_case ( *a ) ) - static_cast < int32_t > ( fold_case ( *b ) );

	}

	inline int32_t find_folded ( const wchar_t* haystack, const wchar_t* needle ) {

		if ( !needle [ 0 ] )
			return 0;

		for ( int32_t i = 0; haystack [ i ]; i++ ) {

			int32_t k = 0;

			while ( needle [ k ] && haystack [ i + k ] && fold_case ( haystack [ i + k ] ) == fold_case ( needle [ k ] ) )
				k++;

			if ( !needle [ k ] )
				return i;

		}

		return -1;

	}

	inline bool contains_folded ( const wchar_t* haystack, const wchar_t* needle ) {

		return find_folded ( haystack, needle ) >= 0;

	}

	inline bool has_wildcards ( const wchar_t* pattern ) {

		for ( const wchar_t* at = pattern; *at; at++ ) {

			if ( *at == L'*' || *at == L'?' )
				return true;

		}

		return false;

	}

	inline bool wildcard_folded ( const wchar_t* text, const wchar_t* pattern ) {

		const wchar_t* star = nullptr;
		const wchar_t* resume = nullptr;

		while ( *text ) {

			if ( *pattern == L'*' ) {

				star = pattern++;
				resume = text;

			} else if ( *pattern == L'?' || ( *pattern && fold_case ( *pattern ) == fold_case ( *text ) ) ) {

				pattern++;
				text++;

			} else if ( star ) {

				pattern = star + 1;
				text = ++resume;

			} else
				return false;

		}

		while ( *pattern == L'*' )
			pattern++;

		return !*pattern;

	}

	inline bool same_text ( const wchar_t* a, const wchar_t* b ) {

		while ( *a && *a == *b ) {

			a++;
			b++;

		}

		return *a == *b;

	}

	inline bool is_identifier ( const wchar_t* text ) {

		if ( !text [ 0 ] || ( text [ 0 ] >= L'0' && text [ 0 ] <= L'9' ) )
			return false;

		for ( const wchar_t* at = text; *at; at++ ) {

			wchar_t c = *at;

			if ( !( ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) || ( c >= L'0' && c <= L'9' ) || c == L'_' ) )
				return false;

		}

		return true;

	}

	inline int32_t hex_value ( wchar_t c ) {

		if ( c >= L'0' && c <= L'9' )
			return c - L'0';

		if ( c >= L'a' && c <= L'f' )
			return c - L'a' + 10;

		if ( c >= L'A' && c <= L'F' )
			return c - L'A' + 10;

		return -1;

	}

	inline bool parse_hex ( const wchar_t* text, uint64_t& value ) {

		value = 0;

		if ( text [ 0 ] == L'#' )
			text++;
		else if ( text [ 0 ] == L'0' && ( text [ 1 ] == L'x' || text [ 1 ] == L'X' ) )
			text += 2;

		int32_t digits = 0;

		for ( ; *text; text++, digits++ ) {

			int32_t digit = hex_value ( *text );

			if ( digits >= 16 || digit < 0 )
				return false;

			value = ( value << 4 ) | static_cast < uint64_t > ( digit );

		}

		return digits > 0;

	}

}