#include "plugins/models/tools/edits/edits.h"
#include "base/strings/strings.h"

bool models::editor::model_set_value ( int32_t block, int32_t item, const wchar_t* text, const wchar_t* label ) {

	if ( !model_steps.set_value ( model, block, item, text, label ) )
		return false;

	model_rebuild ( );

	return true;

}

bool models::editor::model_undo ( ) {

	if ( !model_steps.undo ( model ) )
		return false;

	model_rebuild ( );

	return true;

}

bool models::editor::model_redo ( ) {

	if ( !model_steps.redo ( model ) )
		return false;

	model_rebuild ( );

	return true;

}

void models::editor::model_go ( int32_t at ) {

	model_steps.go ( model, at );
	model_rebuild ( );

}

void models::editor::model_rebuild ( ) {

	base::list < uint8_t > bytes;
	assets::model_mesh mesh;
	base::text problem;

	if ( assets::save_editable_doc ( model, bytes ) && assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) ) {

		model_mesh = static_cast < assets::model_mesh&& > ( mesh );
		model_mesh_revision++;
		model_load_animations ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) );
		model_anim_frame = -1;

	}

	model_problem = problem;
	model_spans_ready = false;
	model_edit_revision++;
	model_edit_time = clock;

	base::text picked_name;
	assets::outline_kind picked_kind = assets::outline_kind::GROUP;

	if ( outline_pick >= 0 && outline_pick < model_outline.count ( ) ) {

		picked_name = model_outline [ static_cast < size_t > ( outline_pick ) ].name;
		picked_kind = model_outline [ static_cast < size_t > ( outline_pick ) ].kind;

	}

	assets::build_model_outline ( model, model_mesh, model_outline );
	outline_pick = -1;

	for ( int32_t r = 0; r < model_outline.count ( ) && picked_name.get ( ); r++ )
		if ( model_outline [ static_cast < size_t > ( r ) ].kind == picked_kind && base::same_text ( model_outline [ static_cast < size_t > ( r ) ].name.get ( ), picked_name.get ( ) ) && outline_pick < 0 )
			outline_pick = r;

	model_overlay_pick = -2;
	redraw ( 2 );

}