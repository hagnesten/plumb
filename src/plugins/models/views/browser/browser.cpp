#include "plugins/models/views/browser/browser.h"
#include "plugins/models/tools/thumbs/thumbs.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::editor::model_browse_refresh ( ) {

	services::archive_access* archive = archive_service ( );
	const assets::asset_archive* opened = archive ? archive->archive ( ) : nullptr;

	model_browse_entries.clear ( );
	model_browse_filter = base::text ( model_browse_field.text );
	model_browse_source = opened;

	if ( !opened )
		return;

	for ( int32_t i = 0; i < opened->entries.count ( ) && model_browse_entries.count ( ) < browse_limit; i++ ) {

		const wchar_t* path = opened->entries [ static_cast < size_t > ( i ) ].path.get ( );

		if ( !assets::ends_with_folded ( path, L".vmdl_c" ) )
			continue;

		if ( model_browse_field.text [ 0 ] && !base::contains_folded ( path, model_browse_field.text ) )
			continue;

		model_browse_entries.push ( i );

	}

	model_browse_offset = 0.0f;

}

void models::editor::draw_model_browser ( math::rect area ) {

	plugin::painter& c = paint ( );
	services::archive_access* archive = archive_service ( );
	const assets::asset_archive* opened = archive ? archive->archive ( ) : nullptr;
	float row_h = metric::list_row;

	c.fill ( area, 0.0f, ink ( tone::BASE ) );

	if ( !opened ) {

		c.text ( L"Open a game archive in the VPK Browser, then models can be browsed here or opened with the VPK Browser's edit button.", render::font::UI, math::vec2 ( area.x + 18.0f, area.y + 18.0f + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, area.w - 36.0f );

		return;

	}

	math::rect search ( area.x + 12.0f, area.y + 10.0f, base::min ( 420.0f, area.w - 24.0f ), 26.0f );

	text_field ( make_id ( "model_browse_search" ), model_browse_field, search, L"Search models", icons::SEARCH, render::font::UI );

	if ( model_browse_source != opened || !base::same_text ( model_browse_filter.get ( ) ? model_browse_filter.get ( ) : L"", model_browse_field.text ) )
		model_browse_refresh ( );

	base::writer count;

	count.number ( model_browse_entries.count ( ) ).add ( model_browse_entries.count ( ) == 1 ? L" model" : L" models" );
	c.text ( count.text ( ), render::font::SMALL, math::vec2 ( search.right ( ) + 14.0f, search.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, area.right ( ) - search.right ( ) - 26.0f );

	math::rect list ( area.x, search.bottom ( ) + 10.0f, area.w, area.bottom ( ) - search.bottom ( ) - 10.0f );
	uint64_t list_id = make_id ( "model_browse_list" );
	float content = static_cast < float > ( model_browse_entries.count ( ) ) * browse_row;

	scroll_region ( list_id, list );

	if ( over ( list ) )
		model_browse_offset -= take_wheel ( list_id ) * browse_row * 3.0f;

	model_browse_offset = base::clamp ( model_browse_offset, 0.0f, base::max ( 0.0f, content - list.h ) );

	int32_t first = static_cast < int32_t > ( model_browse_offset / browse_row );
	float shift = model_browse_offset - static_cast < float > ( first ) * browse_row;
	bool atlas_ready = !model_thumb_atlas.empty ( );
	int32_t clicked = -1;

	c.push_clip ( list );
	c.fill ( math::rect ( list.x, list.y, list.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / browse_row ) + 2 && first + k < model_browse_entries.count ( ); k++ ) {

		int32_t entry = model_browse_entries [ static_cast < size_t > ( first + k ) ];
		float y = list.y + static_cast < float > ( k ) * browse_row - shift;
		math::rect line ( list.x, y, list.w, browse_row );
		math::rect thumb ( list.x + 12.0f, y + ( browse_row - browse_thumb ) * 0.5f, browse_thumb, browse_thumb );
		int32_t slot = model_thumb_slot ( entry );
		bool hovered = line.contains ( mouse ) && list.contains ( mouse );

		if ( hovered ) {

			c.fill ( line, 0.0f, ink ( tone::HOVER ) );
			cursor ( plugin::pointer::HAND );

			if ( press_event )
				clicked = entry;

		}

		if ( slot >= 0 && atlas_ready ) {

			float u = static_cast < float > ( ( slot % thumb_columns ) * thumb_cell ) / static_cast < float > ( thumb_atlas );
			float v = static_cast < float > ( ( slot / thumb_columns ) * thumb_cell ) / static_cast < float > ( thumb_atlas );
			float size = static_cast < float > ( thumb_cell ) / static_cast < float > ( thumb_atlas );

			c.picture ( thumb, math::rect ( u, v, size, size ), false, 1.0f, 1.0f );

		} else {

			bool failed = false;

			for ( int32_t bad : model_thumb_failed )
				failed = failed || bad == entry;

			c.fill ( thumb, metric::radius, ink ( tone::SUNKEN ) );

			if ( !failed && model_thumb_wanted < 0 )
				model_thumb_wanted = entry;

		}

		const wchar_t* path = opened->entries [ static_cast < size_t > ( entry ) ].path.get ( );
		const wchar_t* name = path;

		for ( const wchar_t* at = path; *at; at++ )
			if ( *at == L'/' )
				name = at + 1;

		c.text ( name, render::font::UI_STRONG, math::vec2 ( thumb.right ( ) + 12.0f, y + browse_row * 0.5f - 8.0f ), ink ( tone::INK ), render::align::LEFT, list.w - browse_thumb - 40.0f );
		c.text ( path, render::font::SMALL, math::vec2 ( thumb.right ( ) + 12.0f, y + browse_row * 0.5f + 8.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, list.w - browse_thumb - 40.0f );
		c.fill ( math::rect ( list.x, y + browse_row - 1.0f, list.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	}

	c.pop_clip ( );

	if ( clicked >= 0 ) {

		model_browsing = false;
		open_model_entry ( clicked );

		return;

	}

	if ( model_thumb_wanted >= 0 ) {

		model_scene_wanted = true;
		redraw ( 2 );

	}

}