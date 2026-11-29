#include "loader/idb/flags/flags.h"
#include "loader/idb/packed/packed.h"

bool loader::idb::read_flags ( const uint8_t* data, uint64_t size, bool wide, flag_map& out, base::writer& problem ) {

	out = flag_map ( );

	if ( !data || size < 20 || data [ 0 ] != 'V' || data [ 1 ] != 'A' || data [ 2 ] != '*' ) {

		problem.add ( L"The ID1 section has no VA* signature." );

		return false;

	}

	uint32_t version = static_cast < uint32_t > ( little ( data + 4, 4 ) );
	uint32_t count = static_cast < uint32_t > ( little ( data + 8, 4 ) );
	uint32_t per_page = static_cast < uint32_t > ( little ( data + 12, 4 ) );
	uint32_t width = wide ? 8u : 4u;
	uint64_t page = static_cast < uint64_t > ( per_page ) * 4;

	if ( version != 3 || !per_page || page > size || 20 + static_cast < uint64_t > ( count ) * width * 2 > page ) {

		problem.add ( L"The ID1 section layout isn't the one Plumb knows (version " ).number ( version ).add ( L")." );

		return false;

	}

	uint64_t at = page;

	for ( uint32_t i = 0; i < count; i++ ) {

		flag_range range;

		range.start = little ( data + 20 + i * width * 2, width );
		range.end = little ( data + 20 + i * width * 2 + width, width );
		range.offset = at;

		if ( range.end < range.start || ( range.end - range.start ) > ( size - at ) / 4 ) {

			problem.add ( L"An ID1 flag range runs past the section." );

			return false;

		}

		at += ( range.end - range.start ) * 4;
		out.ranges.push ( range );

	}

	out.bytes.resize ( static_cast < size_t > ( size ) );

	if ( size )
		memcpy ( out.bytes.data ( ), data, static_cast < size_t > ( size ) );

	return true;

}

bool loader::idb::flags_at ( const flag_map& map, uint64_t address, uint32_t& flags ) {

	int32_t low = 0;
	int32_t high = map.ranges.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const flag_range& range = map.ranges [ static_cast < size_t > ( middle ) ];

		if ( address < range.start )
			high = middle - 1;
		else if ( address >= range.end )
			low = middle + 1;
		else {

			flags = static_cast < uint32_t > ( little ( map.bytes.data ( ) + range.offset + ( address - range.start ) * 4, 4 ) );

			return true;

		}

	}

	return false;

}
