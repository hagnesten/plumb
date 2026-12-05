#include "debugger/wire/exports/exports.h"
#include "debugger/target/memory/memory.h"
#include "debugger/core/state/state.h"
#include "base/sort/sort.h"
#include <windows.h>

base::list < debugger::export_table > debugger::export_cache;

bool debugger::export_directory ( uint64_t base, uint32_t* fields, uint32_t& table, uint32_t& table_size ) {

	uint8_t header [ 0x400 ] = { };

	if ( !read_memory ( base, header, sizeof ( header ) ) || header [ 0 ] != 'M' || header [ 1 ] != 'Z' )
		return false;

	uint32_t pe = 0;

	__builtin_memcpy ( &pe, header + 0x3C, 4 );

	if ( pe + 0x18 + 0x78 > sizeof ( header ) || header [ pe ] != 'P' || header [ pe + 1 ] != 'E' )
		return false;

	uint16_t magic = 0;

	__builtin_memcpy ( &magic, header + pe + 0x18, 2 );

	uint32_t directory = pe + 0x18 + ( magic == 0x20B ? 0x70 : 0x60 );

	__builtin_memcpy ( &table, header + directory, 4 );
	__builtin_memcpy ( &table_size, header + directory + 4, 4 );

	return table && table_size >= 40 && read_memory ( base + table, fields, 40 ) && fields [ 5 ] && fields [ 5 ] <= 100000 && fields [ 6 ] <= 100000;

}

uint64_t debugger::remote_export ( uint64_t base, const char* name ) {

	uint32_t exports [ 10 ] = { };
	uint32_t table = 0;
	uint32_t table_size = 0;

	if ( !export_directory ( base, exports, table, table_size ) || !exports [ 6 ] )
		return 0;

	uint32_t functions = exports [ 5 ];
	uint32_t names = exports [ 6 ];
	base::list < uint32_t > name_rvas;

	name_rvas.resize ( names );

	if ( !read_memory ( base + exports [ 8 ], name_rvas.data ( ), names * 4ull ) )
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

			if ( !read_memory ( base + exports [ 9 ] + static_cast < uint64_t > ( middle ) * 2, &ordinal, 2 ) || ordinal >= functions )
				return 0;

			if ( !read_memory ( base + exports [ 7 ] + static_cast < uint64_t > ( ordinal ) * 4, &rva, 4 ) || !rva )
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

const debugger::export_table* debugger::exports_of ( uint64_t base ) {

	for ( const export_table& item : export_cache ) {

		if ( item.base == base )
			return &item;

	}

	export_table& made = export_cache.emplace ( );
	uint32_t exports [ 10 ] = { };
	uint32_t table = 0;
	uint32_t table_size = 0;

	made.base = base;

	if ( !export_directory ( base, exports, table, table_size ) || !exports [ 6 ] )
		return &made;

	uint32_t names = exports [ 6 ];
	base::list < uint32_t > name_rvas;
	base::list < uint16_t > ordinals;
	base::list < uint32_t > functions;

	name_rvas.resize ( names );
	ordinals.resize ( names );
	functions.resize ( exports [ 5 ] );

	if ( !read_memory ( base + exports [ 8 ], name_rvas.data ( ), names * 4ull ) || !read_memory ( base + exports [ 9 ], ordinals.data ( ), names * 2ull ) || !read_memory ( base + exports [ 7 ], functions.data ( ), exports [ 5 ] * 4ull ) )
		return &made;

	for ( uint32_t i = 0; i < names; i++ ) {

		uint16_t ordinal = ordinals [ i ];

		if ( ordinal >= exports [ 5 ] )
			continue;

		uint32_t rva = functions [ ordinal ];

		if ( !rva || ( rva >= table && rva < table + table_size ) )
			continue;

		char text [ 128 ] = { };

		if ( !read_memory ( base + name_rvas [ i ], text, 127 ) ) {

			for ( int32_t k = 0; k < 127; k++ ) {

				if ( !read_memory ( base + name_rvas [ i ] + k, text + k, 1 ) || !text [ k ] )
					break;

			}

		}

		text [ 127 ] = 0;

		wchar_t wide [ 128 ];
		int32_t k = 0;

		for ( ; text [ k ] && k < 127; k++ )
			wide [ k ] = static_cast < wchar_t > ( static_cast < uint8_t > ( text [ k ] ) );

		wide [ k ] = 0;

		export_entry& entry = made.entries.emplace ( );

		entry.rva = rva;
		entry.name.set ( wide );

	}

	base::sort ( made.entries.data ( ), made.entries.count ( ), [ ] ( const export_entry& a, const export_entry& b ) {

		return a.rva < b.rva;

	} );

	return &made;

}

bool debugger::name_frame ( uint64_t address, base::writer& out ) {

	module_info owner;
	bool found = false;

	AcquireSRWLockShared ( &lock );

	for ( const module_info& item : loaded ) {

		if ( address >= item.base && address < item.base + item.size ) {

			owner = item;
			found = true;

		}

	}

	ReleaseSRWLockShared ( &lock );

	if ( !found || owner.base == image_base )
		return false;

	const wchar_t* leaf = owner.path;

	for ( const wchar_t* at = owner.path; *at; at++ ) {

		if ( *at == L'\\' || *at == L'/' )
			leaf = at + 1;

	}

	out.add ( leaf );

	const export_table* table = exports_of ( owner.base );
	uint32_t rva = static_cast < uint32_t > ( address - owner.base );
	const export_entry* best = nullptr;

	if ( table ) {

		int32_t low = 0;
		int32_t high = table->entries.count ( ) - 1;

		while ( low <= high ) {

			int32_t middle = ( low + high ) / 2;

			if ( table->entries [ static_cast < size_t > ( middle ) ].rva <= rva ) {

				best = &table->entries [ static_cast < size_t > ( middle ) ];
				low = middle + 1;

			} else
				high = middle - 1;

		}

	}

	if ( best && rva - best->rva < 0x10000 ) {

		out.add ( L"!" ).add ( best->name.get ( ) );

		if ( rva != best->rva )
			out.add ( L"+" ).hex ( rva - best->rva );

	} else
		out.add ( L"+" ).hex ( rva );

	return true;

}