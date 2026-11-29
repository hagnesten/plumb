#include "loader/clr/image/image.h"
#include "loader/clr/metadata/metadata.h"
#include "loader/clr/names/names.h"
#include "loader/clr/references/references.h"
#include "loader/clr/debug/debug.h"
#include "base/sort/sort.h"

bool loader::clr::attach ( binary& file ) {

	if ( file.directory_count <= 14 || !file.directories [ 14 ].address )
		return false;

	model* source = new model ( );

	if ( !source->parse ( file, file.directories [ 14 ].address, file.directories [ 14 ].size ) ) {

		delete source;
		file.notes.push ( base::text ( L"The image has a CLI header, but its .NET metadata couldn't be read." ) );

		return false;

	}

	file.dotnet = source;

	bool il_only = ( source->flags & 1 ) != 0;
	base::writer line;

	line.add ( L".NET assembly for runtime " ).add ( source->version.get ( ) ).add ( L", CLI header " ).number ( source->major ).add ( L"." ).number ( source->minor ).add ( il_only ? L", IL only" : L", mixed mode" );
	line.add ( L": " ).grouped ( static_cast < uint64_t > ( source->types.count ( ) ) ).add ( L" types, " ).grouped ( static_cast < uint64_t > ( source->methods.count ( ) ) ).add ( L" methods (" ).grouped ( static_cast < uint64_t > ( source->bodies ) ).add ( L" with IL), " );
	line.grouped ( static_cast < uint64_t > ( source->fields.count ( ) ) ).add ( L" fields, " ).grouped ( static_cast < uint64_t > ( source->properties.count ( ) ) ).add ( L" properties, " ).grouped ( static_cast < uint64_t > ( source->clauses.count ( ) ) ).add ( L" exception clauses" );
	file.notes.push ( base::text ( line.text ( ) ) );

	if ( source->bad_bodies )
		file.notes.push ( base::text ( base::writer ( ).grouped ( static_cast < uint64_t > ( source->bad_bodies ) ).add ( L" method bodies have broken headers and were skipped." ).text ( ) ) );

	if ( !il_only ) {

		file.notes.push ( base::text ( L"Mixed-mode assembly: native code is analyzed as machine code, managed methods stay in the metadata." ) );

		return true;

	}

	file.arch = machine::CIL;
	file.functions.clear ( );
	file.entry = 0;

	int32_t entry = ( source->flags & 0x10 ) ? -1 : source->method_token ( source->entry_token );

	for ( int32_t index : source->by_code ) {

		const method_info& item = source->methods [ static_cast < size_t > ( index ) ];
		symbol& made = file.functions.emplace ( );
		base::writer name;

		method_title ( *source, index, name );
		made.name.set ( name.text ( ) );
		made.address = item.code;
		made.type = index == entry ? symbol_kind::ENTRY : symbol_kind::DEBUG;

	}

	if ( entry >= 0 && source->methods [ static_cast < size_t > ( entry ) ].body ) {

		base::writer name;

		file.entry = source->methods [ static_cast < size_t > ( entry ) ].code;
		method_title ( *source, entry, name );
		file.notes.push ( base::text ( base::writer ( ).add ( L"Entry point " ).add ( name.text ( ) ).text ( ) ) );

	}

	return true;

}

void loader::clr::add_strings ( binary& file ) {

	if ( !file.dotnet )
		return;

	const model& source = *file.dotnet;
	base::list < found_string > made;
	const uint8_t* start = source.data + source.user_strings.offset;
	const uint8_t* end = start + source.user_strings.size;
	const uint8_t* at = start + 1;

	while ( at < end ) {

		bool ok = true;
		uint32_t length = compressed ( at, end, ok );

		if ( !ok || length > static_cast < uint64_t > ( end - at ) )
			break;

		if ( length >= 3 ) {

			found_string& item = made.emplace ( );

			item.offset = static_cast < uint64_t > ( at - source.data );
			item.length = length / 2;
			item.wide = true;

		}

		at += length;

	}

	if ( made.empty ( ) )
		return;

	base::list < found_string > merged;
	int32_t a = 0;
	int32_t b = 0;

	merged.reserve ( file.strings.size ( ) + made.size ( ) );

	while ( a < file.strings.count ( ) || b < made.count ( ) ) {

		if ( b >= made.count ( ) || ( a < file.strings.count ( ) && file.strings [ static_cast < size_t > ( a ) ].offset < made [ static_cast < size_t > ( b ) ].offset ) ) {

			merged.push ( file.strings [ static_cast < size_t > ( a++ ) ] );

			continue;

		}

		if ( a < file.strings.count ( ) && file.strings [ static_cast < size_t > ( a ) ].offset == made [ static_cast < size_t > ( b ) ].offset )
			a++;

		merged.push ( made [ static_cast < size_t > ( b++ ) ] );

	}

	file.strings = base::move ( merged );

}

bool loader::clr::method_bodies ( const binary& file ) {

	return file.dotnet && !file.dotnet->by_code.empty ( );

}

void loader::clr::release ( binary& file ) {

	if ( file.dotnet ) {

		release_references ( *file.dotnet );
		release_debug ( *file.dotnet );

	}

	delete file.dotnet;
	file.dotnet = nullptr;

}
