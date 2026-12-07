#include "plugins/materials/tools/document/document.h"
#include "base/strings/strings.h"

void* materials::editor::service ( const wchar_t* name ) {

	return base::same_text ( name, services::material_editor_name ) ? static_cast < services::material_editing* > ( this ) : nullptr;

}

services::archive_access* materials::editor::archive_service ( ) const {

	if ( material_archive_override )
		return material_archive_override;

	return owner ? static_cast < services::archive_access* > ( owner->service ( services::archive_name ) ) : nullptr;

}

bool materials::editor::open_material_bytes ( const uint8_t* data, uint64_t size, const wchar_t* path ) {

	assets::editable_doc loaded;
	assets::material_rows table;

	if ( !assets::load_editable_doc ( data, size, loaded ) ) {

		material_problem = base::text ( L"This file is not a Source 2 resource." );

		return false;

	}

	loaded.path = base::text ( path ? path : L"" );

	if ( !assets::build_material_rows ( loaded, table ) ) {

		material_problem = base::text ( L"This resource has no material data." );

		return false;

	}

	material = static_cast < assets::editable_doc&& > ( loaded );
	material_steps.clear ( );
	material_problem = base::text ( );
	material_save_note = base::text ( );
	material_open = true;
	param_pick = -1;
	param_edit_item = -1;
	build_preview_sphere ( material.path.get ( ), preview_mesh );
	preview_mesh_revision++;
	preview_frame_pending = true;
	material_rebuild ( );

	return true;

}

bool materials::editor::open_material_entry ( int32_t entry ) {

	sync ( );

	services::archive_access* archive = archive_service ( );
	base::list < uint8_t > bytes;

	if ( !archive || !archive->archive ( ) || entry < 0 || entry >= archive->archive ( )->entries.count ( ) || !archive->extract ( entry, bytes ) )
		return false;

	bool opened = open_material_bytes ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), archive->archive ( )->entries [ static_cast < size_t > ( entry ) ].path.get ( ) );

	if ( opened ) {

		material_alone = !binary_loaded ( );
		owner->show ( *this );

	}

	return opened;

}