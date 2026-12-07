#include "plugins/materials/views/history/history.h"
#include "base/writer/writer.h"

void materials::editor::draw_material_history ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float y = area.y + 6.0f;
	int32_t jump = -1;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::HISTORY, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	c.text ( base::writer ( ).add ( L"History  " ).number ( material_steps.steps.count ( ) ).text ( ), render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );

	if ( icon_button ( make_id ( "material_redo" ), math::vec2 ( right - 10.0f, y + row_h * 0.5f ), 22.0f, icons::REDO, 11.0f, L"Redo (Ctrl+Y)" ) )
		material_redo ( );

	if ( icon_button ( make_id ( "material_undo" ), math::vec2 ( right - 34.0f, y + row_h * 0.5f ), 22.0f, icons::UNDO, 11.0f, L"Undo (Ctrl+Z)" ) )
		material_undo ( );

	y += row_h + 4.0f;
	c.push_clip ( area );

	for ( int32_t k = -1; k < material_steps.steps.count ( ) && y < area.bottom ( ); k++ ) {

		math::rect line ( area.x + 4.0f, y, area.w - 8.0f, row_h );
		uint64_t id = make_id ( "material_history_row", k + 1 );
		plugin::widget& row = state ( id );
		bool current = k + 1 == material_steps.at;
		bool future = k + 1 > material_steps.at;

		if ( interact ( id, line, row ) )
			jump = k + 1;

		if ( current )
			c.fill ( line, metric::radius, ink ( tone::SELECT ) );
		else if ( row.hover > 0.5f )
			c.fill ( line, metric::radius, ink ( tone::HOVER ) );

		c.text ( k < 0 ? L"Opened" : material_steps.steps [ static_cast < size_t > ( k ) ].label.get ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), future ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, right - left );
		y += row_h;

	}

	c.pop_clip ( );

	if ( jump >= 0 )
		material_go ( jump );

}