#include "plugins/models/views/editor/editor.h"
#include "base/writer/writer.h"

void models::editor::draw_model_editor ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 14.0f;
	float y = area.y + 8.0f;

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.icon ( icons::PERSON, math::vec2 ( left + 6.0f, y + editor_header_height * 0.5f ), 12.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Model Editor", render::font::UI_STRONG, math::vec2 ( left + 22.0f, y + editor_header_height * 0.5f ), ink ( tone::INK ) );
	y += editor_header_height + 6.0f;

	if ( !model_open ) {

		c.text ( L"Open a model from the VPK Browser with its Edit button, or start from a template.", render::font::UI, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, area.w - 28.0f );

		return;

	}

	for ( const assets::model_block& block : model.blocks ) {

		wchar_t name [ 5 ] = { };
		base::writer line;

		assets::fourcc_text ( block.fourcc, name );
		line.add ( name ).add ( block.structured ? L"  KeyValues3, " : L"  binary, " ).number ( block.structured ? assets::tree_live_count ( block.tree ) : block.raw.count ( ) ).add ( block.structured ? L" items" : L" bytes" );
		c.text ( line.text ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, area.w - 28.0f );
		y += row_h;

	}

}