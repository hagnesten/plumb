#include "wire/decode/reader/reader.h"
#include "base/list/list.h"
#include "base/utf8/utf8.h"
#include "base/utility/utility.h"

bool wire::read_varint ( const uint8_t* data, int32_t size, int32_t& at, uint64_t& value ) {

	value = 0;

	for ( int32_t shift = 0; shift < 70; shift += 7 ) {

		if ( at >= size )
			return false;

		uint8_t byte = data [ at++ ];

		if ( shift == 63 && ( byte & 0x7E ) )
			return false;

		value |= static_cast < uint64_t > ( byte & 0x7F ) << shift;

		if ( !( byte & 0x80 ) )
			return true;

	}

	return false;

}

bool wire::read_tag ( const uint8_t* data, int32_t size, int32_t& at, int32_t& field, int32_t& kind ) {

	uint64_t tag = 0;

	if ( !read_varint ( data, size, at, tag ) )
		return false;

	field = static_cast < int32_t > ( tag >> 3 );
	kind = static_cast < int32_t > ( tag & 7 );

	return ( tag >> 3 ) >= 1 && ( tag >> 3 ) <= 536870911ull;

}

bool wire::read_span ( const uint8_t* data, int32_t size, int32_t& at, int32_t& start, int32_t& length ) {

	uint64_t value = 0;

	if ( !read_varint ( data, size, at, value ) || value > static_cast < uint64_t > ( size - at ) )
		return false;

	start = at;
	length = static_cast < int32_t > ( value );
	at += length;

	return true;

}

bool wire::skip_field ( const uint8_t* data, int32_t size, int32_t& at, int32_t kind ) {

	uint64_t value = 0;
	int32_t start = 0;
	int32_t length = 0;

	switch ( kind ) {

		case 0: return read_varint ( data, size, at, value );
		case 1: at += 8; return at <= size;
		case 2: return read_span ( data, size, at, start, length );
		case 5: at += 4; return at <= size;
		default: return false;

	}

}

bool wire::valid_utf8 ( const uint8_t* data, int32_t length ) {

	for ( int32_t i = 0; i < length; ) {

		uint8_t c = data [ i ];
		int32_t extra = c < 0x80 ? 0 : ( ( c & 0xE0 ) == 0xC0 && c >= 0xC2 ? 1 : ( ( c & 0xF0 ) == 0xE0 ? 2 : ( ( c & 0xF8 ) == 0xF0 && c <= 0xF4 ? 3 : -1 ) ) );

		if ( extra < 0 || i + extra >= length )
			return false;

		if ( c < 0x20 && c != '\n' && c != '\r' && c != '\t' )
			return false;

		for ( int32_t k = 1; k <= extra; k++ ) {

			if ( i + k >= length || ( data [ i + k ] & 0xC0 ) != 0x80 )
				return false;

		}

		i += extra + 1;

	}

	return true;

}

void wire::text_from_utf8 ( const uint8_t* data, int32_t length, base::text& out ) {

	base::list < wchar_t > wide;

	wide.resize ( static_cast < size_t > ( length + 1 ) );

	int32_t made = base::wide_from_utf8 ( reinterpret_cast < const char* > ( data ), length, wide.data ( ), length + 1 );

	if ( made < 0 )
		made = 0;

	wide [ static_cast < size_t > ( base::min ( made, length ) ) ] = 0;
	out.set ( wide.data ( ) );

}

uint16_t wire::load_u16 ( const uint8_t* data, bool big ) {

	return big ? static_cast < uint16_t > ( ( data [ 0 ] << 8 ) | data [ 1 ] ) : static_cast < uint16_t > ( data [ 0 ] | ( data [ 1 ] << 8 ) );

}

uint32_t wire::load_u32 ( const uint8_t* data, bool big ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < 4; i++ )
		value |= static_cast < uint32_t > ( data [ big ? i : 3 - i ] ) << ( 24 - i * 8 );

	return value;

}

uint64_t wire::load_u64 ( const uint8_t* data, bool big ) {

	uint64_t value = 0;

	for ( int32_t i = 0; i < 8; i++ )
		value |= static_cast < uint64_t > ( data [ big ? i : 7 - i ] ) << ( 56 - i * 8 );

	return value;

}