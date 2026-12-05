#include "debugger/wire/exports/exports.h"
#include "debugger/target/memory/memory.h"
#include "base/list/list.h"

uint64_t debugger::remote_export ( uint64_t base, const char* name ) {

	uint8_t header [ 0x400 ] = { };

	if ( !read_memory ( base, header, sizeof ( header ) ) || header [ 0 ] != 'M' || header [ 1 ] != 'Z' )
		return 0;

	uint32_t pe = 0;

	__builtin_memcpy ( &pe, header + 0x3C, 4 );

	if ( pe + 0x18 + 0x78 > sizeof ( header ) || header [ pe ] != 'P' || header [ pe + 1 ] != 'E' )
		return 0;

	uint16_t magic = 0;

	__builtin_memcpy ( &magic, header + pe + 0x18, 2 );

	uint32_t directory = pe + 0x18 + ( magic == 0x20B ? 0x70 : 0x60 );
	uint32_t table = 0;
	uint32_t table_size = 0;

	__builtin_memcpy ( &table, header + directory, 4 );
	__builtin_memcpy ( &table_size, header + directory + 4, 4 );

	if ( !table || table_size < 40 )
		return 0;

	uint32_t exports [ 10 ] = { };

	if ( !read_memory ( base + table, exports, sizeof ( exports ) ) )
		return 0;

	uint32_t functions = exports [ 5 ];
	uint32_t names = exports [ 6 ];
	uint32_t address_table = exports [ 7 ];
	uint32_t name_table = exports [ 8 ];
	uint32_t ordinal_table = exports [ 9 ];

	if ( !names || names > 100000 || !functions || functions > 100000 )
		return 0;

	base::list < uint32_t > name_rvas;

	name_rvas.resize ( names );

	if ( !read_memory ( base + name_table, name_rvas.data ( ), names * 4ull ) )
		return 0;

	int32_t want = 0;

	while ( name [ want ] )
		want++;

	if ( want >= 95 )
		return 0;

	int32_t low = 0;
	int32_t high = static_cast < int32_t > ( names ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		char probe [ 96 ] = { };

		read_memory ( base + name_rvas [ static_cast < size_t > ( middle ) ], probe, static_cast < size_t > ( want + 1 ) );

		int32_t order = 0;

		for ( int32_t i = 0; i <= want && !order; i++ )
			order = static_cast < int32_t > ( static_cast < uint8_t > ( probe [ i ] ) ) - static_cast < int32_t > ( static_cast < uint8_t > ( name [ i ] ) );

		if ( !order ) {

			uint16_t ordinal = 0;
			uint32_t rva = 0;

			if ( !read_memory ( base + ordinal_table + static_cast < uint64_t > ( middle ) * 2, &ordinal, 2 ) || ordinal >= functions )
				return 0;

			if ( !read_memory ( base + address_table + static_cast < uint64_t > ( ordinal ) * 4, &rva, 4 ) || !rva )
				return 0;

			if ( rva >= table && rva < table + table_size )
				return 0;

			return base + rva;

		}

		if ( order < 0 )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return 0;

}