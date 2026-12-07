#include "plugins/materials/views/start/start.h"
#include "plugins/materials/tools/templates/templates.h"

void materials::editor::draw_material_start ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float width = base::min ( start_width, area.w - 36.0f );
	float left = area.x + 18.0f;
	float y = area.y + 18.0f;
	const wchar_t* hint = material_problem.get ( ) && *material_problem.get ( ) ? material_problem.get ( ) : L"Open a material from the VPK Browser with its Edit button, or start from a template.";

	c.text ( hint, render::font::UI, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, area.w - 36.0f );
	y += row_h + 14.0f;
	c.text ( L"Templates", render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
	y += row_h + 2.0f;

	int32_t chosen = -1;

	for ( int32_t t = 0; t < material_template_count; t++ ) {

		const material_template& item = material_templates [ t ];
		math::rect line ( left, y, width, start_row_height );
		uint64_t id = make_id ( "material_template", t );
		plugin::widget& row = state ( id );

		if ( interact ( id, line, row ) )
			chosen = t;

		c.fill ( line, metric::radius, row.hover > 0.5f ? ink ( tone::HOVER ) : ink ( tone::PANEL ) );
		c.icon ( item.icon, math::vec2 ( line.x + 18.0f, line.center ( ).y ), 13.0f, ink ( tone::INK_SOFT ) );
		c.text ( item.title, render::font::UI_STRONG, math::vec2 ( line.x + 38.0f, line.y + start_row_height * 0.32f ), ink ( tone::INK ), render::align::LEFT, line.w - 50.0f );
		c.text ( item.help, render::font::SMALL, math::vec2 ( line.x + 38.0f, line.y + start_row_height * 0.7f ), ink ( tone::INK_FAINT ), render::align::LEFT, line.w - 50.0f );

		if ( row.hover > 0.5f )
			cursor ( plugin::pointer::HAND );

		y += start_row_height + 6.0f;

	}

	if ( chosen >= 0 )
		material_new ( chosen, nullptr );

}