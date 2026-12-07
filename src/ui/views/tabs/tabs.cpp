#include "ui/views/tabs/tabs.h"
#include "ui/core/app/app.h"
#include "ui/style/icons/icons.h"
#include "ui/style/format/format.h"
#include "decompiler/managed/entry/entry.h"
#include "decompiler/managed/types/types.h"
#include "loader/dos/segments/segments.h"

const wchar_t* ui::view_titles [ static_cast < int32_t > ( view::COUNT ) ] = { L"Disassembly", L"Graph", L"C", L"Hex", L"Binary info", L"Calls", L"Fitting", L"Gauge", L"Process", L"Debugger", L"Diff", L"Wire", L"Tap", L"Plugins", L"Plugin", L"Plugin", L"Plugin", L"Plugin", L"Plugin", L"Plugin", L"Plugin", L"Plugin" };

const uint32_t ui::view_glyphs [ static_cast < int32_t > ( view::COUNT ) ] = { icons::CODE, icons::BRANCH, icons::FORM, icons::CHIP, icons::INFO, icons::LAYERS, icons::GRID, icons::GAUGE, icons::PROCESS, icons::BOLT, icons::TILES, icons::NETWORK, icons::TAP, icons::PUZZLE, icons::PUZZLE, icons::PUZZLE, icons::PUZZLE, icons::PUZZLE, icons::PUZZLE, icons::PUZZLE, icons::PUZZLE, icons::PUZZLE };

void ui::app::draw_zoomed ( math::rect body, float zoom, int32_t kind ) {

	if ( zoom == 1.0f ) {

		if ( kind == 2 )
			draw_pseudocode ( body );
		else
			draw_listing ( body );

		return;

	}

	render::canvas& c = canvas;
	math::vec2 pivot ( body.x, body.y );
	math::vec2 held_mouse = mouse;
	math::vec2 held_press = press_at;
	math::rect inner ( body.x, body.y, body.w / zoom, body.h / zoom );

	mouse = math::vec2 ( pivot.x + ( mouse.x - pivot.x ) / zoom, pivot.y + ( mouse.y - pivot.y ) / zoom );
	press_at = math::vec2 ( pivot.x + ( press_at.x - pivot.x ) / zoom, pivot.y + ( press_at.y - pivot.y ) / zoom );
	view_scale = zoom;
	view_pivot = pivot;
	c.push ( pivot, zoom, 1.0f );
	c.scale_glyphs = true;

	if ( kind == 2 )
		draw_pseudocode ( inner );
	else
		draw_listing ( inner );

	c.scale_glyphs = false;
	c.pop ( );
	view_scale = 1.0f;
	mouse = held_mouse;
	press_at = held_press;

}

void ui::app::draw_panes ( ) {

	render::canvas& c = canvas;

	for ( int32_t i = 0; i < pane_count; i++ ) {

		if ( panes [ i ].area.w < 4.0f || panes [ i ].area.h < 4.0f )
			continue;

		draw_document ( i );
		draw_tabs ( i );

	}

	if ( pane_count == 2 ) {

		math::rect seam ( panes [ 1 ].area.x - 1.0f, view_area.y, 1.0f, view_area.h );

		c.fill ( seam, 0.0f, ink ( tone::LINE_STRONG ) );

		if ( splitter ( make_id ( "split_panes" ), math::rect ( seam.x - 4.0f, view_area.y, 9.0f, view_area.h ), true ) )
			pane_split = ( mouse.x - view_area.x ) / base::max ( view_area.w, 1.0f );

	}

	select_state ( current_document ( ) );

}

void ui::app::draw_tabs ( int32_t index ) {

	render::canvas& c = canvas;
	pane& item = panes [ index ];
	math::rect area = item.strip;
	bool focused_here = index == focused_pane;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.bottom ( ) - 1.0f, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.push_clip ( area );

	float x = area.x;
	float tools = 150.0f;
	float room = base::max ( area.w - tools - 40.0f, 80.0f );
	float total = 0.0f;
	wchar_t label [ 200 ];
	int32_t close_tab = -1;

	auto tab_label = [ & ] ( const document& doc ) {

		base::writer text;

		text.add ( view_title ( doc.kind ) );

		if ( ( doc.kind == view::PSEUDOCODE || doc.kind == view::GRAPH || doc.kind == view::CALLS ) && db && analysis_applied ) {

			int32_t owner = db->function_starting ( doc.kind == view::GRAPH ? doc.state.graph_function : doc.state.function );

			if ( owner >= 0 ) {

				wchar_t name [ 160 ];

				function_name ( owner, name, 160 );
				text.add ( L" \x00B7 " ).add ( name );

			} else if ( doc.kind == view::PSEUDOCODE && file.dotnet && decompiler::managed::key_type ( doc.state.function ) >= 0 && decompiler::managed::key_type ( doc.state.function ) < file.dotnet->types.count ( ) ) {

				text.add ( L" \x00B7 " );
				decompiler::managed::put_trimmed ( text, file.dotnet->string ( file.dotnet->types [ static_cast < size_t > ( decompiler::managed::key_type ( doc.state.function ) ) ].name ) );

			}

		}

		int32_t i = 0;

		for ( ; i <= text.size ( ) && i < 199; i++ )
			label [ i ] = text.text ( ) [ i ];

		label [ 199 ] = 0;

	};

	bool closable = item.count > 1 || pane_count > 1;
	float tab_extra = closable ? tab_closable_extra : tab_plain_extra;

	for ( int32_t t = 0; t < item.count; t++ ) {

		tab_label ( documents [ item.tabs [ t ] ] );
		total += base::min ( c.measure ( label, render::font::UI ), 220.0f ) + tab_extra;

	}

	float squeeze = total > room ? room / total : 1.0f;

	for ( int32_t t = 0; t < item.count; t++ ) {

		const document& doc = documents [ item.tabs [ t ] ];

		tab_label ( doc );

		float text_w = base::min ( c.measure ( label, render::font::UI ), 220.0f );
		float slot_w = math::round ( base::max ( ( text_w + tab_extra ) * squeeze, 64.0f ) );
		math::rect slot ( x, area.y, slot_w, area.h );
		uint64_t id = make_id ( "tab", static_cast < int64_t > ( doc.serial ) );
		widget& state_item = state ( id );
		bool selected = item.active == t;

		if ( interact ( id, slot, state_item ) )
			focus_document ( index, t );

		if ( middle_id == id )
			close_tab = t;

		bool inside = over ( slot ) && menu_open < 0;

		if ( selected ) {

			c.fill ( slot, 0.0f, ink ( tone::BASE ) );
			c.fill ( math::rect ( slot.x, slot.y, slot.w, 2.0f ), 0.0f, focused_here ? ink ( tone::ACCENT ) : ink ( tone::LINE_STRONG ) );

		} else if ( inside )
			c.fill ( math::rect ( slot.x, slot.y, slot.w, slot.h - 1.0f ), 0.0f, ink ( tone::HOVER ) );

		c.fill ( math::rect ( slot.right ( ) - 1.0f, slot.y, 1.0f, slot.h - ( selected ? 0.0f : 1.0f ) ), 0.0f, ink ( tone::LINE ) );
		c.icon ( view_glyph ( doc.kind ), math::vec2 ( slot.x + 15.0f, slot.center ( ).y ), 11.0f, selected ? ink ( tone::ACCENT ) : ink ( tone::INK_FAINT ) );
		c.text ( label, render::font::UI, math::vec2 ( slot.x + tab_text_left, slot.center ( ).y ), selected || inside ? ink ( tone::INK ) : ink ( tone::INK_SOFT ), render::align::LEFT, slot.w - tab_extra + 1.0f );

		if ( closable ) {

			uint64_t close_id = make_id ( "tab_close", static_cast < int64_t > ( doc.serial ) );
			widget& close_state = state ( close_id );
			math::vec2 at ( slot.right ( ) - tab_close_inset, slot.center ( ).y );
			math::rect hit ( at.x - 9.0f, at.y - 9.0f, 18.0f, 18.0f );

			if ( interact ( close_id, hit, close_state ) )
				close_tab = t;

			c.fill ( hit, metric::radius, ink ( tone::HOVER ).fade ( close_state.hover + close_state.press ) );
			c.icon ( icons::CANCEL, at, 8.0f, close_state.hover > 0.5f ? ink ( tone::INK ) : ( selected || inside ? ink ( tone::INK_SOFT ) : ink ( tone::INK_FAINT ) ) );
			tip ( close_id, L"Close tab (Ctrl+W)", hit );

		}

		x = slot.right ( );

	}

	if ( icon_button ( make_id ( "tab_add", index ), math::vec2 ( x + 14.0f, area.center ( ).y ), 22.0f, icons::ADD, 10.0f, L"New disassembly tab (Ctrl+1)" ) ) {

		focused_pane = index;
		select_state ( pane_document ( index ) );
		run ( command::VIEW_LISTING );

	}

	float right = area.right ( ) - 6.0f;

	if ( right - x > 140.0f ) {

		if ( icon_button ( make_id ( "tab_split", index ), math::vec2 ( right - 12.0f, area.center ( ).y ), 22.0f, icons::LAYERS, 12.0f, pane_count > 1 ? L"Join panes (Ctrl+\\)" : L"Split side by side (Ctrl+\\)" ) ) {

			focused_pane = index;
			run ( command::SPLIT );

		}

		right -= 26.0f;

		if ( icon_button ( make_id ( "tab_forward", index ), math::vec2 ( right - 12.0f, area.center ( ).y ), 22.0f, icons::FORWARD, 12.0f, L"Forward (Alt+Right)" ) ) {

			focus_document ( index, item.active );
			run ( command::FORWARD );

		}

		right -= 24.0f;

		if ( icon_button ( make_id ( "tab_back", index ), math::vec2 ( right - 12.0f, area.center ( ).y ), 22.0f, icons::BACK, 12.0f, L"Back (Esc)" ) ) {

			focus_document ( index, item.active );
			run ( command::BACK );

		}

		right -= 32.0f;

		int32_t doc = pane_document ( index );

		if ( doc >= 0 && right - x > 230.0f ) {

			base::writer where;
			uint64_t address = documents [ doc ].kind == view::PSEUDOCODE ? documents [ doc ].state.function : documents [ doc ].state.cursor_address;

			wchar_t split [ 16 ];

			if ( documents [ doc ].kind == view::PSEUDOCODE && decompiler::managed::key_type ( address ) >= 0 )
				where.add ( L"token 0x" ).hex ( 0x02000001u + static_cast < uint32_t > ( decompiler::managed::key_type ( address ) ), 8 );
			else if ( file.code_bits == 16 && loader::real_text ( file, address, split, 16 ) > 0 )
				where.add ( split );
			else
				where.hex ( address, file.wide ( ) ? 9 : 8 );

			c.text ( where.text ( ), render::font::MONO_SMALL, math::vec2 ( right, area.center ( ).y ), ink ( tone::INK_SOFT ), render::align::RIGHT );

		}

	}

	c.pop_clip ( );

	if ( close_tab >= 0 )
		close_document ( index, close_tab );

}

void ui::app::draw_document ( int32_t index ) {

	render::canvas& c = canvas;
	pane& item = panes [ index ];
	int32_t doc = pane_document ( index );

	if ( doc < 0 ) {

		c.fill ( item.body, 0.0f, ink ( tone::BASE ) );

		return;

	}

	if ( press_event && over ( item.area ) && focused_pane != index && menu_open < 0 ) {

		focused_pane = index;

	}

	document& current = documents [ doc ];

	select_state ( doc );
	drawing_serial = current.serial;

	switch ( current.kind ) {

		case view::PSEUDOCODE:
			draw_zoomed ( item.body, code_zoom, 2 );
			break;

		case view::GRAPH:
			draw_graph ( item.body );
			break;

		case view::HEX:
			draw_hex ( item.body );
			break;

		case view::HEADERS:
			draw_headers ( item.body );
			break;

		case view::CALLS:
			draw_calls ( item.body );
			break;

		case view::MEMORY:
			draw_memory ( item.body );
			break;

		case view::GAUGE:
			draw_gauge ( item.body );
			break;

		case view::PROCESS:
			draw_process ( item.body );
			break;

		case view::DEBUGGER:
			draw_debugger ( item.body );
			break;

		case view::DIFF:
			draw_diff ( item.body );
			break;

		case view::WIRE:
			draw_wire ( item.body );
			break;

		case view::TAP:
			draw_tap ( item.body );
			break;

		case view::PLUGINS:
			draw_plugins ( item.body );
			break;

		default:

			if ( plugin_of_view ( current.kind ) >= 0 )
				plugins [ static_cast < size_t > ( plugin_of_view ( current.kind ) ) ].tool->draw ( item.body );
			else if ( current.kind >= view::PLUGIN_0 )
				c.fill ( item.body, 0.0f, ink ( tone::BASE ) );
			else
				draw_zoomed ( item.body, listing_zoom, 1 );

			break;

	}

	if ( pane_count > 1 && index != focused_pane )
		c.fill ( item.body, 0.0f, ink ( tone::BASE ).fade ( 0.12f ) );

}