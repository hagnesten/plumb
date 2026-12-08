#include "plugins/models/views/editor/editor.h"
#include "plugins/models/views/inspector/inspector.h"
#include "plugins/models/views/browser/browser.h"
#include "base/writer/writer.h"

void models::editor::draw_model_editor ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	math::rect header ( area.x, area.y, area.w, editor_header_height );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, header.bottom ( ) - 1.0f, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::PERSON, math::vec2 ( area.x + 18.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );

	float title_w = c.text ( L"Model Editor", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK ) );

	if ( model_open ) {

		float right = header.right ( ) - 10.0f;
		float folder_w = base::min ( save_folder_width, area.w * 0.28f );
		math::rect folder_area ( right - editor_tool_button * 5.0f - 14.0f - folder_w, header.y + 4.0f, folder_w, header.h - 8.0f );

		if ( model_browsing )
			c.fill ( math::rect ( right - editor_tool_button * 5.0f - 8.0f, header.y + 4.0f, editor_tool_button, header.h - 8.0f ), metric::radius, ink ( tone::SELECT ) );

		if ( icon_button ( make_id ( "model_browse" ), math::vec2 ( right - editor_tool_button * 4.5f - 8.0f, header.center ( ).y ), editor_tool_button, icons::LIBRARY, 12.0f, model_browsing ? L"Back to the open model" : L"Browse every model in the archive" ) ) {

			model_browsing = !model_browsing;
			redraw ( 2 );

		}

		if ( icon_button ( make_id ( "model_turntable" ), math::vec2 ( right - editor_tool_button * 3.5f - 6.0f, header.center ( ).y ), editor_tool_button, icons::VIDEO, 12.0f, L"Export a 72-frame turntable as turntable.mp4 into the folder" ) && model_save_folder.text [ 0 ] ) {

			base::writer target;
			base::writer note;

			target.add ( model_save_folder.text ).add ( L"\\turntable.mp4" );
			model_turntable_begin ( target.text ( ), 72, true, note );

		}

		if ( icon_button ( make_id ( "model_save" ), math::vec2 ( right - editor_tool_button * 0.5f, header.center ( ).y ), editor_tool_button, icons::EXPORT, 12.0f, L"Save as .vmdl_c into the folder, keeping the game path, then reload and compare" ) )
			model_save ( model_save_folder.text );

		base::writer glb_path;
		const wchar_t* stem = model_game_path.get ( );

		for ( const wchar_t* at = model_game_path.get ( ); at && *at; at++ )
			stem = *at == L'/' || *at == L'\\' ? at + 1 : stem;

		glb_path.add ( model_save_folder.text ).add ( L"\\" );

		for ( const wchar_t* at = stem; at && *at && *at != L'.'; at++ ) {

			const wchar_t one [ 2 ] = { *at, 0 };

			glb_path.add ( one );

		}

		glb_path.add ( L".glb" );

		if ( icon_button ( make_id ( "model_export_gltf" ), math::vec2 ( right - editor_tool_button * 1.5f - 2.0f, header.center ( ).y ), editor_tool_button, icons::PACKAGE, 12.0f, L"Export as .glb into the folder, for Blender and other tools" ) && model_save_folder.text [ 0 ] ) {

			base::writer note;

			model_export_gltf ( glb_path.text ( ), note );
			model_save_note = base::text ( note.text ( ) );

		}

		if ( icon_button ( make_id ( "model_import_gltf" ), math::vec2 ( right - editor_tool_button * 2.5f - 4.0f, header.center ( ).y ), editor_tool_button, icons::IMPORT, 12.0f, L"Import the .glb of the same name from the folder, taking its vertex positions" ) && model_save_folder.text [ 0 ] ) {

			base::writer note;

			model_import_gltf ( glb_path.text ( ), note );
			model_save_note = base::text ( note.text ( ) );

		}

		text_field ( make_id ( "model_save_folder" ), model_save_folder, folder_area, L"Folder to save into", icons::FOLDER, render::font::SMALL );

		base::writer status;

		if ( model_save_note.get ( ) && *model_save_note.get ( ) )
			status.add ( model_save_note.get ( ) );
		else
			status.add ( model.path.get ( ) ).add ( L", " ).number ( model_mesh.vertices.count ( ) ).add ( L" vertices, " ).number ( model_mesh.bones.count ( ) ).add ( model_mesh.bones.count ( ) == 1 ? L" bone" : L" bones" );

		c.text ( status.text ( ), render::font::SMALL, math::vec2 ( area.x + 44.0f + title_w, header.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, folder_area.x - area.x - title_w - 56.0f );

	}

	math::rect body ( area.x, header.bottom ( ), area.w, area.h - editor_header_height );

	if ( !model_open || model_browsing ) {

		draw_model_browser ( body );

		return;

	}

	float outline_w = base::min ( outliner_width, body.w * 0.3f );
	float inspect_w = base::min ( inspector_width, body.w * 0.32f );
	math::rect outline_area ( body.x, body.y, outline_w, body.h );
	float history_h = base::min ( body.h * 0.3f, 200.0f );
	math::rect inspect_area ( body.right ( ) - inspect_w, body.y, inspect_w, body.h - history_h );
	math::rect history_area ( inspect_area.x, inspect_area.bottom ( ), inspect_w, history_h );
	math::rect view ( outline_area.right ( ), body.y, inspect_area.x - outline_area.right ( ), body.h );

	draw_model_outliner ( outline_area );
	draw_model_inspector ( inspect_area );
	draw_model_history ( history_area );
	draw_model_viewport ( view );

}