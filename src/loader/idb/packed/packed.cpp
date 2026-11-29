#include "loader/idb/packed/packed.h"

uint64_t loader::idb::little ( const uint8_t* data, uint32_t width ) {

	uint64_t value = 0;

	for ( uint32_t i = width; i > 0; i-- )
		value = ( value << 8 ) | data [ i - 1 ];

	return value;

}

uint64_t loader::idb::big ( const uint8_t* data, uint32_t width ) {

	uint64_t value = 0;

	for ( uint32_t i = 0; i < width; i++ )
		value = ( value << 8 ) | data [ i ];

	return value;

}

uint8_t loader::idb::unpacker::byte ( ) {

	if ( failed || at >= end ) {

		failed = true;

		return 0;

	}

	return *at++;

}

uint32_t loader::idb::unpacker::dw ( ) {

	uint32_t first = byte ( );

	if ( !( first & 0x80 ) )
		return first;

	if ( ( first & 0xC0 ) == 0x80 )
		return ( ( first & 0x3F ) << 8 ) | byte ( );

	uint32_t high = byte ( );

	return ( high << 8 ) | byte ( );

}

uint32_t loader::idb::unpacker::dd ( ) {

	uint32_t first = byte ( );

	if ( !( first & 0x80 ) )
		return first;

	if ( ( first & 0xC0 ) == 0x80 )
		return ( ( first & 0x3F ) << 8 ) | byte ( );

	uint32_t value = 0;

	if ( ( first & 0xE0 ) == 0xC0 ) {

		value = first & 0x1F;

		for ( int32_t i = 0; i < 3; i++ )
			value = ( value << 8 ) | byte ( );

		return value;

	}

	for ( int32_t i = 0; i < 4; i++ )
		value = ( value << 8 ) | byte ( );

	return value;

}

uint64_t loader::idb::unpacker::ea ( bool wide ) {

	uint64_t low = dd ( );

	if ( !wide )
		return low;

	uint64_t high = dd ( );

	return low | ( high << 32 );

}

bool loader::idb::unpacker::done ( ) const {

	return failed || at >= end;

}
