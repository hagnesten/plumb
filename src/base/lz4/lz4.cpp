#include "base/lz4/lz4.h"

void base::lz4_length ( base::list < uint8_t >& out, uint32_t value ) {

	while ( value >= 255 ) {

		out.push ( 255 );
		value -= 255;

	}

	out.push ( static_cast < uint8_t > ( value ) );

}

void base::lz4_compress ( const uint8_t* data, uint32_t size, base::list < uint8_t >& out ) {

	out.clear ( );

	base::list < int32_t > table;

	table.fill ( static_cast < size_t > ( 1 << lz4_hash_bits ), -1 );

	auto read32 = [ & ] ( uint32_t at ) {

		return static_cast < uint32_t > ( data [ at ] ) | ( static_cast < uint32_t > ( data [ at + 1 ] ) << 8 ) | ( static_cast < uint32_t > ( data [ at + 2 ] ) << 16 ) | ( static_cast < uint32_t > ( data [ at + 3 ] ) << 24 );

	};

	auto hash = [ & ] ( uint32_t at ) {

		return static_cast < int32_t > ( ( read32 ( at ) * 2654435761u ) >> ( 32 - lz4_hash_bits ) );

	};

	uint32_t anchor = 0;
	uint32_t at = 0;
	uint32_t limit = size > static_cast < uint32_t > ( lz4_match_guard ) ? size - lz4_match_guard : 0;
	uint32_t end_literals = size > static_cast < uint32_t > ( lz4_last_literals ) ? size - lz4_last_literals : 0;

	auto emit = [ & ] ( uint32_t literal_end, uint32_t offset, uint32_t match_length, bool last ) {

		uint32_t literals = literal_end - anchor;
		uint32_t token_match = last ? 0 : match_length - lz4_min_match;
		uint8_t token = static_cast < uint8_t > ( ( literals >= 15 ? 15 : literals ) << 4 | ( last ? 0 : ( token_match >= 15 ? 15 : token_match ) ) );

		out.push ( token );

		if ( literals >= 15 )
			lz4_length ( out, literals - 15 );

		for ( uint32_t i = anchor; i < literal_end; i++ )
			out.push ( data [ i ] );

		if ( last )
			return;

		out.push ( static_cast < uint8_t > ( offset & 0xFF ) );
		out.push ( static_cast < uint8_t > ( offset >> 8 ) );

		if ( token_match >= 15 )
			lz4_length ( out, token_match - 15 );

	};

	while ( at < limit ) {

		int32_t slot = hash ( at );
		int32_t candidate = table [ static_cast < size_t > ( slot ) ];

		table [ static_cast < size_t > ( slot ) ] = static_cast < int32_t > ( at );

		if ( candidate < 0 || at - static_cast < uint32_t > ( candidate ) > lz4_max_offset || read32 ( static_cast < uint32_t > ( candidate ) ) != read32 ( at ) ) {

			at++;

			continue;

		}

		uint32_t from = static_cast < uint32_t > ( candidate );
		uint32_t length = lz4_min_match;

		while ( at + length < end_literals && data [ from + length ] == data [ at + length ] )
			length++;

		while ( at > anchor && from > 0 && data [ at - 1 ] == data [ from - 1 ] ) {

			at--;
			from--;
			length++;

		}

		emit ( at, at - from, length, false );
		at += length;
		anchor = at;

		if ( at >= 2 && at - 2 < limit )
			table [ static_cast < size_t > ( hash ( at - 2 ) ) ] = static_cast < int32_t > ( at - 2 );

	}

	emit ( size, 0, 0, true );

}