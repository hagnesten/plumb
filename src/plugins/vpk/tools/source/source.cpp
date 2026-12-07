#include "plugins/vpk/tools/source/source.h"
#include "base/files/files.h"
#include "base/utf8/utf8.h"
#include "base/writer/writer.h"

bool vpk::browser::assets_load_source_view ( int32_t index ) {

	assets_has_source = false;
	assets_source.clear ( );
	assets_source_lines.clear ( );
	assets_source_scroll = scroller ( );
	assets_source_kind = assets::source_kind::NONE;
	assets_source_columns = 0;
	assets_source_rows.clear ( );

	if ( index < 0 || index >= assets_archive.entries.count ( ) )
		return false;

	const assets::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( index ) ];
	const uint8_t* data = assets_bytes.data ( );
	uint64_t size = static_cast < uint64_t > ( assets_bytes.count ( ) );
	bool found = assets::panorama_source ( data, size, entry.path.get ( ), assets_source_kind, assets_source );

	if ( !found && assets_is_resource && assets::keyvalues_source ( data, size, assets_source ) ) {

		assets_source_kind = assets::source_kind::KEYVALUES;
		found = true;

	}

	if ( !found && entry.kind == assets::asset_kind::TEXT ) {

		assets::append_utf8 ( data, size, assets_source );
		assets_source_kind = assets::source_kind::TEXT;
		found = true;

	}

	if ( !found )
		return false;

	assets_source_lines.push ( 0 );

	for ( int32_t i = 0; i < assets_source.count ( ); i++ )
		if ( assets_source [ static_cast < size_t > ( i ) ] == L'\n' && i + 1 < assets_source.count ( ) )
			assets_source_lines.push ( i + 1 );

	assets_has_source = true;

	return true;

}

void vpk::browser::assets_export_source ( ) {

	if ( !assets_has_source || assets_pick < 0 )
		return;

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to export into first." );

		return;

	}

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( );
	const wchar_t* leaf = path;
	base::writer target;
	base::list < char > utf8;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	target.add ( assets_folder.text ).add ( L"\\" );

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		target.add ( *at );

	target.add ( assets_source_kind == assets::source_kind::TEXT ? L"" : assets::source_kind_extension ( assets_source_kind ) );

	if ( assets_source_kind == assets::source_kind::TEXT ) {

		const wchar_t* dot = nullptr;

		for ( const wchar_t* at = leaf; *at; at++ )
			dot = *at == L'.' ? at : dot;

		target.add ( dot ? dot : L".txt" );

	}

	utf8.resize ( static_cast < size_t > ( assets_source.count ( ) ) * 4 + 16 );

	int32_t length = base::utf8_from_wide ( assets_source.data ( ), assets_source.count ( ), utf8.data ( ), utf8.count ( ) );
	bool written = length >= 0 && files::write ( target.text ( ), utf8.data ( ), length );

	assets_note.set ( written ? base::writer ( ).add ( L"Saved " ).add ( target.text ( ) ).text ( ) : L"The text could not be written. Check that the folder exists." );

}