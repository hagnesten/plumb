#include "plugins/particles/views/library/library.h"
#include "plugins/particles/views/editor/editor.h"
#include "plugins/particles/views/tree/tree.h"
#include "plugins/particles/views/checks/checks.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

void particles::editor::draw_editor_library ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + editor_pane_gap;
	float right = area.right ( ) - editor_pane_gap;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( area.right ( ) - 1.0f, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );

	float y = area.y + 6.0f;

	c.icon ( icons::LIBRARY, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Module library", render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );

	if ( icon_button ( make_id ( "editor_library_close" ), math::vec2 ( right - 8.0f, y + row_h * 0.5f ), 22.0f, icons::CANCEL, 9.0f, L"Close the library" ) )
		editor_tree_mode = 0;

	y += row_h + 4.0f;

	bool submitted = text_field ( make_id ( "editor_library_query" ), editor_library_query, math::rect ( left, y, right - left, metric::field ), L"Search modules", icons::SEARCH, render::font::UI );

	y += metric::field + 6.0f;

	float chip_h = metric::field - 4.0f;
	float chip_x = left;

	for ( int32_t p = 0; p < preset_count; p++ ) {

		float w = chip_width ( preset_names [ p ] );

		if ( chip_x + w > right && chip_x > left ) {

			chip_x = left;
			y += chip_h + 4.0f;

		}

		math::rect chip ( chip_x, y, w, chip_h );
		uint64_t id = make_id ( "editor_preset", p );

		if ( gauge_chip ( id, chip, preset_names [ p ], false, true ) )
			editor_apply_preset ( p );

		if ( over ( chip ) )
			tip ( id, preset_notes [ p ], chip );

		chip_x += w + 4.0f;

	}

	int32_t saved = editor_user_preset_count ( );

	for ( int32_t p = 0; p <= saved; p++ ) {

		const wchar_t* name = p < saved ? editor_user_preset_name ( p ) : L"+ Save selected";
		float w = chip_width ( name );

		if ( chip_x + w > right && chip_x > left ) {

			chip_x = left;
			y += chip_h + 4.0f;

		}

		math::rect chip ( chip_x, y, base::min ( w, right - left ), chip_h );
		uint64_t id = make_id ( "editor_user_preset", p );

		if ( gauge_chip ( id, chip, name, p < saved, true ) ) {

			if ( p == saved )
				editor_save_user_preset ( );
			else if ( key_shift )
				editor_delete_user_preset ( p );
			else
				editor_apply_user_preset ( p );

		}

		if ( over ( chip ) )
			tip ( id, p < saved ? L"Your preset: click to add it to the selected system, Shift+click to delete it" : L"Save the selected module with its settings as your own preset", chip );

		chip_x += w + 4.0f;

	}

	y += chip_h + 8.0f;
	editor_library_filter ( );

	const assets::schema_class* picked = editor_library_rows.empty ( ) ? nullptr : &editor_schema.classes [ static_cast < size_t > ( editor_library_rows [ static_cast < size_t > ( editor_library_pick ) ] ) ];

	if ( submitted && picked )
		editor_add_module ( picked->name.get ( ) );

	math::rect list ( area.x, y, area.w, area.bottom ( ) - y - editor_library_help_height );
	uint64_t scroll_id = make_id ( "editor_library_scroll" );

	scroll_region ( scroll_id, list );
	editor_library_scroll.target = base::max ( editor_library_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	editor_library_scroll.offset += ( editor_library_scroll.target - editor_library_scroll.offset ) * 0.35f;
	c.push_clip ( list );

	float top = list.y - editor_library_scroll.offset;
	float cursor = top;
	int32_t category = -1;
	float picked_top = 0.0f;

	for ( int32_t r = 0; r < editor_library_rows.count ( ); r++ ) {

		const assets::schema_class& owner = editor_schema.classes [ static_cast < size_t > ( editor_library_rows [ static_cast < size_t > ( r ) ] ) ];

		if ( static_cast < int32_t > ( owner.category ) != category ) {

			category = static_cast < int32_t > ( owner.category );
			cursor += r ? 6.0f : 0.0f;
			c.icon ( editor_category_icon ( owner.category ), math::vec2 ( left + 6.0f, cursor + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
			c.text ( assets::schema_category_titles [ category ], render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, cursor + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left - 20.0f );
			cursor += row_h;

		}

		math::rect line ( area.x + 4.0f, cursor, area.w - 8.0f, row_h );
		uint64_t id = make_id ( "editor_library_row", r );
		widget& row = state ( id );
		bool simulated = editor_simulated ( owner.name.get ( ), owner.section.get ( ) );

		if ( interact ( id, line, row ) ) {

			if ( editor_library_click_row == r && clock - editor_library_click_time < editor_double_click )
				editor_add_module ( owner.name.get ( ) );

			editor_library_pick = r;
			editor_library_click_row = r;
			editor_library_click_time = clock;

		}

		if ( active_id ( ) == id && mouse_down ) {

			if ( press_event )
				editor_library_press = mouse;
			else if ( editor_drag_class.empty ( ) &&math::abs ( mouse.x - editor_library_press.x ) + math::abs ( mouse.y - editor_library_press.y ) > editor_drag_threshold )
				editor_drag_class = base::text ( owner.name.get ( ) );

		}

		if ( r == editor_library_pick ) {

			c.fill ( line, metric::radius, ink ( tone::SELECT ) );
			picked_top = cursor;

		} else if ( row.hover > 0.01f )
			c.fill ( line, metric::radius, ink ( tone::HOVER ).fade ( row.hover ) );

		const wchar_t* role = base::same_text ( owner.section.get ( ), L"initializer" ) ? L"init" : base::same_text ( owner.section.get ( ), L"emitter" ) ? L"emit" : base::same_text ( owner.section.get ( ), L"renderer" ) ? L"render" : base::same_text ( owner.section.get ( ), L"pre_emission" ) ? L"pre" : L"op";
		float role_w = c.text ( role, render::font::SMALL, math::vec2 ( right, line.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT );

		c.text ( owner.friendly.get ( ), render::font::SMALL, math::vec2 ( left + 20.0f, line.center ( ).y ), simulated ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), render::align::LEFT, right - left - 28.0f - role_w );

		if ( !simulated )
			c.fill ( math::rect ( left + 8.0f, line.center ( ).y - 2.0f, 4.0f, 4.0f ), 2.0f, ink ( tone::INK_FAINT ) );

		cursor += row_h;

	}

	if ( editor_library_rows.empty ( ) )
		c.text ( L"No modules match", render::font::SMALL, math::vec2 ( left, cursor + row_h * 0.5f ), ink ( tone::INK_FAINT ) );

	c.pop_clip ( );

	float content = cursor - top + 8.0f;

	editor_library_scroll.target = base::min ( editor_library_scroll.target, base::max ( content - list.h, 0.0f ) );

	if ( editor_library_keyed ) {

		if ( picked_top < list.y )
			editor_library_scroll.target -= list.y - picked_top;
		else if ( picked_top + row_h > list.bottom ( ) )
			editor_library_scroll.target += picked_top + row_h - list.bottom ( );

		editor_library_keyed = false;

	}

	math::rect help ( area.x, list.bottom ( ), area.w, editor_library_help_height );

	c.fill ( math::rect ( help.x, help.y, help.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( picked ) {

		c.push_clip ( help );
		c.paragraph ( picked->help.get ( ) ? picked->help.get ( ) : L"", render::font::SMALL, math::vec2 ( left, help.y + 8.0f ), right - left, ink ( tone::INK_SOFT ) );
		c.text ( L"Enter, double-click or drag into the tree to add", render::font::SMALL, math::vec2 ( left, help.bottom ( ) - 10.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
		c.pop_clip ( );

	}

}

void particles::editor::editor_finish_drag ( ) {

	if ( editor_drag_class.empty ( ) )
		return;

	plugin::painter& c = paint ( );

	if ( mouse_down ) {

		const assets::schema_class* owner = assets::schema_find ( editor_schema, editor_drag_class.get ( ) );
		bool over = mouse.x >= editor_tree_area.x && mouse.x < editor_tree_area.right ( ) && mouse.y >= editor_tree_area.y && mouse.y < editor_tree_area.bottom ( );

		if ( over )
			c.outline ( editor_tree_area, 0.0f, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 2.0f, ink ( tone::ACCENT ) );

		if ( owner ) {

			float w = c.measure ( owner->friendly.get ( ), render::font::SMALL ) + 34.0f;
			math::rect ghost ( mouse.x + 12.0f, mouse.y + 6.0f, w, metric::list_row );

			c.fill ( ghost, metric::radius, ink ( tone::RAISED ) );
			c.outline ( ghost, metric::radius, ink ( tone::RAISED ), 1.0f, ink ( tone::LINE_STRONG ) );
			c.icon ( editor_category_icon ( owner->category ), math::vec2 ( ghost.x + 12.0f, ghost.center ( ).y ), 10.0f, ink ( tone::INK_SOFT ) );
			c.text ( owner->friendly.get ( ), render::font::SMALL, math::vec2 ( ghost.x + 24.0f, ghost.center ( ).y ), ink ( tone::INK ) );

		}

		redraw ( 2 );

		return;

	}

	if ( mouse.x >= editor_tree_area.x && mouse.x < editor_tree_area.right ( ) && mouse.y >= editor_tree_area.y && mouse.y < editor_tree_area.bottom ( ) )
		editor_add_module ( editor_drag_class.get ( ) );

	editor_drag_class = base::text ( );

}