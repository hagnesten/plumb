#include "loader/minidump/reader/reader.h"

bool loader::minidump_reader::fits ( uint64_t at, uint64_t length ) const {

	return at <= size && length <= size - at;

}

uint8_t loader::minidump_reader::u8 ( uint64_t at ) const {

	return at < size ? data [ at ] : 0;

}

uint16_t loader::minidump_reader::u16 ( uint64_t at ) const {

	if ( !fits ( at, 2 ) )
		return 0;

	return static_cast < uint16_t > ( data [ at ] | ( data [ at + 1 ] << 8 ) );

}

uint32_t loader::minidump_reader::u32 ( uint64_t at ) const {

	if ( !fits ( at, 4 ) )
		return 0;

	return static_cast < uint32_t > ( data [ at ] ) | ( static_cast < uint32_t > ( data [ at + 1 ] ) << 8 ) | ( static_cast < uint32_t > ( data [ at + 2 ] ) << 16 ) | ( static_cast < uint32_t > ( data [ at + 3 ] ) << 24 );

}

uint64_t loader::minidump_reader::u64 ( uint64_t at ) const {

	if ( !fits ( at, 8 ) )
		return 0;

	return static_cast < uint64_t > ( u32 ( at ) ) | ( static_cast < uint64_t > ( u32 ( at + 4 ) ) << 32 );

}

const loader::minidump_stream* loader::minidump_reader::find ( uint32_t type ) const {

	for ( const minidump_stream& item : streams ) {

		if ( item.type == type && item.size && fits ( item.at, item.size ) )
			return &item;

	}

	return nullptr;

}

bool loader::minidump_reader::text ( uint32_t at, base::text& out ) const {

	uint32_t length = u32 ( at );

	if ( !at || !fits ( at, 4 ) || length > 0x10000 || !fits ( static_cast < uint64_t > ( at ) + 4, length ) ) {

		out.set ( L"" );

		return false;

	}

	base::list < wchar_t > chars;
	uint32_t units = length / 2;

	for ( uint32_t i = 0; i < units; i++ ) {

		wchar_t c = static_cast < wchar_t > ( u16 ( static_cast < uint64_t > ( at ) + 4 + static_cast < uint64_t > ( i ) * 2 ) );

		if ( !c )
			break;

		chars.push ( c );

	}

	chars.push ( 0 );
	out.set ( chars.data ( ) );

	return true;

}

bool loader::minidump_read_directory ( const uint8_t* data, uint64_t size, minidump_reader& out ) {

	out = minidump_reader ( );
	out.data = data;
	out.size = size;

	if ( size < 32 || out.u32 ( 0 ) != minidump_signature || ( out.u32 ( 4 ) & 0xFFFF ) != 0xA793 )
		return false;

	uint32_t count = out.u32 ( 8 );
	uint32_t directory = out.u32 ( 12 );

	out.stamp = out.u32 ( 20 );
	out.flags = out.u64 ( 24 );

	if ( !count || count > 4096 || !out.fits ( directory, static_cast < uint64_t > ( count ) * 12 ) )
		return false;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t at = directory + static_cast < uint64_t > ( i ) * 12;
		minidump_stream& item = out.streams.emplace ( );

		item.type = out.u32 ( at );
		item.size = out.u32 ( at + 4 );
		item.at = out.u32 ( at + 8 );

	}

	return true;

}
