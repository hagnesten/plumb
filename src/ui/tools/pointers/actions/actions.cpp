#include "ui/tools/pointers/actions/actions.h"
#include "gauge/anchors/anchors.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"

void ui::app::pointers_command ( const wchar_t* rest ) {

	const wchar_t* at = rest;

	while ( *at == L' ' )
		at++;

	const wchar_t* verb = at;

	while ( *at && *at != L' ' )
		at++;

	int32_t verb_length = static_cast < int32_t > ( at - verb );

	while ( *at == L' ' )
		at++;

	if ( base::starts_with ( verb, verb_length, L"anchor" ) && verb_length == 6 )
		pointers_anchor ( );
	else if ( base::starts_with ( verb, verb_length, L"update" ) && verb_length == 6 )
		pointers_update ( );
	else if ( base::starts_with ( verb, verb_length, L"export" ) && verb_length == 6 && *at )
		pointers_export ( at );
	else if ( base::starts_with ( verb, verb_length, L"import" ) && verb_length == 6 && *at )
		pointers_import ( at );
	else
		log ( log_kind::WARN, L"pointers anchor, pointers update, pointers export <file> or pointers import <file>" );

}

bool ui::app::pointers_anchor ( ) {

	if ( !db || !analysis_applied ) {

		log ( log_kind::WARN, L"Pointer anchors need the open file to be analyzed first." );

		return false;

	}

	int32_t made = 0;
	int32_t tried = 0;

	for ( gauge::watch_entry& entry : gauge_entries ) {

		if ( !entry.pointer || base::compare_folded ( entry.module.get ( ), file.name.get ( ) ) != 0 )
			continue;

		tried++;

		gauge::anchor_set set;

		if ( !gauge::build_anchors ( *db, file, entry.path, set ) ) {

			log ( log_kind::WARN, base::writer ( ).add ( L"No code found that walks " ).add ( entry.description.empty ( ) ? L"a pointer path" : entry.description.get ( ) ).add ( L" in this file." ).text ( ) );

			continue;

		}

		base::writer text;

		gauge::format_anchors ( set, text );
		entry.anchors.set ( text.text ( ) );
		made++;

		log ( log_kind::GOOD, base::writer ( ).add ( entry.description.empty ( ) ? L"Pointer path" : entry.description.get ( ) ).add ( L" is now tied to " ).number ( set.count ).add ( set.count == 1 ? L" piece of code." : L" pieces of code." ).text ( ) );

	}

	if ( !tried ) {

		log ( log_kind::WARN, L"Add a pointer path from this file to the Address list first." );

		return false;

	}

	if ( made )
		changed ( );

	return made > 0;

}

void ui::app::pointers_update ( ) {

	if ( !file.loaded ( ) ) {

		log ( log_kind::WARN, L"Open the new build first." );

		return;

	}

	int32_t checked = 0;
	int32_t moved = 0;
	int32_t broken = 0;

	remember_undo ( );

	for ( gauge::watch_entry& entry : gauge_entries ) {

		gauge::anchor_set set;

		if ( !entry.pointer || entry.anchors.empty ( ) || !gauge::parse_anchors ( entry.anchors.get ( ), set ) )
			continue;

		gauge::anchor_result result;
		base::writer line;

		gauge::resolve_anchors ( file, set, entry.path, result );
		gauge::describe_result ( entry.path, result, line );
		checked++;

		const wchar_t* name = entry.description.empty ( ) ? L"Pointer path" : entry.description.get ( );

		if ( result.state == gauge::anchor_state::MOVED ) {

			entry.path.offset = result.offset;

			for ( int32_t d = 0; d < entry.path.depth; d++ )
				entry.path.offsets [ d ] = result.offsets [ d ];

			entry.module.set ( file.name.get ( ) );
			moved++;
			log ( log_kind::GOOD, base::writer ( ).add ( name ).add ( L": " ).add ( line.text ( ) ).text ( ) );

		} else if ( result.state == gauge::anchor_state::SAME )
			log ( log_kind::INFO, base::writer ( ).add ( name ).add ( L": unchanged" ).text ( ) );
		else {

			broken++;
			log ( log_kind::WARN, base::writer ( ).add ( name ).add ( L": " ).add ( line.text ( ) ).text ( ) );

		}

	}

	if ( !checked ) {

		log ( log_kind::WARN, L"No pointer path in the Address list has anchors. Use pointers anchor on the old build first." );

		return;

	}

	changed ( );
	log ( broken ? log_kind::WARN : log_kind::GOOD, base::writer ( ).number ( checked ).add ( L" pointer paths checked, " ).number ( moved ).add ( L" updated, " ).number ( broken ).add ( L" broken." ).text ( ) );

}

bool ui::app::pointers_export ( const wchar_t* path ) {

	base::list < char > out;
	char utf8 [ 4000 ];
	int32_t written = 0;

	for ( const gauge::watch_entry& entry : gauge_entries ) {

		if ( !entry.pointer )
			continue;

		base::writer line;

		line.add ( L"watch " ).hex ( entry.address ).add ( L" " );
		gauge::watch_line ( entry, line );

		int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 3998 );

		for ( int32_t i = 0; i < length; i++ )
			out.push ( utf8 [ i ] == '\n' ? ' ' : utf8 [ i ] );

		out.push ( '\n' );
		written++;

	}

	if ( !written || !files::write ( path, out.data ( ), out.count ( ) ) ) {

		log ( log_kind::WARN, L"Nothing was written. Add pointer paths to the Address list first." );

		return false;

	}

	log ( log_kind::GOOD, base::writer ( ).add ( L"Wrote " ).number ( written ).add ( L" pointer paths to " ).add ( path ).text ( ) );

	return true;

}

bool ui::app::pointers_import ( const wchar_t* path ) {

	base::list < char > data;

	if ( !files::read ( path, data ) ) {

		log ( log_kind::WARN, L"Could not read that pointer file." );

		return false;

	}

	int32_t added = 0;
	int32_t start = 0;

	remember_undo ( );

	for ( int32_t i = 0; i <= data.count ( ); i++ ) {

		if ( i < data.count ( ) && data [ static_cast < size_t > ( i ) ] != '\n' )
			continue;

		int32_t length = i - start;

		if ( length > 6 ) {

			wchar_t wide [ 4000 ];
			int32_t made = base::wide_from_utf8 ( data.data ( ) + start, length, wide, 3999 );

			wide [ made ] = 0;

			if ( base::starts_with ( wide, made, L"watch " ) ) {

				const wchar_t* at = wide + 6;
				uint64_t address = 0;

				while ( *at && *at != L' ' ) {

					wchar_t c = *at++;
					int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( c >= L'A' && c <= L'F' ? c - L'A' + 10 : 0 ) );

					address = address * 16 + static_cast < uint64_t > ( digit );

				}

				while ( *at == L' ' )
					at++;

				gauge::watch_entry entry;

				if ( gauge::watch_parse ( address, at, entry ) ) {

					entry.module.set ( file.name.get ( ) );
					gauge_entries.push ( base::move ( entry ) );
					added++;

				}

			}

		}

		start = i + 1;

	}

	if ( !added ) {

		log ( log_kind::WARN, L"That file holds no pointer paths." );

		return false;

	}

	changed ( );
	log ( log_kind::GOOD, base::writer ( ).add ( L"Read " ).number ( added ).add ( L" pointer paths. Running the update next." ).text ( ) );
	pointers_update ( );

	return true;

}