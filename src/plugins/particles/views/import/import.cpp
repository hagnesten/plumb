#include "plugins/particles/views/import/import.h"
#include "plugins/particles/tools/import/import.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

void particles::editor::draw_editor_thumb ( math::rect area, int32_t entry, int32_t& budget ) {

	plugin::painter& c = paint ( );
	import_thumb* thumb = editor_thumb ( entry, budget );

	c.fill ( area, metric::radius, render::color ( editor_thumb_backdrop, editor_thumb_backdrop + 0.005f, editor_thumb_backdrop + 0.015f ) );

	if ( !thumb ) {

		c.icon ( icons::REFRESH, area.center ( ), 10.0f, render::color ( 0.4f, 0.42f, 0.45f ) );

		return;

	}

	if ( !thumb->ok ) {

		c.icon ( icons::WARNING, math::vec2 ( area.center ( ).x, area.center ( ).y - 8.0f ), 11.0f, render::color ( 0.5f, 0.5f, 0.5f ) );
		c.text ( L"Not on disk", render::font::SMALL, math::vec2 ( area.center ( ).x, area.center ( ).y + 10.0f ), render::color ( 0.5f, 0.5f, 0.52f ), render::align::CENTER, area.w - 8.0f );

		return;

	}

	thumb_step ( *thumb, clock );
	draw_editor_thumb_scene ( area, *thumb );

}

void particles::editor::draw_editor_thumb_scene ( math::rect area, const import_thumb& thumb ) {

	plugin::painter& c = paint ( );
	float scale = area.h * 0.42f / base::max ( thumb.reach, 1.0f );
	math::vec2 middle = area.center ( );

	c.fill ( area, metric::radius, render::color ( editor_thumb_backdrop, editor_thumb_backdrop + 0.005f, editor_thumb_backdrop + 0.015f ) );
	c.push_clip ( area );

	for ( const assets::particle_instance& instance : thumb.scene.instances ) {

		for ( const assets::particle& item : instance.particles ) {

			float u = 0.0f;
			float v = 0.0f;

			thumb_project ( thumb, item.position, u, v );

			float radius = base::clamp ( item.radius * scale * 0.6f, 0.8f, area.h * 0.3f );
			float alpha = base::clamp ( item.alpha, 0.0f, 1.0f ) * 0.5f;

			if ( alpha < 0.01f )
				continue;

			render::color tint ( base::clamp ( item.color [ 0 ], 0.0f, 1.0f ), base::clamp ( item.color [ 1 ], 0.0f, 1.0f ), base::clamp ( item.color [ 2 ], 0.0f, 1.0f ), alpha );
			float tail [ 3 ] = { item.position [ 0 ] - item.velocity [ 0 ] * item.trail, item.position [ 1 ] - item.velocity [ 1 ] * item.trail, item.position [ 2 ] - item.velocity [ 2 ] * item.trail };
			float tail_u = 0.0f;
			float tail_v = 0.0f;

			thumb_project ( thumb, tail, tail_u, tail_v );

			float span = math::sqrt ( ( tail_u - u ) * ( tail_u - u ) + ( tail_v - v ) * ( tail_v - v ) ) * scale;
			int32_t dots = base::clamp ( static_cast < int32_t > ( span / base::max ( radius, 1.0f ) ), 0, editor_thumb_streak );

			for ( int32_t d = dots; d > 0; d-- ) {

				float t = static_cast < float > ( d ) / static_cast < float > ( dots + 1 );

				c.circle ( math::vec2 ( middle.x + ( u + ( tail_u - u ) * t ) * scale, middle.y + ( v + ( tail_v - v ) * t ) * scale ), base::max ( radius * ( 1.0f - t * 0.5f ), 0.8f ), tint.fade ( 1.0f - t ) );

			}

			c.circle ( math::vec2 ( middle.x + u * scale, middle.y + v * scale ), radius, tint );

		}

	}

	c.pop_clip ( );

}

void particles::editor::draw_editor_import ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 10.0f;
	float right = area.right ( ) - 10.0f;
	float y = area.y + 6.0f;

	editor_import_scan ( );
	editor_import_filter ( );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.right ( ) - 1.0f, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::IMPORT, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	c.text ( base::writer ( ).add ( L"Game particles  " ).number ( editor_import_rows.count ( ) ).text ( ), render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );

	if ( icon_button ( make_id ( "editor_import_close" ), math::vec2 ( right - 10.0f, y + row_h * 0.5f ), 22.0f, icons::CANCEL, 9.0f, L"Close the game particle browser" ) )
		editor_import_open = false;

	y += row_h + 6.0f;
	text_field ( make_id ( "editor_import_query" ), editor_import_query, math::rect ( left, y, right - left, metric::field ), editor_import_contents ? L"Search names and contents: classes, textures, children" : L"Search particle systems by name", icons::SEARCH, render::font::UI );
	y += metric::field + 6.0f;

	float chip_h = metric::field - 4.0f;
	float x = left;
	const wchar_t* modes [ 2 ] = { L"Names", L"Contents" };

	for ( int32_t m = 0; m < 2; m++ ) {

		float w = chip_width ( modes [ m ] );

		if ( gauge_chip ( make_id ( "editor_import_mode", m ), math::rect ( x, y, w, chip_h ), modes [ m ], editor_import_contents == ( m == 1 ), true ) )
			editor_import_contents = m == 1;

		x += w + 4.0f;

	}

	if ( editor_import_indexed < editor_import_entries.count ( ) ) {

		c.text ( base::writer ( ).add ( L"Indexing " ).number ( editor_import_indexed ).add ( L" of " ).number ( editor_import_entries.count ( ) ).text ( ), render::font::SMALL, math::vec2 ( x + 8.0f, y + chip_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - x - 8.0f );
		redraw ( 2 );

	}

	y += chip_h + 8.0f;

	float actions_h = row_h * 3.0f + 6.0f + 26.0f * 2.0f + 6.0f + 10.0f;
	math::rect grid ( area.x, y, area.w, area.bottom ( ) - actions_h - y );

	if ( archive_count ( ) == 0 ) {

		c.paragraph ( L"Open a game archive (pak01_dir.vpk) in the VPK Browser to browse its particle systems here.", render::font::SMALL, math::vec2 ( left, y + 4.0f ), right - left, ink ( tone::INK_FAINT ) );

		return;

	}

	int32_t columns = base::max ( static_cast < int32_t > ( ( right - left + editor_tile_gap ) / ( editor_tile_min + editor_tile_gap ) ), 2 );
	float tile_w = ( right - left - editor_tile_gap * static_cast < float > ( columns - 1 ) ) / static_cast < float > ( columns );
	float tile_h = tile_w * 0.7f;
	float pitch = tile_h + editor_tile_label + editor_tile_gap;
	int32_t rows = ( editor_import_rows.count ( ) + columns - 1 ) / columns;
	uint64_t scroll_id = make_id ( "editor_import_scroll" );
	float content = static_cast < float > ( rows ) * pitch;

	scroll_region ( scroll_id, grid );
	editor_import_scroll.target = base::clamp ( editor_import_scroll.target - take_wheel ( scroll_id ) * 60.0f, 0.0f, base::max ( content - grid.h, 0.0f ) );
	editor_import_scroll.offset += ( editor_import_scroll.target - editor_import_scroll.offset ) * 0.35f;

	int32_t budget = editor_thumb_budget;
	int32_t first_row = static_cast < int32_t > ( editor_import_scroll.offset / pitch );

	c.push_clip ( grid );

	for ( int32_t r = first_row; r < rows; r++ ) {

		float top = grid.y + static_cast < float > ( r ) * pitch - editor_import_scroll.offset;

		if ( top > grid.bottom ( ) )
			break;

		for ( int32_t col = 0; col < columns; col++ ) {

			int32_t index = r * columns + col;

			if ( index >= editor_import_rows.count ( ) )
				break;

			int32_t entry = editor_import_entries [ static_cast < size_t > ( editor_import_rows [ static_cast < size_t > ( index ) ] ) ];
			math::rect tile ( left + static_cast < float > ( col ) * ( tile_w + editor_tile_gap ), top, tile_w, tile_h );
			math::rect whole ( tile.x, tile.y, tile.w, tile_h + editor_tile_label );
			uint64_t tile_id = make_id ( "editor_import_tile", entry );
			widget& tile_state = state ( tile_id );
			bool picked = entry == editor_import_pick;
			base::writer name;
			const wchar_t* path = archive_path ( entry );
			const wchar_t* leaf = path_leaf ( path );

			if ( interact ( tile_id, whole, tile_state ) && over ( grid ) ) {

				if ( editor_import_click_entry == entry && clock - editor_import_click_time < 0.35 ) {

					editor_open_entry ( entry, true );
					editor_import_click_entry = -1;

				} else {

					editor_import_pick = entry;
					editor_import_click_entry = entry;
					editor_import_click_time = clock;

				}

			}

			draw_editor_thumb ( tile, entry, budget );

			if ( picked || tile_state.hover > 0.01f )
				c.outline ( tile, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), picked ? 2.0f : 1.0f, picked ? ink ( tone::ACCENT ) : ink ( tone::LINE_STRONG ).fade ( tile_state.hover ) );

			for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
				name.add ( *at );

			c.text ( name.text ( ), render::font::SMALL, math::vec2 ( tile.x + 2.0f, tile.bottom ( ) + editor_tile_label * 0.5f ), picked ? ink ( tone::INK ) : ink ( tone::INK_SOFT ), render::align::LEFT, tile.w - 4.0f );

			if ( tile_state.hover > 0.5f )
				tip ( tile_id, path, whole );

		}

	}

	c.pop_clip ( );
	redraw ( 2 );

	if ( content > grid.h )
		draw_scrollbar ( make_id ( "editor_import_bar" ), math::rect ( area.right ( ) - 7.0f, grid.y, 5.0f, grid.h ), editor_import_scroll, content, grid.h );

	if ( editor_import_rows.empty ( ) )
		c.text ( editor_import_entries.empty ( ) ? L"No particle systems in the open archive" : L"Nothing matches", render::font::SMALL, math::vec2 ( left, grid.y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );

	y = grid.bottom ( ) + 6.0f;
	c.fill ( math::rect ( area.x, y - 4.0f, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	bool ready = editor_import_pick >= 0 && editor_import_pick < archive_count ( );
	bool editable = editor_system >= 0 && editor_system < editor_effect.systems.count ( ) && !editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked;
	base::writer title;

	if ( ready ) {

		base::writer game;

		game_path_of ( archive_path ( editor_import_pick ), game );
		title.add ( game.text ( ) );

	} else
		title.add ( L"Pick a system to open, link or fork it" );

	c.text ( title.text ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ready ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
	y += row_h;

	base::writer info;

	editor_import_info ( ready ? editor_import_pick : -1, info );

	bool conflicted = ready && editor_import_pick == editor_merge_entry && !editor_merge_note.empty ( );

	c.push_clip ( math::rect ( left, y, right - left, row_h * 2.0f ) );

	if ( conflicted ) {

		c.icon ( icons::WARNING, math::vec2 ( left + 5.0f, y + row_h * 0.5f ), 9.0f, ink ( tone::WARNING ) );
		c.paragraph ( info.text ( ), render::font::SMALL, math::vec2 ( left + 16.0f, y + 3.0f ), right - left - 16.0f, ink ( tone::INK_SOFT ) );

	} else
		c.paragraph ( info.text ( ), render::font::SMALL, math::vec2 ( left, y + 3.0f ), right - left, ink ( tone::INK_FAINT ) );

	c.pop_clip ( );
	y += row_h * 2.0f + 6.0f;

	float half = ( right - left - 6.0f ) * 0.5f;
	const wchar_t* labels [ 4 ] = { L"Open", L"Link child", L"Fork child", L"Merge" };
	uint32_t glyphs [ 4 ] = { icons::FOLDER_OPEN, icons::LINK, icons::COPY, icons::LAYERS };
	const wchar_t* tips [ 4 ] = { L"Open this game system as a new effect with every child forked into its folder, ready to edit", L"Add it to the selected system as a child that points at the game file (read-only)", L"Copy it and all its children into this effect's folder so they can be edited; references are rewritten", L"Copy all of its modules into the selected system" };

	for ( int32_t b = 0; b < 4; b++ ) {

		math::rect place ( left + static_cast < float > ( b % 2 ) * ( half + 6.0f ), y + static_cast < float > ( b / 2 ) * 32.0f, half, 26.0f );
		uint64_t id = make_id ( "editor_import_action", b );
		bool allowed = ready && ( b == 0 || editable );

		if ( button ( id, place, labels [ b ], glyphs [ b ], b == 2 ) && allowed ) {

			if ( b == 0 )
				editor_open_entry ( editor_import_pick, true );
			else if ( b == 1 )
				editor_import_link ( editor_import_pick );
			else if ( b == 2 )
				editor_import_fork ( editor_import_pick );
			else
				editor_import_merge ( editor_import_pick );

		}

		if ( over ( place ) )
			tip ( id, ready && !allowed ? L"The selected system is a linked game file; fork it first" : tips [ b ], place );

	}

}