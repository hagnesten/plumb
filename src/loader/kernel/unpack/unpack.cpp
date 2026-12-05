#include "loader/kernel/unpack/unpack.h"
#include "base/inflate/inflate.h"

bool loader::gzip_member ( const uint8_t* data, uint64_t size, base::list < uint8_t >& out ) {

	if ( size < 18 || data [ 0 ] != 0x1F || data [ 1 ] != 0x8B || data [ 2 ] != 8 || ( data [ 3 ] & 0xE0 ) )
		return false;

	uint8_t flags = data [ 3 ];
	uint64_t at = 10;

	if ( flags & 4 ) {

		if ( at + 2 > size )
			return false;

		at += 2 + ( static_cast < uint64_t > ( data [ at ] ) | static_cast < uint64_t > ( data [ at + 1 ] ) << 8 );

	}

	for ( uint8_t bit = 8; bit <= 16; bit = static_cast < uint8_t > ( bit << 1 ) ) {

		if ( !( flags & bit ) )
			continue;

		while ( at < size && data [ at ] )
			at++;

		at++;

	}

	if ( flags & 2 )
		at += 2;

	if ( at + 8 > size )
		return false;

	uint64_t used = 0;

	if ( !base::inflate ( data + at, size - at, out, 0x40000000ull, &used ) || out.empty ( ) )
		return false;

	uint64_t trailer = at + used;

	if ( trailer + 8 <= size ) {

		uint32_t stored = static_cast < uint32_t > ( data [ trailer + 4 ] ) | static_cast < uint32_t > ( data [ trailer + 5 ] ) << 8 | static_cast < uint32_t > ( data [ trailer + 6 ] ) << 16 | static_cast < uint32_t > ( data [ trailer + 7 ] ) << 24;

		if ( stored != static_cast < uint32_t > ( out.count ( ) ) )
			return false;

	}

	return true;

}

bool loader::bzimage_payload ( const uint8_t* data, uint64_t size, uint64_t& offset, uint64_t& length ) {

	if ( size < 0x260 || data [ 0x1FE ] != 0x55 || data [ 0x1FF ] != 0xAA || data [ 0x202 ] != 'H' || data [ 0x203 ] != 'd' || data [ 0x204 ] != 'r' || data [ 0x205 ] != 'S' )
		return false;

	uint32_t version = static_cast < uint32_t > ( data [ 0x206 ] ) | static_cast < uint32_t > ( data [ 0x207 ] ) << 8;

	if ( version < 0x208 )
		return false;

	auto read32 = [ & ] ( uint64_t at ) {

		return static_cast < uint32_t > ( data [ at ] ) | static_cast < uint32_t > ( data [ at + 1 ] ) << 8 | static_cast < uint32_t > ( data [ at + 2 ] ) << 16 | static_cast < uint32_t > ( data [ at + 3 ] ) << 24;

	};

	uint64_t sectors = data [ 0x1F1 ] ? data [ 0x1F1 ] : 4;

	offset = ( sectors + 1 ) * 512 + read32 ( 0x248 );
	length = read32 ( 0x24C );

	return length && offset < size && length <= size - offset;

}

bool loader::unpack_file ( const uint8_t* data, uint64_t size, base::list < uint8_t >& out, base::writer& what ) {

	uint64_t offset = 0;
	uint64_t length = 0;

	if ( bzimage_payload ( data, size, offset, length ) ) {

		const uint8_t* payload = data + offset;

		if ( length >= 6 && payload [ 0 ] == 0xFD && payload [ 1 ] == '7' && payload [ 2 ] == 'z' && payload [ 3 ] == 'X' && payload [ 4 ] == 'Z' ) {

			what.add ( L"This bzImage kernel is compressed with xz, which Plumb can't unpack yet." );

			return false;

		}

		if ( length >= 4 && payload [ 0 ] == 0x28 && payload [ 1 ] == 0xB5 && payload [ 2 ] == 0x2F && payload [ 3 ] == 0xFD ) {

			what.add ( L"This bzImage kernel is compressed with zstd, which Plumb can't unpack yet." );

			return false;

		}

		if ( !gzip_member ( payload, length, out ) )
			return false;

		what.add ( L"Unpacked the bzImage kernel payload: " ).grouped ( length ).add ( L" gzip bytes into " ).grouped ( static_cast < uint64_t > ( out.count ( ) ) ).add ( L" bytes." );

		return true;

	}

	if ( !gzip_member ( data, size, out ) )
		return false;

	what.add ( L"Unpacked gzip: " ).grouped ( size ).add ( L" bytes into " ).grouped ( static_cast < uint64_t > ( out.count ( ) ) ).add ( L" bytes." );

	return true;

}