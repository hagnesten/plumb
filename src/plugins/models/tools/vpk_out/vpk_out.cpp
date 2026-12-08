#include "plugins/models/tools/vpk_out/vpk_out.h"
#include "plugins/models/tools/save/save.h"
#include "plugins/shared/disk/disk.h"
#include "assets/model/model.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::narrow_game_path ( const wchar_t* path, base::list < char >& out ) {

	out.clear ( );

	const wchar_t* rooted = archive_relative ( path );

	for ( const wchar_t* at = rooted ? rooted : path; at && *at; at++ )
		out.push ( static_cast < char > ( *at == L'\\' ? L'/' : ( *at >= L'A' && *at <= L'Z' ? *at - L'A' + L'a' : *at ) ) );

	out.push ( 0 );

}

bool models::editor::model_save_vpk ( const wchar_t* path, base::writer& note ) {

	if ( !model_open || !path || !base::ends_with_folded ( path, L".vpk" ) ) {

		note.add ( L"Open a model and give a path ending in .vpk." );

		return false;

	}

	base::list < assets::sample_file > files;
	base::list < char > model_name;
	base::list < char > clip_name;

	narrow_game_path ( model.path.get ( ), model_name );

	assets::sample_file& made = files.emplace ( );

	made.path = model_name.data ( );

	if ( !assets::save_editable_doc ( model, made.bytes ) ) {

		note.add ( L"The model could not be saved." );

		return false;

	}

	bool clip_changed = false;

	for ( const assets::editable_block& block : model_game_doc.blocks )
		clip_changed = clip_changed || block.changed;

	if ( model_game_active && clip_changed ) {

		base::writer clip_path;

		clip_path.add ( model_game_path.get ( ) );

		if ( !base::ends_with_folded ( model_game_path.get ( ), L"_c" ) )
			clip_path.add ( L"_c" );

		narrow_game_path ( clip_path.text ( ), clip_name );

		assets::sample_file& clip = files.emplace ( );

		clip.path = clip_name.data ( );
		assets::save_editable_doc ( model_game_doc, clip.bytes );

	}

	base::list < uint8_t > bytes;
	assets::asset_archive archive;

	assets::build_vpk ( files, bytes );

	if ( !disk::write_bytes ( path, bytes ) || !assets::open_archive_view ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), L"written", archive ) || archive.entries.count ( ) != files.count ( ) ) {

		note.add ( L"The VPK could not be written or does not open again." );

		return false;

	}

	note.add ( L"Wrote " ).add ( path ).add ( L" with " ).number ( files.count ( ) ).add ( files.count ( ) == 1 ? L" file at its game path" : L" files at their game paths" );

	return true;

}