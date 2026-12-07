#include "ui/tools/assets/actions/actions.h"
#include "base/files/files.h"
#include "base/strings/strings.h"

void ui::app::assets_open ( const wchar_t* path ) {

	base::list < char > bytes;

	if ( !files::read_limited ( path, bytes, assets_read_limit ) ) {

		tap_note.set ( L"Could not read that file." );

		return;

	}

	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'\\' || *at == L'/' ? at + 1 : leaf;

	assets::asset_archive made;

	if ( !assets::open_archive ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) - 1 ), leaf, made ) ) {

		tap_note.set ( L"Plumb does not recognise that file as a Source VPK, Unreal pak or IoStore, or a Unity bundle." );

		return;

	}

	int32_t length = base::text_length ( path );

	if ( made.format == assets::archive_format::VPK && assets::ends_with_folded ( path, L"_dir.vpk" ) ) {

		for ( int32_t part = 0; part < assets_sibling_limit; part++ ) {

			base::writer sibling;
			base::list < char > extra;

			for ( int32_t i = 0; i < length - 8; i++ )
				sibling.add ( path [ i ] );

			sibling.add ( L"_" );

			if ( part < 100 )
				sibling.add ( L"0" );

			if ( part < 10 )
				sibling.add ( L"0" );

			sibling.number ( part ).add ( L".vpk" );

			base::list < uint8_t >& store = made.parts.emplace ( );

			if ( !files::read_limited ( sibling.text ( ), extra, assets_read_limit ) )
				break;

			for ( int32_t i = 0; i + 1 < extra.count ( ); i++ )
				store.push ( static_cast < uint8_t > ( extra [ static_cast < size_t > ( i ) ] ) );

		}

	}

	if ( made.format == assets::archive_format::IOSTORE && assets::ends_with_folded ( path, L".utoc" ) ) {

		base::writer sibling;
		base::list < char > extra;

		for ( int32_t i = 0; i < length - 5; i++ )
			sibling.add ( path [ i ] );

		sibling.add ( L".ucas" );

		if ( !files::read_limited ( sibling.text ( ), extra, assets_read_limit ) ) {

			tap_note.set ( L"The matching .ucas file is missing next to the .utoc." );

			return;

		}

		base::list < uint8_t >& store = made.parts.emplace ( );

		for ( int32_t i = 0; i + 1 < extra.count ( ); i++ )
			store.push ( static_cast < uint8_t > ( extra [ static_cast < size_t > ( i ) ] ) );

		assets::classify_entries ( made );

	}

	assets_archive = base::move ( made );
	assets_pick = -1;
	assets_previewed = -2;
	assets_kind = -1;
	assets_scroll = scroller ( );
	assets_refilter ( );
	show_view ( view::TAP, 0 );
	tap_mode = 7;
	tap_note.set ( base::writer ( ).add ( assets::format_name ( assets_archive.format ) ).add ( L", " ).number ( assets_archive.entries.count ( ) ).add ( L" files" ).text ( ) );

}

void ui::app::assets_capture ( const wchar_t* path, int32_t index ) {

	base::copy_text ( path, assets_path.text, 256 );
	assets_path.length = base::text_length ( assets_path.text );
	assets_open ( path );
	assets_select ( index );

}

void ui::app::assets_refilter ( ) {

	assets_shown.clear ( );
	assets_filter_revision = assets_filter.revision;

	for ( int32_t i = 0; i < assets_archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( i ) ];

		if ( assets_kind >= 0 && static_cast < int32_t > ( entry.kind ) != assets_kind )
			continue;

		if ( assets_filter.length && !base::contains_folded ( entry.path.get ( ), assets_filter.text ) )
			continue;

		assets_shown.push ( i );

	}

}

void ui::app::assets_select ( int32_t index ) {

	assets_pick = index;
	assets_previewed = index;
	assets_bytes.clear ( );
	assets_image = loader::picture ( );
	assets_has_sound = false;
	assets_lines.clear ( );
	assets_vertices = 0;
	assets_faces = 0;
	assets_text_scroll = scroller ( );

	if ( index < 0 || index >= assets_archive.entries.count ( ) )
		return;

	if ( !assets::extract_asset ( assets_archive, index, assets_bytes ) ) {

		tap_note.set ( L"That file could not be unpacked (unsupported compression or a missing part)." );

		return;

	}

	const uint8_t* data = assets_bytes.data ( );
	uint64_t size = static_cast < uint64_t > ( assets_bytes.count ( ) );

	if ( assets::decode_asset_image ( data, size, assets_image ) )
		return;

	assets_has_sound = assets::read_wav ( data, size, assets_sound );

	if ( !assets_has_sound )
		assets::mesh_wireframe ( data, size, assets_lines, assets_vertices, assets_faces );

}

void ui::app::assets_export ( bool everything ) {

	if ( !assets_folder.length ) {

		tap_note.set ( L"Type the folder to export into first." );

		return;

	}

	int32_t done = 0;
	int32_t first = everything ? 0 : assets_pick;
	int32_t last = everything ? assets_archive.entries.count ( ) - 1 : assets_pick;

	for ( int32_t i = first; i >= 0 && i <= last && done < assets_export_limit; i++ ) {

		base::list < uint8_t > bytes;
		base::writer path;
		const assets::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::extract_asset ( assets_archive, i, bytes ) || bytes.empty ( ) )
			continue;

		path.add ( assets_folder.text ).add ( L"\\" );

		for ( const wchar_t* at = entry.path.get ( ); *at; at++ )
			path.add ( *at == L'/' || *at == L'\\' || *at == L':' ? L'_' : *at );

		if ( files::write ( path.text ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) )
			done++;

	}

	tap_note.set ( done ? base::writer ( ).add ( L"Exported " ).number ( done ).add ( done == 1 ? L" file." : L" files." ).text ( ) : L"Nothing was exported. Check that the folder exists." );

}

void ui::app::assets_command ( const wchar_t* rest ) {

	const wchar_t* at = rest;

	while ( *at == L' ' )
		at++;

	const wchar_t* verb = at;

	while ( *at && *at != L' ' )
		at++;

	int32_t verb_length = static_cast < int32_t > ( at - verb );

	while ( *at == L' ' )
		at++;

	if ( verb_length == 4 && base::starts_with ( verb, 4, L"open" ) && *at ) {

		base::copy_text ( at, assets_path.text, 256 );
		assets_path.length = base::text_length ( assets_path.text );
		assets_open ( at );

	} else if ( verb_length == 6 && base::starts_with ( verb, 6, L"export" ) && *at ) {

		base::copy_text ( at, assets_folder.text, 256 );
		assets_folder.length = base::text_length ( assets_folder.text );
		assets_export ( true );

	} else
		log ( log_kind::WARN, L"assets open <archive> or assets export <folder>" );

}