#include "loader/idb/database/database.h"
#include "loader/idb/header/header.h"
#include "loader/idb/btree/btree.h"
#include "loader/idb/flags/flags.h"
#include "loader/idb/library/library.h"
#include "loader/idb/names/names.h"
#include "loader/idb/functions/functions.h"
#include "loader/idb/segments/segments.h"
#include "loader/idb/structs/structs.h"
#include "loader/idb/netnode/netnode.h"
#include "loader/idb/types/types.h"
#include "platform/files/files.h"

bool loader::idb::read_parts ( database& out, const uint8_t* index, uint64_t index_size, const uint8_t* flags, uint64_t flags_size, const uint8_t* types, uint64_t types_size, base::writer& problem ) {

	out.node_base = out.wide ? 0xFF00000000000000ull : 0xFF000000ull;

	if ( !read_tree ( index, index_size, out.index, problem ) )
		return false;

	base::writer quiet;

	if ( flags ) {

		if ( read_flags ( flags, flags_size, out.wide, out.flags, quiet ) )
			out.has_flags = true;
		else
			out.notes.emplace ( ).set ( base::writer ( ).add ( L"ID1 flags weren't read: " ).add ( quiet.text ( ) ).text ( ) );

	}

	quiet.clear ( );

	if ( types ) {

		if ( !read_library ( types, types_size, out, quiet ) )
			out.notes.emplace ( ).set ( base::writer ( ).add ( L"Local types weren't read: " ).add ( quiet.text ( ) ).text ( ) );
		else if ( quiet.size ( ) )
			out.notes.emplace ( ).set ( quiet.text ( ) );

	}

	read_root ( out );
	read_addresses ( out );
	read_functions ( out );
	read_prototypes ( out );
	read_segments ( out );
	read_structs ( out );
	read_enums ( out );
	describe_locals ( out );

	return true;

}

bool loader::idb::read_database ( const uint8_t* data, uint64_t size, database& out, base::writer& problem ) {

	out = database ( );

	if ( !read_header ( data, size, out.header, problem ) )
		return false;

	out.wide = out.header.wide;
	checksum_notes ( out.header, out.notes );

	base::list < uint8_t > index;
	base::list < uint8_t > flags;
	base::list < uint8_t > types;
	base::writer quiet;

	if ( !read_section ( data, size, out.header.sections [ static_cast < int32_t > ( section_kind::ID0 ) ], index, problem ) )
		return false;

	section_entry& flag_entry = out.header.sections [ static_cast < int32_t > ( section_kind::ID1 ) ];
	section_entry& type_entry = out.header.sections [ static_cast < int32_t > ( section_kind::TYPES ) ];
	bool has_flags = flag_entry.present && read_section ( data, size, flag_entry, flags, quiet );
	bool has_types = type_entry.present && read_section ( data, size, type_entry, types, quiet );

	if ( quiet.size ( ) )
		out.notes.emplace ( ).set ( quiet.text ( ) );

	return read_parts ( out, index.data ( ), index.size ( ), has_flags ? flags.data ( ) : nullptr, flags.size ( ), has_types ? types.data ( ) : nullptr, types.size ( ), problem );

}

bool loader::idb::read_unpacked ( const wchar_t* path, database& out, base::writer& problem ) {

	out = database ( );

	platform::mapping index;

	if ( !platform::map_file ( path, false, index ) ) {

		problem.add ( L"Couldn't open " ).add ( path ).add ( L"." );

		return false;

	}

	base::writer stem;
	int32_t length = 0;

	while ( path [ length ] )
		length++;

	for ( int32_t i = 0; i < length - 4; i++ )
		stem.add ( path [ i ] );

	platform::mapping flags;
	platform::mapping types;
	bool has_flags = platform::map_file ( base::writer ( ).add ( stem.text ( ) ).add ( L".id1" ).text ( ), false, flags );
	bool has_types = platform::map_file ( base::writer ( ).add ( stem.text ( ) ).add ( L".til" ).text ( ), false, types );

	out.header.magic [ 0 ] = 'I';
	out.header.magic [ 1 ] = 'D';
	out.header.magic [ 2 ] = '0';
	out.header.version = 0;
	out.notes.emplace ( ).set ( L"Read from unpacked database files (.id0, .id1, .til); IDA is still running or didn't pack the database." );

	bool good = read_tree ( index.data, index.size, out.index, problem );

	if ( good ) {

		uint8_t key [ 10 ] = { '$', ' ', 'M', 'A', 'X', ' ', 'N', 'O', 'D', 'E' };
		int32_t found = find_record ( out.index, key, 10 );

		out.wide = found < 0 || out.index.records [ static_cast < size_t > ( found ) ].value_size == 8;
		out.header.wide = out.wide;
		out.index = tree ( );
		good = read_parts ( out, index.data, index.size, has_flags ? flags.data : nullptr, flags.size, has_types ? types.data : nullptr, types.size, problem );

	}

	if ( has_flags )
		platform::unmap_file ( flags );

	if ( has_types )
		platform::unmap_file ( types );

	platform::unmap_file ( index );

	return good;

}

bool loader::idb::read_database ( const wchar_t* path, database& out, base::writer& problem ) {

	if ( is_unpacked_file ( path ) )
		return read_unpacked ( path, out, problem );

	platform::mapping view;

	if ( !platform::map_file ( path, false, view ) ) {

		problem.add ( L"Couldn't open " ).add ( path ).add ( L"." );

		return false;

	}

	bool good = read_database ( view.data, view.size, out, problem );

	platform::unmap_file ( view );

	return good;

}
