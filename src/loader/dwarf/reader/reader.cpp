#include "loader/dwarf/reader/reader.h"

uint16_t loader::dwarf::cursor::u16 ( ) {

	if ( !left ( 2 ) ) {

		failed = true;
		at = size;

		return 0;

	}

	const uint8_t* p = data + at;

	at += 2;

	return big ? static_cast < uint16_t > ( ( p [ 0 ] << 8 ) | p [ 1 ] ) : static_cast < uint16_t > ( p [ 0 ] | ( p [ 1 ] << 8 ) );

}

uint32_t loader::dwarf::cursor::u24 ( ) {

	return static_cast < uint32_t > ( sized ( 3 ) );

}

uint32_t loader::dwarf::cursor::u32 ( ) {

	return static_cast < uint32_t > ( sized ( 4 ) );

}

uint64_t loader::dwarf::cursor::u64 ( ) {

	return sized ( 8 );

}

uint64_t loader::dwarf::cursor::sized ( uint32_t bytes ) {

	if ( bytes > 8 || !left ( bytes ) ) {

		failed = true;
		at = size;

		return 0;

	}

	const uint8_t* p = data + at;
	uint64_t value = 0;

	at += bytes;

	if ( big ) {

		for ( uint32_t i = 0; i < bytes; i++ )
			value = ( value << 8 ) | p [ i ];

	} else {

		for ( uint32_t i = bytes; i > 0; i-- )
			value = ( value << 8 ) | p [ i - 1 ];

	}

	return value;

}

int64_t loader::dwarf::cursor::sleb ( ) {

	uint64_t value = 0;
	uint32_t shift = 0;
	uint8_t byte = 0;

	do {

		if ( at >= size ) {

			failed = true;

			return 0;

		}

		byte = data [ at++ ];

		if ( shift < 64 )
			value |= static_cast < uint64_t > ( byte & 0x7F ) << shift;

		shift += 7;

	} while ( byte & 0x80 );

	if ( shift < 64 && ( byte & 0x40 ) )
		value |= ~0ull << shift;

	return static_cast < int64_t > ( value );

}

bool loader::dwarf::cursor::skip ( uint64_t count ) {

	if ( !left ( count ) ) {

		failed = true;
		at = size;

		return false;

	}

	at += count;

	return true;

}

const uint8_t* loader::dwarf::cursor::take ( uint64_t count ) {

	if ( !left ( count ) ) {

		failed = true;
		at = size;

		return nullptr;

	}

	const uint8_t* start = data + at;

	at += count;

	return start;

}

const uint8_t* loader::dwarf::cursor::cstring ( uint64_t& length ) {

	length = 0;

	if ( failed || at >= size ) {

		failed = true;

		return nullptr;

	}

	const uint8_t* start = data + at;
	uint64_t end = at;

	while ( end < size && data [ end ] )
		end++;

	if ( end >= size ) {

		failed = true;
		at = size;

		return nullptr;

	}

	length = end - at;
	at = end + 1;

	return start;

}

const uint8_t* loader::dwarf::section_string ( const uint8_t* data, uint64_t size, uint64_t offset, uint64_t& length ) {

	length = 0;

	if ( !data || offset >= size )
		return nullptr;

	uint64_t end = offset;
	uint64_t limit = size - offset > string_limit ? offset + string_limit : size;

	while ( end < limit && data [ end ] )
		end++;

	if ( end >= size )
		return nullptr;

	length = end - offset;

	return data + offset;

}
