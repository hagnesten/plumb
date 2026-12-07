#include "plugins/models/views/editor/editor.h"
#include "plugins/models/views/inspector/inspector.h"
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

		base::writer status;

		status.add ( model.path.get ( ) ).add ( L", " ).number ( model_mesh.vertices.count ( ) ).add ( L" vertices, " ).number ( model_mesh.bones.count ( ) ).add ( model_mesh.bones.count ( ) == 1 ? L" bone" : L" bones" );
		c.text ( status.text ( ), render::font::SMALL, math::vec2 ( area.x + 44.0f + title_w, header.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, area.w - title_w - 60.0f );

	}

	math::rect body ( area.x, header.bottom ( ), area.w, area.h - editor_header_height );

	if ( !model_open ) {

		c.text ( L"Open a model from the VPK Browser with its Edit button.", render::font::UI, math::vec2 ( body.x + 18.0f, body.y + 18.0f + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, body.w - 36.0f );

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