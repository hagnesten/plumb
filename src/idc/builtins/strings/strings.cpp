#include "idc/builtins/strings/strings.h"
#include "idc/convert/convert.h"
#include "base/strings/strings.h"

bool idc::engine::builtin_strings ( builtin_call& call ) {

	const value* args = call.args;

	switch ( call.id ) {

		case code::STRLEN: {

			value text = text_of ( args [ 0 ] );

			call.give_long ( text.length ( ) );

			return true;

		}

		case code::SUBSTR: {

			value text = text_of ( args [ 0 ] );
			int32_t length = text.length ( );
			int64_t start = call.number ( 1 );
			int64_t end = call.has ( 2 ) ? call.number ( 2 ) : -1;

			if ( start < 0 )
				start = 0;

			if ( end < 0 || end > length )
				end = length;

			if ( start > end )
				start = end;

			call.give_text ( text.chars ( ) + start, static_cast < int32_t > ( end - start ) );

			return true;

		}

		case code::STRSTR: {

			value text = text_of ( args [ 0 ] );
			value part = text_of ( args [ 1 ] );
			bool folded = call.count == 2 ? base::same_text ( call.name, L"stristr" ) : call.number ( 2 ) != 0;
			int32_t length = text.length ( );
			int32_t size = part.length ( );
			int64_t found = -1;

			for ( int32_t i = 0; size && i + size <= length && found < 0; i++ ) {

				int32_t k = 0;

				while ( k < size && ( folded ? lower_char ( text.chars ( ) [ i + k ] ) == lower_char ( part.chars ( ) [ k ] ) : text.chars ( ) [ i + k ] == part.chars ( ) [ k ] ) )
					k++;

				if ( k == size )
					found = i;

			}

			call.give_long ( found );

			return true;

		}

		case code::TOUPPER:
		case code::TOLOWER:
		case code::TRIM: {

			value text = text_of ( args [ 0 ] );
			base::list < wchar_t > made;
			const wchar_t* chars = text.chars ( );
			int32_t start = 0;
			int32_t end = text.length ( );

			if ( call.id == code::TRIM ) {

				while ( end > start && ( chars [ end - 1 ] == L' ' || chars [ end - 1 ] == L'\t' || chars [ end - 1 ] == L'\r' || chars [ end - 1 ] == L'\n' ) )
					end--;

			}

			for ( int32_t i = start; i < end; i++ )
				made.push ( call.id == code::TOUPPER ? upper_char ( chars [ i ] ) : ( call.id == code::TOLOWER ? lower_char ( chars [ i ] ) : chars [ i ] ) );

			call.give_text ( made.data ( ), made.count ( ) );

			return true;

		}

		case code::ATOL:
		case code::XTOL: {

			value text = text_of ( args [ 0 ] );

			call.give_long ( parse_long ( text.chars ( ), text.length ( ), call.id == code::ATOL ? 10 : 16 ) );

			return true;

		}

		case code::ATOA: {

			base::list < wchar_t > made;

			address_text ( static_cast < uint64_t > ( call.number ( 0 ) ), made );
			call.give_text ( made.data ( ), made.count ( ) );

			return true;

		}

		case code::LTOA: {

			int64_t radix = call.number ( 1 );
			base::list < wchar_t > made;

			if ( radix < 2 || radix > 36 )
				radix = 10;

			append_unsigned ( made, static_cast < uint64_t > ( call.number ( 0 ) ), static_cast < int32_t > ( radix ), true );
			call.give_text ( made.data ( ), made.count ( ) );

			return true;

		}

		case code::ORD: {

			value text = text_of ( args [ 0 ] );

			if ( !text.length ( ) )
				return fail ( *call.at, L"ord() needs a non-empty string." );

			call.give_long ( static_cast < int64_t > ( text.chars ( ) [ 0 ] ) );

			return true;

		}

		case code::CHR: {

			wchar_t c = static_cast < wchar_t > ( call.number ( 0 ) & 0xFFFF );

			call.give_text ( &c, 1 );

			return true;

		}

		case code::STRFILL: {

			int64_t count = call.number ( 1 );
			wchar_t c = args [ 0 ].is_text ( ) ? ( args [ 0 ].length ( ) ? args [ 0 ].chars ( ) [ 0 ] : L' ' ) : static_cast < wchar_t > ( call.number ( 0 ) & 0xFFFF );
			base::list < wchar_t > made;

			if ( count < 0 || count > 16 * 1024 * 1024 )
				return fail ( *call.at, L"strfill() takes a length from 0 to 16 million." );

			made.fill ( static_cast < size_t > ( count ), c );
			call.give_text ( made.data ( ), made.count ( ) );

			return true;

		}

		case code::ROTATE_LEFT: {

			uint64_t number = static_cast < uint64_t > ( call.number ( 0 ) );
			int64_t count = call.number ( 1 );
			int64_t bits = call.number ( 2 );
			int64_t offset = call.number ( 3 );

			if ( bits <= 0 || bits > 64 || offset < 0 || offset + bits > 64 ) {

				call.give_long ( static_cast < int64_t > ( number ) );

				return true;

			}

			uint64_t mask = bits == 64 ? ~0ull : ( ( 1ull << bits ) - 1 );
			uint64_t field = ( number >> offset ) & mask;
			int64_t turn = count % bits;

			if ( turn < 0 )
				turn += bits;

			if ( turn )
				field = ( ( field << turn ) | ( field >> ( bits - turn ) ) ) & mask;

			call.give_long ( static_cast < int64_t > ( ( number & ~( mask << offset ) ) | ( field << offset ) ) );

			return true;

		}

		default:
			return false;

	}

}
