#include "plugins/models/tools/save/save.h"
#include "plugins/shared/disk/disk.h"
#include "base/strings/strings.h"

bool models::model_output_path ( const wchar_t* folder, const wchar_t* game_path, base::writer& out ) {

	if ( !folder || !*folder || !game_path || !*game_path )
		return false;

	const wchar_t* rooted = disk::game_path_start ( game_path );

	out.add ( folder );

	if ( !base::ends_with_folded ( folder, L"\\" ) && !base::ends_with_folded ( folder, L"/" ) )
		out.add ( L"\\" );

	out.add ( rooted ? rooted : game_path );

	if ( !base::ends_with_folded ( game_path, L"_c" ) )
		out.add ( L"_c" );

	return true;

}

bool models::save_model_to ( const assets::model_doc& doc, const wchar_t* path ) {

	base::list < uint8_t > bytes;

	return assets::save_model_doc ( doc, bytes ) && disk::write_bytes ( path, bytes );

}

bool models::verify_saved_model ( const assets::model_doc& doc, const wchar_t* path, assets::model_compare& compared ) {

	base::list < uint8_t > bytes;
	assets::model_doc again;

	return disk::read_bytes_from_disk ( path, bytes ) && assets::load_model_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), again ) && assets::compare_model_docs ( doc, again, compared );

}

bool models::editor::model_save ( const wchar_t* folder ) {

	base::writer path;

	if ( !model_open || !model_output_path ( folder, model.path.get ( ), path ) ) {

		model_save_note = base::text ( L"Choose a folder to save into." );

		return false;

	}

	assets::model_compare compared;

	if ( !save_model_to ( model, path.text ( ) ) ) {

		model_save_note = base::text ( L"The file could not be written. Check that the folder can be created." );

		return false;

	}

	bool same = verify_saved_model ( model, path.text ( ), compared );

	model_save_note = base::text ( same ? base::writer ( ).add ( L"Saved and reloaded identically: " ).add ( path.text ( ) ).text ( ) : L"Saved, but the reloaded file differs from the edited model." );

	return same;

}