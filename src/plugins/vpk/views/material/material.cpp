#include "plugins/vpk/views/material/material.h"
#include "plugins/vpk/views/browser/browser.h"
#include "ui/style/icons/icons.h"
#include "base/strings/strings.h"

const int32_t vpk::material_section_order [ 5 ] = { assets::material_param_texture, assets::material_param_float, assets::material_param_int, assets::material_param_vector, assets::material_param_attribute };

void vpk::browser::assets_load_material_view ( ) {

	assets_material_rows.clear ( );
	assets_material_scroll = scroller ( );
	assets_is_material = assets::read_material ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_material );

	if ( !assets_is_material )
		return;

	for ( int32_t section : material_section_order ) {

		bool any = false;

		for ( int32_t i = 0; i < assets_material.params.count ( ); i++ ) {

			if ( assets_material.params [ static_cast < size_t > ( i ) ].kind != section )
				continue;

			if ( !any )
				assets_material_rows.push ( -1 - section );

			any = true;
			assets_material_rows.push ( i );

		}

	}

}

void vpk::browser::draw_material_view ( math::rect body ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	math::rect head ( body.x, body.y, body.w, row_h * 2.0f + 10.0f );
	math::rect list ( body.x, head.bottom ( ), body.w, body.bottom ( ) - head.bottom ( ) );
	float x_name = list.x + 14.0f;
	float x_value = list.x + base::min ( 280.0f, list.w * 0.42f );

	c.fill ( head, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( head.x, head.bottom ( ) - 1.0f, head.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::LAYERS, math::vec2 ( head.x + 20.0f, head.y + row_h * 0.5f + 5.0f ), 12.0f, ink ( tone::INK_SOFT ) );
	services::material_editing* material_editor = static_cast < services::material_editing* > ( owner->service ( services::material_editor_name ) );
	float text_room = head.w - 48.0f - ( material_editor ? assets_tool_button + 8.0f : 0.0f );

	c.text ( assets_material.shader.get ( ), render::font::UI_STRONG, math::vec2 ( head.x + 34.0f, head.y + row_h * 0.5f + 5.0f ), ink ( tone::INK ), render::align::LEFT, text_room );
	c.text ( assets_material.name.get ( ), render::font::SMALL, math::vec2 ( head.x + 34.0f, head.y + row_h * 1.5f + 5.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, text_room );

	if ( material_editor && icon_button ( make_id ( "assets_material_edit" ), math::vec2 ( head.right ( ) - 10.0f - assets_tool_button * 0.5f, head.center ( ).y ), assets_tool_button, icons::PENCIL, 12.0f, L"Edit in the Material Editor" ) )
		material_editor->open_material_entry ( assets_pick );

	int32_t total = assets_material_rows.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "material_rows", list, assets_material_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		int32_t row = assets_material_rows [ static_cast < size_t > ( picked ) ];

		if ( row >= 0 && assets_material.params [ static_cast < size_t > ( row ) ].kind == assets::material_param_texture )
			assets_open_reference ( assets_material.params [ static_cast < size_t > ( row ) ].value.get ( ) );

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t row = assets_material_rows [ static_cast < size_t > ( first + k ) ];
		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		math::rect line ( list.x, ry, list.w, row_h );

		if ( row < 0 ) {

			c.text ( assets::material_section_names [ -1 - row ], render::font::SMALL_STRONG, math::vec2 ( x_name, cy + 2.0f ), ink ( tone::INK_SOFT ) );

			continue;

		}

		const assets::material_param& param = assets_material.params [ static_cast < size_t > ( row ) ];
		bool link = param.kind == assets::material_param_texture && param.value.size ( ) > 0;

		if ( link && line.contains ( mouse ) && list.contains ( mouse ) ) {

			c.fill ( line, 0.0f, ink ( tone::HOVER ) );
			cursor ( plugin::pointer::HAND );

		}

		c.text ( param.name.get ( ), render::font::MONO, math::vec2 ( x_name, cy ), ink ( tone::NAME ), render::align::LEFT, x_value - x_name - 10.0f );

		if ( link )
			c.icon ( icons::LINK, math::vec2 ( x_value - 2.0f, cy ), 10.0f, ink ( tone::INK_FAINT ) );

		c.text ( param.value.get ( ), render::font::MONO, math::vec2 ( x_value + ( link ? 12.0f : 0.0f ), cy ), link ? ink ( tone::FUNCTION ) : ( param.kind == assets::material_param_attribute ? ink ( tone::STRING ) : ink ( tone::NUMBER ) ), render::align::LEFT, list.right ( ) - x_value - 24.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "material_bar" ), list, assets_material_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}