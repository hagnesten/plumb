#include "plugins/models/views/outliner/outliner.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

uint32_t models::outline_glyph ( assets::outline_kind kind ) {

	switch ( kind ) {

		case assets::outline_kind::MESH: return icons::GRID;
		case assets::outline_kind::MATERIAL: return icons::COLOR;
		case assets::outline_kind::BODY_GROUP: return icons::LAYERS;
		case assets::outline_kind::LOD: return icons::ZOOM_IN;
		case assets::outline_kind::BONE: return icons::BRANCH;
		case assets::outline_kind::ATTACHMENT: return icons::PIN;
		case assets::outline_kind::HITBOX_SET: return icons::FORM;
		case assets::outline_kind::HITBOX: return icons::FORM;
		case assets::outline_kind::PHYSICS: return icons::BOLT;
		case assets::outline_kind::ANIMATION: return icons::PLAY;
		case assets::outline_kind::SEQUENCE: return icons::VIDEO;
		default: return icons::CHEVRON_DOWN;

	}

}

bool models::editor::outline_hidden ( int32_t row ) const {

	for ( int32_t at = model_outline [ static_cast < size_t > ( row ) ].parent; at >= 0; at = model_outline [ static_cast < size_t > ( at ) ].parent ) {

		const assets::outline_item& above = model_outline [ static_cast < size_t > ( at ) ];

		for ( const base::text& closed : outline_closed )
			if ( base::same_text ( closed.get ( ), above.name.get ( ) ) && above.kind == assets::outline_kind::GROUP )
				return true;

	}

	return false;

}

void models::editor::draw_model_outliner ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 8.0f;
	float right = area.right ( ) - 8.0f;
	uint64_t scroll_id = make_id ( "model_outline_scroll" );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.right ( ) - 1.0f, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	scroll_region ( scroll_id, area );
	outline_scroll.target = base::max ( outline_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	outline_scroll.offset += ( outline_scroll.target - outline_scroll.offset ) * 0.35f;
	c.push_clip ( area );

	float y = area.y + 6.0f - outline_scroll.offset;

	for ( int32_t r = 0; r < model_outline.count ( ); r++ ) {

		const assets::outline_item& item = model_outline [ static_cast < size_t > ( r ) ];

		if ( outline_hidden ( r ) )
			continue;

		bool group = item.kind == assets::outline_kind::GROUP;
		math::rect line ( area.x, y, area.w, row_h );
		float indent = left + static_cast < float > ( item.depth ) * outliner_indent;
		uint64_t id = make_id ( "model_outline_row", r );
		plugin::widget& state_of = state ( id );
		bool clicked = y + row_h > area.y && y < area.bottom ( ) && interact ( id, line, state_of );

		if ( r == outline_pick )
			c.fill ( math::rect ( area.x + 4.0f, y, area.w - 8.0f, row_h ), metric::radius, ink ( tone::SELECT ) );
		else if ( state_of.hover > 0.5f )
			c.fill ( math::rect ( area.x + 4.0f, y, area.w - 8.0f, row_h ), metric::radius, ink ( tone::HOVER ) );

		if ( group ) {

			bool closed = false;

			for ( const base::text& name : outline_closed )
				closed = closed || base::same_text ( name.get ( ), item.name.get ( ) );

			c.icon ( closed ? icons::CHEVRON_RIGHT : icons::CHEVRON_DOWN, math::vec2 ( indent + 5.0f, y + row_h * 0.5f ), 9.0f, ink ( tone::INK_SOFT ) );
			float w = c.text ( item.name.get ( ), render::font::SMALL_STRONG, math::vec2 ( indent + 16.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
			c.text ( base::writer ( ).number ( item.count ).text ( ), render::font::SMALL, math::vec2 ( indent + 22.0f + w, y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );

			if ( clicked ) {

				base::list < base::text > kept;

				for ( const base::text& name : outline_closed )
					if ( !base::same_text ( name.get ( ), item.name.get ( ) ) )
						kept.push ( name );

				if ( kept.count ( ) == outline_closed.count ( ) )
					kept.push ( item.name );

				outline_closed = kept;

			}

		} else {

			base::writer stat;

			if ( item.stat >= 0 && item.kind == assets::outline_kind::MESH )
				stat.number ( item.stat ).add ( L" verts" );
			else if ( item.count > 0 )
				stat.number ( item.count );

			float stat_w = stat.size ( ) ? c.measure ( stat.text ( ), render::font::SMALL ) + 6.0f : 0.0f;

			c.icon ( outline_glyph ( item.kind ), math::vec2 ( indent + 6.0f, y + row_h * 0.5f ), 10.0f, ink ( tone::INK_FAINT ) );
			c.text ( item.name.get ( ) && *item.name.get ( ) ? item.name.get ( ) : L"(unnamed)", render::font::SMALL, math::vec2 ( indent + 18.0f, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - indent - 18.0f - stat_w );

			if ( stat.size ( ) )
				c.text ( stat.text ( ), render::font::SMALL, math::vec2 ( right, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::RIGHT );

			if ( clicked )
				outline_pick = r;

		}

		y += row_h;

	}

	c.pop_clip ( );

}