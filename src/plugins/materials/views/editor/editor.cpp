#include "plugins/materials/views/editor/editor.h"
#include "base/writer/writer.h"

void materials::editor::draw_material_editor ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	math::rect header ( area.x, area.y, area.w, editor_header_height );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, header.bottom ( ) - 1.0f, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::COLOR, math::vec2 ( area.x + 18.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );

	float title_w = c.text ( L"Material Editor", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK ) );

	if ( material_open ) {

		float right = header.right ( ) - 10.0f;
		float folder_w = base::min ( save_folder_width, area.w * 0.28f );
		math::rect folder_area ( right - editor_tool_button - 6.0f - folder_w, header.y + 4.0f, folder_w, header.h - 8.0f );

		if ( icon_button ( make_id ( "material_save" ), math::vec2 ( right - editor_tool_button * 0.5f, header.center ( ).y ), editor_tool_button, icons::EXPORT, 12.0f, L"Save as .vmat_c into the folder, keeping the game path, then reload and compare" ) )
			material_save ( material_save_folder.text );

		text_field ( make_id ( "material_save_folder" ), material_save_folder, folder_area, L"Folder to save into", icons::FOLDER, render::font::SMALL );

		base::writer status;

		if ( material_save_note.get ( ) && *material_save_note.get ( ) )
			status.add ( material_save_note.get ( ) );
		else
			status.add ( material.path.get ( ) ).add ( L", " ).add ( material_table.shader.get ( ) ).add ( L", " ).number ( material_table.rows.count ( ) ).add ( material_table.rows.count ( ) == 1 ? L" parameter" : L" parameters" );

		c.text ( status.text ( ), render::font::SMALL, math::vec2 ( area.x + 44.0f + title_w, header.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, folder_area.x - area.x - title_w - 56.0f );

	}

	math::rect body ( area.x, header.bottom ( ), area.w, area.h - editor_header_height );

	if ( !material_open ) {

		const wchar_t* hint = material_problem.get ( ) && *material_problem.get ( ) ? material_problem.get ( ) : L"Open a material from the VPK Browser with its Edit button.";

		c.text ( hint, render::font::UI, math::vec2 ( body.x + 18.0f, body.y + 18.0f + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, body.w - 36.0f );

		return;

	}

	float list_w = base::min ( params_width, body.w * 0.42f );
	float history_h = base::min ( body.h * 0.3f, 200.0f );
	math::rect params_area ( body.right ( ) - list_w, body.y, list_w, body.h - history_h );
	math::rect history_area ( params_area.x, params_area.bottom ( ), list_w, history_h );
	math::rect view ( body.x, body.y, params_area.x - body.x, body.h );

	draw_material_preview ( view );
	draw_material_params ( params_area );
	draw_material_history ( history_area );

}