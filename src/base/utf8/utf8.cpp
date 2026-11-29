#include "base/utf8/utf8.h"

int32_t base::utf8_from_wide ( const wchar_t* text, int32_t length, char* out, int32_t room ) {

	bool terminated = length < 0;
	int32_t made = 0;

	if ( terminated ) {

		length = 0;

		while ( text [ length ] )
			length++;

		length++;

	}

	auto put = [ & ] ( uint32_t byte ) {

		if ( out && room > 0 ) {

			if ( made >= room )
				return false;

			out [ made ] = static_cast < char > ( byte );

		}

		made++;

		return true;

	};

	for ( int32_t i = 0; i < length; i++ ) {

		uint32_t code = static_cast < uint16_t > ( text [ i ] );

		if ( code >= 0xD800 && code < 0xDC00 && i + 1 < length ) {

			uint32_t low = static_cast < uint16_t > ( text [ i + 1 ] );

			if ( low >= 0xDC00 && low < 0xE000 ) {

				code = 0x10000 + ( ( code - 0xD800 ) << 10 ) + ( low - 0xDC00 );
				i++;

			}

		}

		if ( code >= 0xD800 && code < 0xE000 )
			code = 0xFFFD;

		int32_t before = made;
		bool fits = true;

		if ( code < 0x80 )
			fits = put ( code );
		else if ( code < 0x800 )
			fits = put ( 0xC0 | ( code >> 6 ) ) && put ( 0x80 | ( code & 0x3F ) );
		else if ( code < 0x10000 )
			fits = put ( 0xE0 | ( code >> 12 ) ) && put ( 0x80 | ( ( code >> 6 ) & 0x3F ) ) && put ( 0x80 | ( code & 0x3F ) );
		else
			fits = put ( 0xF0 | ( code >> 18 ) ) && put ( 0x80 | ( ( code >> 12 ) & 0x3F ) ) && put ( 0x80 | ( ( code >> 6 ) & 0x3F ) ) && put ( 0x80 | ( code & 0x3F ) );

		if ( !fits ) {

			made = before;

			break;

		}

	}

	return made;

}

int32_t base::wide_from_utf8 ( const char* text, int32_t length, wchar_t* out, int32_t room ) {

	bool terminated = length < 0;
	int32_t made = 0;

	if ( terminated ) {

		length = 0;

		while ( text [ length ] )
			length++;

		length++;

	}

	auto put = [ & ] ( uint32_t unit ) {

		if ( out && room > 0 ) {

			if ( made >= room )
				return false;

			out [ made ] = static_cast < wchar_t > ( unit );

		}

		made++;

		return true;

	};

	for ( int32_t i = 0; i < length; ) {

		uint32_t lead = static_cast < uint8_t > ( text [ i ] );
		uint32_t code = 0xFFFD;
		int32_t extra = lead < 0x80 ? 0 : ( lead >= 0xF0 && lead < 0xF8 ? 3 : ( lead >= 0xE0 ? 2 : ( lead >= 0xC0 ? 1 : -1 ) ) );

		if ( extra == 0 )
			code = lead;
		else if ( extra > 0 && i + extra < length ) {

			uint32_t value = lead & ( 0x3F >> extra );
			bool good = true;

			for ( int32_t k = 1; k <= extra; k++ ) {

				uint32_t next = static_cast < uint8_t > ( text [ i + k ] );

				good = good && ( next & 0xC0 ) == 0x80;
				value = ( value << 6 ) | ( next & 0x3F );

			}

			if ( good ) {

				code = value;
				i += extra;

			}

		}

		i++;

		int32_t before = made;
		bool fits = code < 0x10000 ? put ( code ) : ( put ( 0xD800 + ( ( code - 0x10000 ) >> 10 ) ) && put ( 0xDC00 + ( ( code - 0x10000 ) & 0x3FF ) ) );

		if ( !fits ) {

			made = before;

			break;

		}

	}

	return made;

}
