#include "plugins/models/tools/autosave/autosave.h"
#include "plugins/models/tools/panes/panes.h"
#include "plugins/shared/disk/disk.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/strings/strings.h"

void models::autosave_note_path ( const wchar_t* path, base::writer& out ) {

	const wchar_t* dot = nullptr;

	for ( const wchar_t* at = path; at && *at; at++ ) {

		if ( *at == L'.' )
			dot = at;
		else if ( *at == L'\\' || *at == L'/' )
			dot = nullptr;

	}

	for ( const wchar_t* at = path; at && *at && at != dot; at++ ) {

		const wchar_t one [ 2 ] = { *at, 0 };

		out.add ( one );

	}

	out.add ( L".txt" );

}

bool models::editor::model_autosave_file ( base::writer& out ) const {

	wchar_t folder [ autosave_path_room ] = { };

	if ( model_headless ( ) || !platform::settings_folder ( folder, autosave_path_room ) )
		return false;

	base::writer path;

	path.add ( folder ).add ( L"\\model-autosave.vmdl_c" );
	disk::native_path ( path.text ( ), out );

	return true;

}

bool models::editor::model_autosave ( const wchar_t* path, base::writer& note ) {

	if ( !model_open ) {

		note.add ( L"No model is open." );

		return false;

	}

	base::writer target;

	if ( path && *path )
		target.add ( path );
	else if ( !model_autosave_file ( target ) ) {

		note.add ( L"Autosave is off in headless runs; give a file." );

		return false;

	}

	base::list < uint8_t > bytes;
	base::list < uint8_t > game_path;
	base::writer side;

	autosave_note_path ( target.text ( ), side );

	for ( const wchar_t* at = model.path.get ( ); at && *at; at++ )
		game_path.push ( static_cast < uint8_t > ( *at < 128 ? *at : L'_' ) );

	if ( !assets::save_editable_doc ( model, bytes ) || !disk::write_bytes ( target.text ( ), bytes ) || !disk::write_bytes ( side.text ( ), game_path ) ) {

		note.add ( L"Could not write " ).add ( target.text ( ) );

		return false;

	}

	model_autosaved_revision = model_edit_revision;
	note.add ( L"Autosaved " ).add ( model.path.get ( ) ).add ( L" to " ).add ( target.text ( ) );

	return true;

}

bool models::editor::model_restore ( const wchar_t* path, base::writer& note ) {

	base::writer source;

	if ( path && *path )
		source.add ( path );
	else if ( !model_autosave_file ( source ) ) {

		note.add ( L"Give the autosave file to restore." );

		return false;

	}

	base::list < uint8_t > bytes;
	base::list < char > game_path;
	base::writer side;
	base::writer name;

	autosave_note_path ( source.text ( ), side );

	if ( !disk::read_bytes_from_disk ( source.text ( ), bytes ) || bytes.empty ( ) ) {

		note.add ( L"No autosave at " ).add ( source.text ( ) );

		return false;

	}

	if ( files::read_limited ( side.text ( ), game_path, autosave_path_room ) )
		for ( int32_t k = 0; k < game_path.count ( ) && game_path [ static_cast < size_t > ( k ) ]; k++ ) {

			const wchar_t one [ 2 ] = { static_cast < wchar_t > ( static_cast < uint8_t > ( game_path [ static_cast < size_t > ( k ) ] ) ), 0 };

			name.add ( one );

		}

	if ( !open_model_bytes ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), *name.text ( ) ? name.text ( ) : source.text ( ) ) ) {

		note.add ( L"The autosave is not a model." );

		return false;

	}

	note.add ( L"Restored " ).add ( model.path.get ( ) ).add ( L" from " ).add ( source.text ( ) );

	return true;

}

void models::editor::model_autosave_tick ( ) {

	if ( !model_open || model_edit_revision == model_autosaved_revision || clock < model_edit_time + autosave_delay || mouse_down )
		return;

	base::writer target;
	base::writer note;

	if ( !model_autosave_file ( target ) ) {

		model_autosaved_revision = model_edit_revision;

		return;

	}

	model_autosave ( target.text ( ), note );
	model_autosaved_revision = model_edit_revision;

}

bool models::editor::model_ab_op ( const wchar_t* op, base::writer& note ) {

	if ( !model_open ) {

		note.add ( L"No model is open." );

		return false;

	}

	if ( base::same_text ( op, L"mark" ) ) {

		model_ab = model;
		model_ab_steps = model_steps;
		model_ab_set = true;
		model_ab_showing = false;
		note.add ( L"Marked this state as B; swap to compare." );

		return true;

	}

	if ( base::same_text ( op, L"clear" ) ) {

		model_ab = assets::editable_doc ( );
		model_ab_steps.clear ( );
		model_ab_set = false;
		model_ab_showing = false;
		note.add ( L"Cleared B." );

		return true;

	}

	if ( !base::same_text ( op, L"swap" ) ) {

		note.add ( L"Use mark, swap or clear." );

		return false;

	}

	if ( !model_ab_set ) {

		note.add ( L"Mark a state first." );

		return false;

	}

	assets::editable_doc held = static_cast < assets::editable_doc&& > ( model );
	doc_history::history held_steps = static_cast < doc_history::history&& > ( model_steps );

	model = static_cast < assets::editable_doc&& > ( model_ab );
	model_steps = static_cast < doc_history::history&& > ( model_ab_steps );
	model_ab = static_cast < assets::editable_doc&& > ( held );
	model_ab_steps = static_cast < doc_history::history&& > ( held_steps );
	model_ab_showing = !model_ab_showing;
	model_rebuild ( );
	note.add ( L"Showing " ).add ( model_ab_showing ? L"B" : L"A" ).add ( L", " ).number ( model_steps.steps.count ( ) ).add ( L" steps of its own history" );

	return true;

}