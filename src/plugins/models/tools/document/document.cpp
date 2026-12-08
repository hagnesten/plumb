#include "plugins/models/tools/document/document.h"
#include "base/strings/strings.h"

void* models::editor::service ( const wchar_t* name ) {

	return base::same_text ( name, services::model_editor_name ) ? static_cast < services::model_editing* > ( this ) : nullptr;

}

services::archive_access* models::editor::archive_service ( ) const {

	if ( model_archive_override )
		return model_archive_override;

	return owner ? static_cast < services::archive_access* > ( owner->service ( services::archive_name ) ) : nullptr;

}

bool models::editor::open_model_bytes ( const uint8_t* data, uint64_t size, const wchar_t* path ) {

	assets::editable_doc loaded;
	assets::model_mesh mesh;
	base::text problem;

	if ( !assets::load_editable_doc ( data, size, loaded ) ) {

		model_problem = base::text ( L"This file is not a Source 2 resource." );

		return false;

	}

	assets::load_vmdl ( data, size, mesh, problem );
	loaded.path = base::text ( path ? path : L"" );
	model_original = loaded;
	model = static_cast < assets::editable_doc&& > ( loaded );
	model_mesh = static_cast < assets::model_mesh&& > ( mesh );
	model_problem = problem;
	model_steps.clear ( );
	model_ab = assets::editable_doc ( );
	model_ab_steps.clear ( );
	model_ab_set = false;
	model_ab_showing = false;
	model_autosaved_revision = model_edit_revision;
	model_save_note = base::text ( );
	model_stop_effect ( );
	model_selection.clear ( );
	model_spans_ready = false;
	model_open = true;
	outline_pick = -1;
	model_pick_animation ( -1 );
	model_anim_row = -1;
	model_load_animations ( data, size );
	assets::build_model_outline ( model, model_mesh, model_outline );
	model_stage.forget ( );
	model_mesh_revision++;
	model_overlay_pick = -2;
	model_frame_pending = true;
	redraw ( 2 );

	return true;

}

bool models::editor::open_model_entry ( int32_t entry ) {

	sync ( );

	services::archive_access* archive = archive_service ( );
	base::list < uint8_t > bytes;

	if ( !archive || !archive->archive ( ) || entry < 0 || entry >= archive->archive ( )->entries.count ( ) || !archive->extract ( entry, bytes ) )
		return false;

	bool opened = open_model_bytes ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), archive->archive ( )->entries [ static_cast < size_t > ( entry ) ].path.get ( ) );

	if ( opened ) {

		model_alone = !binary_loaded ( );
		owner->show ( *this );

	}

	return opened;

}