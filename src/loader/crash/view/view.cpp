#include "loader/crash/view/view.h"

bool loader::crash_view::bytes ( uint64_t address, uint8_t* out, uint64_t count ) const {

	if ( live )
		return live ( live_context, address, out, count );

	if ( !file )
		return false;

	const base::list < section >& sections = file->sections;

	while ( count ) {

		bool hit = last > 0 && last < sections.count ( ) && sections [ static_cast < size_t > ( last ) ].raw && address >= sections [ static_cast < size_t > ( last ) ].address && address - sections [ static_cast < size_t > ( last ) ].address < sections [ static_cast < size_t > ( last ) ].raw;

		if ( !hit ) {

			last = -1;

			for ( int32_t i = 1; i < sections.count ( ); i++ ) {

				const section& item = sections [ static_cast < size_t > ( i ) ];

				if ( item.raw && address >= item.address && address - item.address < item.raw ) {

					last = i;

					break;

				}

			}

			if ( last < 0 )
				return false;

		}

		const section& item = sections [ static_cast < size_t > ( last ) ];
		uint64_t delta = address - item.address;
		uint64_t take = base::min ( count, item.raw - delta );

		if ( item.offset + delta > file->size || take > file->size - ( item.offset + delta ) )
			return false;

		for ( uint64_t i = 0; i < take; i++ )
			out [ i ] = file->data [ item.offset + delta + i ];

		out += take;
		address += take;
		count -= take;

	}

	return true;

}

bool loader::crash_view::readable ( uint64_t address, uint64_t count ) const {

	uint8_t probe [ 16 ];

	while ( count ) {

		uint64_t take = base::min ( count, static_cast < uint64_t > ( 16 ) );

		if ( !bytes ( address, probe, take ) )
			return false;

		address += take;
		count -= take;

	}

	return true;

}

uint8_t loader::crash_view::u8 ( uint64_t address ) const {

	uint8_t value = 0;

	bytes ( address, &value, 1 );

	return value;

}

uint16_t loader::crash_view::u16 ( uint64_t address ) const {

	uint8_t b [ 2 ] = { };

	if ( !bytes ( address, b, 2 ) )
		return 0;

	return big ? static_cast < uint16_t > ( ( b [ 0 ] << 8 ) | b [ 1 ] ) : static_cast < uint16_t > ( b [ 0 ] | ( b [ 1 ] << 8 ) );

}

uint32_t loader::crash_view::u32 ( uint64_t address ) const {

	uint8_t b [ 4 ] = { };

	if ( !bytes ( address, b, 4 ) )
		return 0;

	uint32_t value = 0;

	for ( int32_t i = 0; i < 4; i++ )
		value |= static_cast < uint32_t > ( b [ i ] ) << ( big ? ( 3 - i ) * 8 : i * 8 );

	return value;

}

uint64_t loader::crash_view::u64 ( uint64_t address ) const {

	uint64_t low = u32 ( address );
	uint64_t high = u32 ( address + 4 );

	return big ? ( low << 32 ) | high : ( high << 32 ) | low;

}

uint64_t loader::crash_view::word ( uint64_t address, bool wide ) const {

	return wide ? u64 ( address ) : u32 ( address );

}

bool loader::crash_view::read_word ( uint64_t address, bool wide, uint64_t& value ) const {

	if ( !readable ( address, wide ? 8 : 4 ) )
		return false;

	value = word ( address, wide );

	return true;

}

bool loader::crash_view::name ( uint64_t address, base::text& out, int32_t limit ) const {

	wchar_t buffer [ 512 ];
	int32_t length = 0;
	int32_t room = base::min ( limit, 511 );

	while ( length < room ) {

		uint8_t c = 0;

		if ( !bytes ( address + static_cast < uint64_t > ( length ), &c, 1 ) || !c )
			break;

		buffer [ length++ ] = static_cast < wchar_t > ( c );

	}

	buffer [ length ] = 0;
	out.set ( buffer );

	return length > 0;

}

void loader::crash_open_view ( const binary& file, crash_view& out ) {

	out.file = &file;
	out.big = file.big_endian ( );
	out.last = -1;

}