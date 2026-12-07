#include "plugins/materials/tools/save/save.h"
#include "plugins/shared/disk/disk.h"
#include "base/strings/strings.h"

bool materials::material_output_path ( const wchar_t* folder, const wchar_t* game_path, base::writer& out ) {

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

bool materials::save_material_to ( const assets::editable_doc& doc, const wchar_t* path ) {

	base::list < uint8_t > bytes;

	return assets::save_editable_doc ( doc, bytes ) && disk::write_bytes ( path, bytes );

}

bool materials::verify_saved_material ( const assets::editable_doc& doc, const wchar_t* path, assets::editable_compare& compared ) {

	base::list < uint8_t > bytes;
	assets::editable_doc again;

	return disk::read_bytes_from_disk ( path, bytes ) && assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), again ) && assets::compare_editable_docs ( doc, again, compared );

}

bool materials::editor::material_save ( const wchar_t* folder ) {

	base::writer path;

	if ( !material_open || !material_output_path ( folder, material.path.get ( ), path ) ) {

		material_save_note = base::text ( L"Choose a folder to save into." );

		return false;

	}

	assets::editable_compare compared;

	if ( !save_material_to ( material, path.text ( ) ) ) {

		material_save_note = base::text ( L"The file could not be written. Check that the folder can be created." );

		return false;

	}

	bool same = verify_saved_material ( material, path.text ( ), compared );

	material_save_note = base::text ( same ? base::writer ( ).add ( L"Saved and reloaded identically: " ).add ( path.text ( ) ).text ( ) : L"Saved, but the reloaded file differs from the edited material." );

	return same;

}