#include "loader/idb/header/header.h"
#include "loader/idb/packed/packed.h"
#include "base/inflate/inflate.h"
#include "base/strings/strings.h"
#include "platform/files/files.h"

const uint32_t loader::idb::section_slots [ 6 ] = { 6, 14, 32, 40, 48, 76 };

const uint32_t loader::idb::checksum_slots [ 6 ] = { 56, 60, 64, 68, 72, 84 };

const wchar_t* const loader::idb::section_titles [ 6 ] = { L"ID0", L"ID1", L"NAM", L"SEG", L"TIL", L"ID2" };

bool loader::idb::is_database ( const uint8_t* data, uint64_t size ) {

	if ( !data || size < 32 || data [ 0 ] != 'I' || data [ 1 ] != 'D' || data [ 2 ] != 'A' )
		return false;

	return data [ 3 ] == '0' || data [ 3 ] == '1' || data [ 3 ] == '2';

}

bool loader::idb::is_database_file ( const wchar_t* path ) {

	int64_t handle = platform::open_read ( path );

	if ( handle == platform::no_file )
		return false;

	uint8_t head [ 32 ] = { };
	int64_t got = platform::read ( handle, head, sizeof ( head ) );

	platform::close ( handle );

	if ( got == static_cast < int64_t > ( sizeof ( head ) ) && is_database ( head, sizeof ( head ) ) && little ( head + 26, 4 ) == 0xAABBCCDDull )
		return true;

	return is_unpacked_file ( path );

}

bool loader::idb::is_unpacked_file ( const wchar_t* path ) {

	if ( !base::ends_with_folded ( path, L".id0" ) )
		return false;

	int64_t handle = platform::open_read ( path );

	if ( handle == platform::no_file )
		return false;

	uint8_t head [ 32 ] = { };
	int64_t got = platform::read ( handle, head, sizeof ( head ) );

	platform::close ( handle );

	return got == static_cast < int64_t > ( sizeof ( head ) ) && memcmp ( head + 19, "B-tree v2", 9 ) == 0;

}

bool loader::idb::read_header ( const uint8_t* data, uint64_t size, file_header& out, base::writer& problem ) {

	out = file_header ( );

	if ( !is_database ( data, size ) || size < 96 ) {

		problem.add ( L"This isn't an IDA database (no IDA0, IDA1 or IDA2 signature)." );

		return false;

	}

	for ( int32_t i = 0; i < 4; i++ )
		out.magic [ i ] = static_cast < char > ( data [ i ] );

	out.wide = data [ 3 ] == '2';
	out.version = static_cast < uint16_t > ( little ( data + 30, 2 ) );

	if ( little ( data + 26, 4 ) != 0xAABBCCDDull ) {

		problem.add ( L"The database header has no 0xAABBCCDD signature, so it is from an IDA version older than 6.0." );

		return false;

	}

	if ( out.version < 6 ) {

		problem.add ( L"The database uses header version " ).number ( out.version ).add ( L"; Plumb reads version 6 and later (IDA 6.x to 8.x)." );

		return false;

	}

	for ( int32_t i = 0; i < 6; i++ ) {

		section_entry& entry = out.sections [ i ];

		entry.offset = little ( data + section_slots [ i ], 8 );
		entry.checksum = static_cast < uint32_t > ( little ( data + checksum_slots [ i ], 4 ) );

		if ( !entry.offset )
			continue;

		if ( entry.offset + 9 > size ) {

			problem.add ( L"The " ).add ( section_titles [ i ] ).add ( L" section starts past the end of the file." );

			return false;

		}

		entry.method = data [ entry.offset ];
		entry.stored = little ( data + entry.offset + 1, 8 );

		if ( entry.stored > size - entry.offset - 9 ) {

			problem.add ( L"The " ).add ( section_titles [ i ] ).add ( L" section is cut short; the database file looks truncated." );

			return false;

		}

		entry.present = true;
		entry.size = entry.stored;

	}

	if ( !out.sections [ 0 ].present ) {

		problem.add ( L"The database has no ID0 section." );

		return false;

	}

	return true;

}

bool loader::idb::unpack_section ( const uint8_t* data, uint64_t size, base::list < uint8_t >& out ) {

	uint64_t limit = size * 1032 + 4096;

	if ( limit > 0x80000000ull )
		limit = 0x80000000ull;

	bool zlib = size >= 6 && ( data [ 0 ] & 15 ) == 8 && ( data [ 0 ] >> 4 ) <= 7 && ( data [ 0 ] * 256u + data [ 1 ] ) % 31 == 0 && !( data [ 1 ] & 0x20 );

	if ( !zlib )
		return base::inflate ( data, size, out, limit );

	uint64_t used = 0;

	if ( !base::inflate ( data + 2, size - 2, out, limit, &used ) )
		return false;

	if ( 2 + used + 4 <= size ) {

		uint32_t stored = static_cast < uint32_t > ( big ( data + 2 + used, 4 ) );

		if ( stored != base::adler32 ( out.data ( ), out.size ( ) ) )
			return false;

	}

	return true;

}

bool loader::idb::read_section ( const uint8_t* data, uint64_t size, section_entry& entry, base::list < uint8_t >& out, base::writer& problem ) {

	out.clear ( );

	if ( !entry.present || entry.offset + 9 + entry.stored > size )
		return false;

	const uint8_t* body = data + entry.offset + 9;

	if ( !entry.method ) {

		out.resize ( static_cast < size_t > ( entry.stored ) );

		if ( entry.stored )
			memcpy ( out.data ( ), body, static_cast < size_t > ( entry.stored ) );

		entry.size = entry.stored;

		return true;

	}

	if ( !unpack_section ( body, entry.stored, out ) ) {

		problem.add ( L"Couldn't unpack a compressed section (method " ).number ( entry.method ).add ( L")." );

		return false;

	}

	entry.size = out.size ( );

	return true;

}
