#include "ui/tools/analysis/idadb/idadb.h"
#include "loader/idb/database/database.h"
#include "loader/idb/locate/locate.h"
#include "loader/idb/functions/functions.h"
#include "decompiler/prototypes/prototypes.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

uint64_t ui::ida_delta ( const loader::binary& file, const loader::idb::database& data ) {

	bool image = file.type == loader::format::PE32 || file.type == loader::format::PE64;

	if ( !image || !data.image_base )
		return 0;

	return file.base - data.image_base;

}

bool ui::ida_slot ( const base::list < uint64_t >& slots, uint64_t address ) {

	int32_t low = 0;
	int32_t high = slots.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t value = slots [ static_cast < size_t > ( middle ) ];

		if ( value == address )
			return true;

		if ( value < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return false;

}

void ui::ida_merge ( const base::list < loader::idb::comment_entry >& items, uint64_t delta, base::list < user_name >& out ) {

	for ( const loader::idb::comment_entry& item : items ) {

		uint64_t address = item.address + delta;

		if ( !out.empty ( ) && out.back ( ).address == address ) {

			base::list < wchar_t > joined;

			for ( const wchar_t* at = out.back ( ).text.get ( ); *at; at++ )
				joined.push ( *at );

			joined.push ( L'\n' );

			for ( const wchar_t* at = item.text.get ( ); *at; at++ )
				joined.push ( *at );

			joined.push ( 0 );
			out.back ( ).text.set ( joined.data ( ) );

			continue;

		}

		user_name& made = out.emplace ( );

		made.address = address;
		made.text.set ( item.text.get ( ) );

	}

}

int32_t ui::app::apply_ida_database ( const loader::idb::database& data, const wchar_t* path ) {

	uint64_t delta = ida_delta ( file, data );
	base::list < uint64_t > slots;

	for ( const loader::import& item : file.imports )
		slots.push ( item.slot );

	base::sort ( slots.data ( ), slots.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	int32_t names_added = 0;
	int32_t automatic = 0;
	int32_t slot_names = 0;

	for ( const loader::idb::name_entry& item : data.names ) {

		if ( item.automatic && loader::idb::function_starting ( data, item.address ) < 0 ) {

			automatic++;

			continue;

		}

		uint64_t address = item.address + delta;

		if ( ida_slot ( slots, address ) ) {

			slot_names++;

			continue;

		}

		names_added += import_note ( renamed, address, item.text.get ( ) ) ? 1 : 0;

	}

	base::list < user_name > merged;
	int32_t comments_added = 0;
	int32_t notes_added = 0;

	ida_merge ( data.comments, delta, merged );

	for ( const user_name& item : merged )
		comments_added += import_note ( comments, item.address, item.text.get ( ) ) ? 1 : 0;

	merged.clear ( );
	ida_merge ( data.function_comments, delta, merged );

	for ( const user_name& item : merged )
		notes_added += import_note ( notes, item.address, item.text.get ( ) ) ? 1 : 0;

	int32_t types_added = 0;
	int32_t types_refused = 0;

	for ( const loader::idb::prototype_entry& item : data.prototypes ) {

		decompiler::c_prototype parsed;
		base::writer problem;

		if ( !decompiler::parse_prototype ( item.text.get ( ), file.wide ( ), parsed, problem ) ) {

			types_refused++;

			continue;

		}

		types_added += import_note ( prototypes, item.address + delta, item.text.get ( ) ) ? 1 : 0;

	}

	int32_t structs_added = 0;

	for ( const loader::idb::struct_entry& item : data.structs ) {

		if ( item.name.empty ( ) || struct_named ( item.name.get ( ) ) >= 0 )
			continue;

		user_struct& made = structs.emplace ( );

		made.name.set ( item.name.get ( ) );

		for ( const loader::idb::member_entry& member : item.members ) {

			user_field& field = made.fields.emplace ( );

			field.offset = static_cast < int32_t > ( member.offset );
			field.size = static_cast < int32_t > ( member.size ? member.size : 1 );
			field.name.set ( member.name.empty ( ) ? L"field" : member.name.get ( ) );
			field.type.set ( member.type.empty ( ) ? L"char" : member.type.get ( ) );

		}

		structs_added++;

	}

	base::list < uint64_t > known;

	for ( const loader::symbol& item : file.functions )
		known.push ( item.address );

	base::sort ( known.data ( ), known.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	int32_t seeded = 0;

	for ( const loader::idb::function_entry& item : data.functions ) {

		uint64_t address = item.start + delta;

		if ( file.section_at ( address ) < 0 || ida_slot ( known, address ) )
			continue;

		loader::symbol& made = file.functions.emplace ( );

		made.address = address;
		made.type = loader::symbol_kind::DEBUG;
		seeded++;

	}

	int32_t placed = 0;

	for ( const loader::idb::segment_entry& item : data.segments )
		placed += file.section_at ( item.start + delta ) >= 0 ? 1 : 0;

	int32_t total = names_added + comments_added + notes_added + types_added + structs_added;

	if ( total || seeded ) {

		names_revision++;
		annotation_revision++;
		code_cache.clear ( );
		refresh_filter ( panel::FUNCTIONS );
		refresh_filter ( panel::STRUCTS );
		changed ( );

	}

	base::writer line;

	line.add ( L"Imported from the IDA database " ).add ( path ).add ( L": " ).grouped ( static_cast < uint64_t > ( names_added ) ).add ( L" names, " ).grouped ( static_cast < uint64_t > ( comments_added ) ).add ( L" comments, " ).grouped ( static_cast < uint64_t > ( notes_added ) ).add ( L" function comments, " ).grouped ( static_cast < uint64_t > ( types_added ) ).add ( L" prototypes, " ).grouped ( static_cast < uint64_t > ( structs_added ) ).add ( L" structures and " ).grouped ( static_cast < uint64_t > ( seeded ) ).add ( L" function starts." );
	log ( total || seeded ? log_kind::GOOD : log_kind::WARN, line.text ( ) );
	line.clear ( );
	line.add ( L"IDA database: " ).grouped ( static_cast < uint64_t > ( data.functions.count ( ) ) ).add ( L" functions, " ).number ( placed ).add ( L" of " ).number ( data.segments.count ( ) ).add ( L" segments land in this file's sections, " ).grouped ( static_cast < uint64_t > ( automatic ) ).add ( L" IDA auto names and " ).grouped ( static_cast < uint64_t > ( slot_names ) ).add ( L" import slot names left to Plumb, " ).number ( types_refused ).add ( L" prototypes Plumb couldn't parse, " ).number ( data.enums.count ( ) ).add ( L" enums and " ).grouped ( static_cast < uint64_t > ( data.local_types.count ( ) ) ).add ( L" local types not applied." );

	if ( delta )
		line.add ( L" Rebased by 0x" ).hex ( delta ).add ( L"." );

	log ( log_kind::INFO, line.text ( ) );

	for ( const base::text& note : data.notes )
		log ( log_kind::INFO, note.get ( ) );

	return total;

}

void ui::app::list_ida_database ( const loader::idb::database& data ) {

	base::writer line;

	line.add ( L"The IDA database holds " ).grouped ( static_cast < uint64_t > ( data.functions.count ( ) ) ).add ( L" functions, " ).grouped ( static_cast < uint64_t > ( data.names.count ( ) ) ).add ( L" names, " ).grouped ( static_cast < uint64_t > ( data.comments.count ( ) ) ).add ( L" comments, " ).grouped ( static_cast < uint64_t > ( data.prototypes.count ( ) ) ).add ( L" prototypes and " ).number ( data.structs.count ( ) ).add ( L" structures." );
	log ( log_kind::INFO, line.text ( ) );

	int32_t shown = 0;
	int32_t at = 0;

	for ( const loader::idb::function_entry& item : data.functions ) {

		while ( at < data.names.count ( ) && data.names [ static_cast < size_t > ( at ) ].address < item.start )
			at++;

		if ( shown >= 24 )
			break;

		line.clear ( );
		line.add ( L"  0x" ).hex ( item.start ).add ( L"  " );

		if ( at < data.names.count ( ) && data.names [ static_cast < size_t > ( at ) ].address == item.start )
			line.add ( data.names [ static_cast < size_t > ( at ) ].text.get ( ) );
		else
			line.add ( L"sub_" ).hex ( item.start );

		log ( log_kind::INFO, line.text ( ) );
		shown++;

	}

	if ( data.functions.count ( ) > shown ) {

		line.clear ( );
		line.add ( L"  ... and " ).grouped ( static_cast < uint64_t > ( data.functions.count ( ) - shown ) ).add ( L" more." );
		log ( log_kind::INFO, line.text ( ) );

	}

}

bool ui::app::open_ida_database ( const wchar_t* path, loader::idb::database& data, base::writer& binary ) {

	base::writer problem;

	if ( !loader::idb::read_database ( path, data, problem ) ) {

		log ( log_kind::FAIL, base::writer ( ).add ( L"Couldn't read the IDA database " ).add ( path ).add ( L". " ).add ( problem.text ( ) ).text ( ) );

		return false;

	}

	base::writer report;

	if ( !loader::idb::find_input ( data, path, binary, report ) ) {

		log ( log_kind::WARN, base::writer ( ).add ( report.text ( ) ).add ( L" Put the binary next to " ).add ( path ).add ( L" and open the database again." ).text ( ) );
		list_ida_database ( data );

		return false;

	}

	log ( log_kind::INFO, report.text ( ) );

	return true;

}

int32_t ui::app::import_ida_database ( const wchar_t* path ) {

	if ( !file.loaded ( ) )
		return open_file ( path ) ? 1 : -1;

	loader::idb::database data;
	base::writer problem;

	if ( !loader::idb::read_database ( path, data, problem ) ) {

		log ( log_kind::FAIL, base::writer ( ).add ( L"Couldn't read the IDA database " ).add ( path ).add ( L". " ).add ( problem.text ( ) ).text ( ) );

		return -1;

	}

	if ( loader::idb::input_match ( data, file.path.get ( ) ) == 0 )
		log ( log_kind::WARN, base::writer ( ).add ( L"The open file differs from the one the IDA database " ).add ( path ).add ( L" was made from; names may land on the wrong code." ).text ( ) );

	wait_analysis ( );
	remember_undo ( );

	int32_t seeds = file.functions.count ( );
	int32_t added = apply_ida_database ( data, path );

	if ( file.functions.count ( ) != seeds )
		reanalyze ( );

	return added;

}
