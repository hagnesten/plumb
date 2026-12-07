#include "ui/core/app/app.h"
#include "ui/style/icons/icons.h"
#include "ui/views/gauge/gauge.h"
#include "base/files/files.h"
#include "x86/decoder/decoder.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"
#include "debugger/control/session/session.h"
#include "platform/desktop/desktop.h"
#include "platform/keys/keys.h"

uint64_t ui::make_id ( const char* name, int64_t index ) {

	uint64_t hash = 0xCBF29CE484222325ull;

	for ( ; *name; name++ ) {

		hash ^= static_cast < uint8_t > ( *name );
		hash *= 0x100000001B3ull;

	}

	hash ^= static_cast < uint64_t > ( index ) * 0x9E3779B97F4A7C15ull;
	hash *= 0x100000001B3ull;

	return hash ? hash : 1;

}

const uint32_t ui::dark_tones [ static_cast < int32_t > ( tone::COUNT ) ] = {
	0x1C1D20, 0x222327, 0x2A2C30, 0x17181A, 0x26272B, 0x2E3035, 0x3B3E44, 0xD3D5D9, 0x9A9EA5, 0x666B73,
	0xD9A548, 0xD9A548, 0x1C1D20, 0x4A3B22, 0xD9A548, 0xFFFFFF, 0xFFFFFF, 0x000000, 0x6F757E, 0x5A5F67,
	0xC9B37A, 0x8DB4D9, 0xA9C48E, 0xD4987A, 0x8FC7BC, 0x6E8E68, 0x4A7FB3, 0x86785A, 0x6D6A8C, 0x34373C,
	0x535862, 0xD9675C, 0x6FB46C, 0xD6A84A, 0x6FA2D3, 0xC08FD0, 0x5DB3A6, 0xDDCB8E, 0xA6C6E2, 0x86C2D6,
	0xAFCB9A, 0x9EA2A8, 0xA2B8CF, 0xD79BBE, 0x4A4E55
};

const uint32_t ui::light_tones [ static_cast < int32_t > ( tone::COUNT ) ] = {
	0xFCFCFD, 0xF2F3F5, 0xFFFFFF, 0xEBECEF, 0xE8EAED, 0xDCDFE3, 0xC4C8CE, 0x1F2328, 0x4F5862, 0x878E97,
	0xA8741C, 0xA8741C, 0xFFFFFF, 0xF2E2C2, 0xA8741C, 0x000000, 0x000000, 0x000000, 0x6A727C, 0x8C929A,
	0x86580E, 0x1E4F8F, 0x2B7A3B, 0xA04722, 0x1E6D63, 0x5B7A4E, 0x6A8DB8, 0xAE9D74, 0x938FAE, 0xD5D8DD,
	0x9AA0A8, 0xC23B30, 0x2F8A3A, 0x9A6D08, 0x1F5FB0, 0x7C3E9E, 0x23768C, 0x6A4E12, 0x1E3F75, 0x266782,
	0x4E6B1C, 0x50565E, 0x2F4A72, 0x9A3F74, 0xC4C8CE
};

const float ui::tone_alpha [ static_cast < int32_t > ( tone::COUNT ) ] [ 2 ] = {
	{ 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f },
	{ 1.0f, 1.0f }, { 0.16f, 0.12f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 0.04f, 0.04f }, { 0.075f, 0.07f }, { 0.45f, 0.14f }, { 1.0f, 1.0f }, { 1.0f, 1.0f },
	{ 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f },
	{ 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f },
	{ 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f }
};

render::color ui::app::ink ( tone value ) const {

	return tones [ static_cast < int32_t > ( value ) ];

}

void ui::app::update_theme ( ) {

	settle ( theme_mix, light ? 1.0f : 0.0f );

	float t = math::saturate ( theme_mix );

	for ( int32_t i = 0; i < static_cast < int32_t > ( tone::COUNT ); i++ ) {

		render::color dark = render::rgb ( custom_set [ 0 ] [ i ] ? custom_colors [ 0 ] [ i ] : dark_tones [ i ], tone_alpha [ i ] [ 0 ] );
		render::color bright = render::rgb ( custom_set [ 1 ] [ i ] ? custom_colors [ 1 ] [ i ] : light_tones [ i ], tone_alpha [ i ] [ 1 ] );

		tones [ i ] = render::mix ( dark, bright, t );

	}

}

uint32_t ui::app::tone_hex ( tone value, bool bright ) const {

	int32_t i = static_cast < int32_t > ( value );

	if ( custom_set [ bright ? 1 : 0 ] [ i ] )
		return custom_colors [ bright ? 1 : 0 ] [ i ];

	return bright ? light_tones [ i ] : dark_tones [ i ];

}

void ui::app::apply_fonts ( ) {

	fonts_dirty = false;

	if ( !gpu )
		return;

	for ( int32_t g = 0; g < 3; g++ ) {

		for ( int32_t k = 0; k < 64; k++ )
			gpu->font_names [ g ] [ k ] = font_names [ g ] [ k ];

		gpu->font_sizes [ g ] = font_sizes [ g ];

	}

	gpu->set_fonts ( );
	pending = base::max ( pending, 3 );

}

void ui::app::set_theme ( bool value ) {

	light = value;
	pending = base::max ( pending, 3 );

}

bool ui::app::setup ( render::gpu* device, void* window_handle ) {

	gpu = device;
	window = window_handle;
	widgets = new widget [ widget_room ];
	x86::prepare ( );
	theme_mix = light ? 1.0f : 0.0f;
	update_theme ( );
	log ( log_kind::INFO, L"Plumb is ready. Open a binary with Ctrl+O or drop one on the window." );

	return true;

}

void ui::app::rebuild_gpu ( render::gpu* device ) {

	gpu = device;
	pending = base::max ( pending, 3 );
	assets_model_uploaded = -1;
	assets_skin_uploaded = -1;
	assets_tex_uploaded = -1;
	assets_textures_uploaded = -1;
	assets_overlay_uploaded = -1;

}

void ui::app::shutdown ( ) {

	if ( persist )
		save_settings ( );

	wait_analysis ( );

	if ( autosave )
		save_project ( );

	files::settle ( );
	file.close ( );

	if ( db ) {

		delete db;
		db = nullptr;

	}

	if ( building ) {

		delete building;
		building = nullptr;

	}

}

void ui::app::resize ( int32_t width_px, int32_t height_px, float dpi_scale ) {

	width = base::max ( width_px, 1 );
	height = base::max ( height_px, 1 );
	dpi = dpi_scale;
	pending = base::max ( pending, 2 );

}

void ui::app::set_maximized ( bool value ) {

	maximized = value;
	pending = base::max ( pending, 2 );

}

void ui::app::set_focus ( bool value ) {

	focused = value;
	pending = base::max ( pending, 2 );

	if ( value )
		return;

	key_control = false;
	key_shift = false;
	key_alt = false;
	mouse_down = false;
	press_event = false;
	release_event = false;
	active_id = 0;
	dragging_split = 0;
	now->selecting = false;
	now->code_selecting = false;
	now->hex_selecting = false;

	for ( document& item : documents ) {

		item.state.selecting = false;
		item.state.code_selecting = false;
		item.state.hex_selecting = false;

	}

}

bool ui::app::busy ( ) const {

	return animating || pending > 0 || ( analysis_thread && !analysis_done );

}

bool ui::app::view_shown ( view kind ) const {

	for ( int32_t i = 0; i < pane_count; i++ ) {

		const pane& item = panes [ i ];

		if ( item.count <= 0 || item.active < 0 || item.active >= item.count )
			continue;

		int32_t slot = item.tabs [ item.active ];

		if ( slot >= 0 && slot < 16 && documents [ slot ].used && documents [ slot ].kind == kind )
			return true;

	}

	return false;

}

bool ui::app::gauge_frozen ( ) const {

	for ( const gauge::watch_entry& entry : gauge_entries ) {

		if ( entry.frozen )
			return true;

	}

	return false;

}

double ui::app::wake_after ( ) const {

	double best = -1.0;

	auto consider = [ & ] ( double seconds ) {

		if ( seconds > 0.0 && ( best < 0.0 || seconds < best ) )
			best = seconds;

	};

	if ( focused_field && focused ) {

		double since = clock - caret_time;

		if ( since < 30.0 ) {

			if ( since < 0.6 )
				consider ( 0.6 - since + 0.005 );
			else {

				double phase = since - 0.6;

				consider ( 0.53 - ( phase - static_cast < double > ( static_cast < int64_t > ( phase / 0.53 ) ) * 0.53 ) + 0.005 );

			}

		}

	}

	if ( debug_state.state == debugger::status::RUNNING )
		consider ( 0.1 );

	if ( gauge::process_open ( gauge_process ) ) {

		if ( gauge_frozen ( ) )
			consider ( gauge_freeze_every );

		if ( view_shown ( view::GAUGE ) || view_shown ( view::MEMORY ) )
			consider ( 0.25 );

	}

	if ( view_shown ( view::PROCESS ) )
		consider ( 2.0 );

	double now_time = base::seconds ( );

	consider ( view_shown ( view::GAUGE ) ? gauge_status.remaining ( now_time ) : -1.0 );
	consider ( view_shown ( view::MEMORY ) ? fit_status.remaining ( now_time ) : -1.0 );
	consider ( view_shown ( view::PROCESS ) ? proc_status.remaining ( now_time ) : -1.0 );
	consider ( view_shown ( view::WIRE ) ? wire_status.remaining ( now_time ) : -1.0 );

	if ( wire_on && view_shown ( view::WIRE ) )
		consider ( 0.25 );

	if ( tap_state.active || view_shown ( view::TAP ) )
		consider ( 0.2 );

	consider ( view_shown ( view::TAP ) ? tap_note.remaining ( now_time ) : -1.0 );
	consider ( view_shown ( view::ASSETS ) || assets_alone ? assets_note.remaining ( now_time ) : -1.0 );

	if ( best > 0.0 )
		return best;

	if ( caret_live && focused ) {

		double since = clock - blink_from;

		if ( since > 60.0 )
			return -1.0;

		if ( since < 0.6 )
			return 0.6 - since + 0.005;

		double phase = since - 0.6;

		return 0.53 - ( phase - static_cast < double > ( static_cast < int64_t > ( phase / 0.53 ) ) * 0.53 ) + 0.005;

	}

	return -1.0;

}

ui::request ui::app::take_request ( ) {

	request value = pending_request;

	pending_request = request::NONE;

	return value;

}

ui::pointer ui::app::cursor ( ) const {

	return wanted_cursor;

}

void ui::app::mouse_move ( float x, float y ) {

	mouse = math::vec2 ( x / dpi, y / dpi );
	mouse_inside = true;
	pending = base::max ( pending, 2 );

}

void ui::app::mouse_button ( int32_t button, bool down ) {

	if ( button == 1 ) {

		if ( down )
			right_event = true;

		pending = base::max ( pending, 2 );

		return;

	}

	if ( button == 2 ) {

		if ( down )
			middle_event = true;

		pending = base::max ( pending, 2 );

		return;

	}

	if ( button == 3 || button == 4 ) {

		if ( down )
			run ( button == 3 ? command::BACK : command::FORWARD );

		return;

	}

	if ( down ) {

		double now_time = base::seconds ( );
		float dx = mouse.x - press_at.x;
		float dy = mouse.y - press_at.y;

		press_event = true;
		mouse_down = true;
		key_control = platform::key_held ( keys::CONTROL );
		key_shift = platform::key_held ( keys::SHIFT );
		key_alt = platform::key_held ( keys::MENU );

		if ( now_time - last_press < 0.45 && dx * dx + dy * dy < 25.0f && !double_event_last )
			double_event = true;

		double_event_last = double_event;
		press_at = mouse;
		last_press = now_time;

	} else {

		release_event = true;
		mouse_down = false;

	}

	pending = base::max ( pending, 2 );

}

void ui::app::mouse_leave ( ) {

	mouse_inside = false;

	if ( !mouse_down )
		mouse = math::vec2 ( -1000.0f, -1000.0f );

	pending = base::max ( pending, 2 );

}

void ui::app::mouse_wheel ( float steps, bool horizontal, bool control ) {

	if ( horizontal )
		wheel_side += steps;
	else {

		if ( control != wheel_control )
			wheel_steps = 0.0f;

		wheel_steps += steps;
		wheel_control = control;

	}

	pending = base::max ( pending, 2 );

}

void ui::app::key_release ( uint32_t code ) {

	keys_held [ code & 0xFF ] = false;

}

void ui::app::release_keys ( ) {

	for ( bool& held : keys_held )
		held = false;

}

void ui::app::key ( uint32_t code, bool control, bool shift, bool alt ) {

	keys_held [ code & 0xFF ] = true;
	keys.push ( code );
	key_control = control;
	key_shift = shift;
	key_alt = alt;
	caret_time = clock;
	pending = base::max ( pending, 2 );

}

void ui::app::character ( wchar_t value ) {

	typed.push ( value );
	caret_time = clock;
	pending = base::max ( pending, 2 );

}

ui::hit ui::app::hit_test ( float x, float y ) const {

	math::vec2 at ( x / dpi, y / dpi );

	for ( int32_t i = hits.count ( ) - 1; i >= 0; i-- ) {

		const hit_rect& item = hits [ static_cast < size_t > ( i ) ];

		if ( item.area.contains ( at ) )
			return item.kind;

	}

	return title_area.contains ( at ) ? hit::CAPTION : hit::CLIENT;

}

ui::widget& ui::app::state ( uint64_t id ) {

	uint32_t slot = static_cast < uint32_t > ( id % static_cast < uint64_t > ( widget_room ) );

	for ( int32_t probe = 0; probe < widget_room; probe++ ) {

		widget& item = widgets [ slot ];

		if ( item.id == id ) {

			item.seen = frame_index;

			return item;

		}

		if ( item.id == 0 || item.seen + 600 < frame_index ) {

			item = widget ( );
			item.id = id;
			item.seen = frame_index;

			return item;

		}

		slot = ( slot + 1 ) % static_cast < uint32_t > ( widget_room );

	}

	return widgets [ id % static_cast < uint64_t > ( widget_room ) ];

}

bool ui::app::over ( math::rect area ) const {

	return mouse_inside && area.contains ( mouse );

}

math::rect ui::app::view_to_screen ( math::rect area ) const {

	if ( view_scale == 1.0f )
		return area;

	return math::rect ( view_pivot.x + ( area.x - view_pivot.x ) * view_scale, view_pivot.y + ( area.y - view_pivot.y ) * view_scale, area.w * view_scale, area.h * view_scale );

}

bool ui::app::interact ( uint64_t id, math::rect area, widget& item, hit kind ) {

	hit_rect entry = { id, view_to_screen ( area ), kind };

	next_hits.push ( entry );
	settle ( item.hover, hot == id ? 1.0f : 0.0f );
	settle ( item.press, active_id == id && mouse_down && hot == id ? 1.0f : 0.0f );

	return clicked_id == id;

}

void ui::app::scroll_region ( uint64_t id, math::rect area ) {

	hit_rect entry = { id, view_to_screen ( area ), hit::CLIENT };

	next_scrolls.push ( entry );

}

float ui::app::take_wheel ( uint64_t id, int32_t zoom_group ) {

	if ( scroll_hot != id || wheel_steps == 0.0f )
		return 0.0f;

	float value = wheel_steps;

	wheel_steps = 0.0f;

	if ( zoom_group > 0 && wheel_control ) {

		zoom_text ( value, zoom_group );

		return 0.0f;

	}

	return value;

}

void ui::app::zoom_text ( float steps, int32_t group ) {

	float& zoom = group == 2 ? code_zoom : listing_zoom;

	zoom = base::clamp ( zoom * math::exp ( steps * 0.0953f ), 0.6f, 3.0f );

	if ( zoom > 0.97f && zoom < 1.03f )
		zoom = 1.0f;

	pending = base::max ( pending, 2 );

}

void ui::app::tip ( uint64_t id, const wchar_t* text, math::rect anchor ) {

	if ( hot != id || !text || mouse_down )
		return;

	tip_candidate = id;
	tip_candidate_text = text;
	tip_candidate_anchor = anchor;

}

void ui::app::settle ( float& value, float target ) {

	value = target;

}

void ui::app::glide ( scroller& item, float limit, float unit ) {

	float pixels = base::max ( unit * dpi, 0.001f );

	item.limit = base::max ( limit, 0.0f );
	item.target = base::clamp ( item.target, 0.0f, item.limit );
	item.offset = item.target;
	item.shown = math::round ( item.offset * pixels ) / pixels;

}

bool ui::app::begin_frame ( double seconds ) {

	if ( last < 0.0 )
		last = seconds;

	dt = fixed_step ? 1.0f / 60.0f : static_cast < float > ( base::clamp ( seconds - last, 0.0, 0.05 ) );
	last = seconds;
	clock = seconds;
	animating = false;
	wanted_cursor = pointer::ARROW;
	w = static_cast < float > ( width ) / dpi;
	h = static_cast < float > ( height ) / dpi;
	frame_index++;

	return true;

}

void ui::app::begin_input ( ) {

	hot = 0;
	scroll_hot = 0;

	if ( mouse_inside || mouse_down ) {

		for ( int32_t i = hits.count ( ) - 1; i >= 0; i-- ) {

			if ( hits [ static_cast < size_t > ( i ) ].area.contains ( mouse ) ) {

				hot = hits [ static_cast < size_t > ( i ) ].id;

				break;

			}

		}

		for ( int32_t i = scrolls.count ( ) - 1; i >= 0; i-- ) {

			if ( scrolls [ static_cast < size_t > ( i ) ].area.contains ( mouse ) ) {

				scroll_hot = scrolls [ static_cast < size_t > ( i ) ].id;

				break;

			}

		}

	}

	clicked_id = 0;
	double_id = 0;
	right_id = 0;
	middle_id = 0;

	if ( press_event ) {

		active_id = hot;

		if ( double_event )
			double_id = hot;

		if ( focus_id && hot != focus_id && !palette_open && !prompt_open && !signature_open ) {

			focus_id = 0;
			focused_field = nullptr;

		}

	}

	if ( right_event )
		right_id = hot;

	if ( middle_event )
		middle_id = hot;

	if ( release_event && active_id && active_id == hot )
		clicked_id = active_id;

}

void ui::app::end_input ( ) {

	if ( release_event ) {

		active_id = 0;
		dragging_split = 0;
		now->hex_selecting = false;

		for ( document& item : documents )
			item.state.hex_selecting = false;

	}

	press_event = false;
	release_event = false;
	right_event = false;
	double_event = false;
	middle_event = false;
	wheel_steps = 0.0f;
	wheel_side = 0.0f;
	keys.clear ( );
	typed.clear ( );
	hits = base::move ( next_hits );
	next_hits.clear ( );
	scrolls = base::move ( next_scrolls );
	next_scrolls.clear ( );

	if ( tip_candidate && tip_candidate == tip_id )
		tip_time += dt;
	else {

		tip_time = 0.0f;
		tip_id = tip_candidate;

	}

	if ( tip_candidate ) {

		tip_text = tip_candidate_text;
		tip_anchor = tip_candidate_anchor;

		if ( tip_time < 0.6f )
			animating = true;

	}

	tip_candidate = 0;

	bool shown_peek = peek_target && peek_time >= 0.45f;

	if ( peek_candidate && peek_candidate == peek_target ) {

		peek_time += dt;
		peek_anchor = peek_candidate_anchor;

		if ( peek_time < 0.45f )
			animating = true;

	} else if ( peek_candidate && !( shown_peek && over ( peek_box ) ) ) {

		peek_target = peek_candidate;
		peek_anchor = peek_candidate_anchor;
		peek_time = 0.0f;
		animating = true;

	} else if ( !peek_candidate && !( shown_peek && over ( peek_box ) ) ) {

		peek_target = 0;
		peek_time = 0.0f;

	}

	peek_candidate = 0;

}

void ui::app::log ( log_kind kind, const wchar_t* text ) {

	if ( !text )
		return;

	const wchar_t* start = text;

	for ( const wchar_t* at = text; ; at++ ) {

		if ( *at == L'\n' || !*at ) {

			int32_t length = static_cast < int32_t > ( at - start );

			if ( length && start [ length - 1 ] == L'\r' )
				length--;

			if ( *at || length || at == text )
				add_log_line ( kind, start, length );

			if ( !*at )
				break;

			start = at + 1;

		}

	}

	output_scroll.target = 1e9f;
	pending = base::max ( pending, 2 );

}

void ui::app::add_log_line ( log_kind kind, const wchar_t* text, int32_t length ) {

	base::list < wchar_t > clean;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( text [ i ] == L'\t' ) {

			do
				clean.push ( L' ' );
			while ( clean.count ( ) % 4 );

		} else
			clean.push ( text [ i ] < 32 ? L' ' : text [ i ] );

	}

	clean.push ( 0 );

	log_line& line = output.emplace ( );

	line.kind = kind;
	line.text.set ( clean.data ( ) );
	line.time = base::seconds ( );

	if ( output.count ( ) > 50000 ) {

		output.remove_at ( 0 );
		output_anchor_line--;
		output_caret_line--;

		if ( output_anchor_line < 0 || output_caret_line < 0 ) {

			output_anchor_line = -1;
			output_caret_line = -1;

		}

	}

}

void ui::app::copy_text ( const wchar_t* text ) {

	if ( text )
		platform::clipboard_put ( window, text, base::text_length ( text ) );

}

void ui::app::layout ( ) {

	bool has = file.loaded ( );
	float top = metric::title;
	float bottom = h - metric::status;

	title_area = math::rect ( 0.0f, 0.0f, w, top );
	status_area = math::rect ( 0.0f, bottom, w, metric::status );
	settle ( welcome_show, has ? 0.0f : 1.0f );
	settle ( browser_show, browser_open && has ? 1.0f : 0.0f );
	settle ( output_show, output_open && has ? 1.0f : 0.0f );

	float file_show = 1.0f - welcome_show;
	float rail = metric::rail * file_show;

	float tall = bottom - top;

	dock_size [ 0 ] = base::clamp ( dock_size [ 0 ], 200.0f, base::max ( w * 0.45f, 200.0f ) );
	dock_size [ 1 ] = base::clamp ( dock_size [ 1 ], 200.0f, base::max ( w * 0.45f, 200.0f ) );
	dock_size [ 2 ] = base::clamp ( dock_size [ 2 ], 90.0f, base::max ( tall * 0.6f, 90.0f ) );

	float shows [ 2 ] = { has ? math::saturate ( browser_show ) : 0.0f, has ? math::saturate ( output_show ) : 0.0f };
	float side_show [ 3 ] = { 0.0f, 0.0f, 0.0f };
	float side_fit [ 3 ] = { dock_size [ 0 ], dock_size [ 1 ], dock_size [ 2 ] };

	for ( int32_t p = 0; p < 2; p++ )
		side_show [ static_cast < int32_t > ( docks [ p ] ) ] = base::max ( side_show [ static_cast < int32_t > ( docks [ p ] ) ], shows [ p ] );

	float excess = ( side_show [ 0 ] > 0.0f ? side_fit [ 0 ] : 0.0f ) + ( side_show [ 1 ] > 0.0f ? side_fit [ 1 ] : 0.0f ) + 420.0f - ( w - rail );

	if ( excess > 0.0f && side_show [ 1 ] > 0.0f ) {

		float cut = base::min ( excess, base::max ( side_fit [ 1 ] - 210.0f, 0.0f ) );

		side_fit [ 1 ] -= cut;
		excess -= cut;

	}

	if ( excess > 0.0f && side_show [ 0 ] > 0.0f ) {

		float cut = base::min ( excess, base::max ( side_fit [ 0 ] - 210.0f, 0.0f ) );

		side_fit [ 0 ] -= cut;
		excess -= cut;

	}

	float left = side_fit [ 0 ] * side_show [ 0 ];
	float right = excess > 0.0f ? 0.0f : side_fit [ 1 ] * side_show [ 1 ];
	float lower = side_fit [ 2 ] * side_show [ 2 ];

	rail_area = math::rect ( 0.0f, top, rail, tall );
	dock_areas [ 0 ] = math::rect ( rail, top, left, tall );
	dock_areas [ 1 ] = math::rect ( w - right, top, right, tall );
	center_area = math::rect ( dock_areas [ 0 ].right ( ), top, dock_areas [ 1 ].x - dock_areas [ 0 ].right ( ), tall );
	dock_areas [ 2 ] = math::rect ( center_area.x, bottom - lower, center_area.w, lower );
	view_area = math::rect ( center_area.x, top, center_area.w, dock_areas [ 2 ].y - top );

	for ( int32_t s = 0; s < 3; s++ )
		dock_shows [ s ] = side_show [ s ];

	math::rect* targets [ 2 ] = { &browser_area, &output_area };

	for ( int32_t s = 0; s < 3; s++ ) {

		float weight = 0.0f;
		float at = 0.0f;
		const math::rect& side = dock_areas [ s ];

		for ( int32_t p = 0; p < 2; p++ ) {

			if ( static_cast < int32_t > ( docks [ p ] ) == s )
				weight += shows [ p ];

		}

		for ( int32_t p = 0; p < 2; p++ ) {

			if ( static_cast < int32_t > ( docks [ p ] ) != s )
				continue;

			float share = weight > 0.0f ? shows [ p ] / weight : 0.0f;

			if ( s == 2 ) {

				*targets [ p ] = math::rect ( side.x + at, side.y, side.w * share, side.h );
				at += side.w * share;

			} else {

				*targets [ p ] = math::rect ( side.x, side.y + at, side.w, side.h * share );
				at += side.h * share;

			}

			if ( shows [ p ] <= 0.0f )
				*targets [ p ] = math::rect ( side.x, side.y, 0.0f, 0.0f );

		}

	}

	browser_fit = docks [ 0 ] == dock_side::BOTTOM ? browser_area.w : side_fit [ static_cast < int32_t > ( docks [ 0 ] ) ];

	float strip = has ? metric::strip : 0.0f;

	if ( pane_count == 2 ) {

		pane_split = base::clamp ( pane_split, 0.2f, 0.8f );

		float left = base::max ( view_area.w * pane_split, 200.0f );

		panes [ 0 ].area = math::rect ( view_area.x, view_area.y, left - 1.0f, view_area.h );
		panes [ 1 ].area = math::rect ( view_area.x + left, view_area.y, view_area.w - left, view_area.h );

	} else
		panes [ 0 ].area = view_area;

	auto snap = [ & ] ( math::rect value ) {

		float left = math::round ( value.x * dpi ) / dpi;
		float top_edge = math::round ( value.y * dpi ) / dpi;
		float right = math::round ( value.right ( ) * dpi ) / dpi;
		float bottom_edge = math::round ( value.bottom ( ) * dpi ) / dpi;

		return math::rect ( left, top_edge, right - left, bottom_edge - top_edge );

	};

	browser_area = snap ( browser_area );
	center_area = snap ( center_area );

	for ( int32_t s = 0; s < 3; s++ )
		dock_areas [ s ] = snap ( dock_areas [ s ] );
	output_area = snap ( output_area );
	view_area = snap ( view_area );

	for ( int32_t i = 0; i < pane_count; i++ ) {

		pane& item = panes [ i ];

		item.area = snap ( item.area );
		item.strip = snap ( math::rect ( item.area.x, item.area.y, item.area.w, strip ) );
		item.body = snap ( math::rect ( item.area.x, item.area.y + strip, item.area.w, item.area.h - strip ) );

	}

}

void ui::app::sync_window_title ( ) {

	if ( !window )
		return;

	base::writer wanted;

	if ( file.loaded ( ) && !file.name.empty ( ) )
		wanted.add ( file.name.get ( ) ).add ( dirty ? L" *" : L"" ).add ( L" - Plumb" );
	else
		wanted.add ( L"Plumb" );

	if ( !shown_title.empty ( ) && base::same_text ( shown_title.get ( ), wanted.text ( ) ) )
		return;

	shown_title.set ( wanted.text ( ) );
	platform::set_title ( window, wanted.text ( ) );

}

void ui::app::frame ( double seconds ) {

	begin_frame ( seconds );
	begin_input ( );
	caret_live = false;

	if ( analysis_done && ( !analysis_applied || building ) )
		analysis_finished ( );

	poll_debugger ( );
	gauge_tick ( );
	wire_tick ( );
	tap_tick ( );
	trace_tick ( );
	call_tick ( );
	patch_tick ( );
	protocol_tick ( );
	decrypt_tick ( );

	select_state ( current_document ( ) );
	handle_keys ( );
	select_state ( current_document ( ) );
	sync_window_title ( );

	if ( browser_open && browsing == panel::REFERENCES && file.loaded ( ) )
		refresh_references ( );
	update_theme ( );

	if ( fonts_dirty )
		apply_fonts ( );

	layout ( );
	canvas.begin ( gpu, dpi, math::vec2 ( 0.0f, 0.0f ), static_cast < float > ( clock ) );
	canvas.fill ( math::rect ( 0.0f, 0.0f, w, h ), 0.0f, ink ( tone::BASE ) );
	scene_wanted = false;
	editor_scene_wanted = false;

	if ( assets_fullscreen && !assets_has_model && !assets_has_particles ) {

		assets_fullscreen = false;
		pending_request = request::WINDOWED;

	}

	if ( assets_fullscreen ) {

		if ( assets_has_particles )
			draw_particle_view ( math::rect ( 0.0f, 0.0f, w, h ) );
		else
			draw_assets_model ( math::rect ( 0.0f, 0.0f, w, h ) );
		draw_tip ( );
		end_input ( );
		gpu->next_frame ( );
		gpu->prepare ( width, height );
		render_scene ( );
		gpu->draw ( canvas, gpu->chrome, nullptr, true, ink ( tone::BASE ) );

		if ( pending > 0 )
			pending--;

		return;

	}

	if ( !file.loaded ( ) && editor_alone )
		draw_particle_editor ( math::rect ( 0.0f, title_area.bottom ( ), w, status_area.y - title_area.bottom ( ) ) );
	else if ( !file.loaded ( ) && assets_alone )
		draw_assets_tool ( math::rect ( 0.0f, title_area.bottom ( ), w, status_area.y - title_area.bottom ( ) ) );
	else if ( welcome_show > 0.01f )
		draw_welcome ( math::rect ( 0.0f, title_area.bottom ( ), w, status_area.y - title_area.bottom ( ) ) );

	if ( file.loaded ( ) ) {

		canvas.push_alpha ( 1.0f - welcome_show );
		code_hover_line = -1;
		code_hover_col = -1;
		draw_panes ( );
		dock_handles ( );
		draw_output ( );
		draw_browser ( );
		draw_docks ( );
		draw_rail ( );
		draw_peeks ( );
		canvas.pop ( );

	}

	draw_status ( );
	draw_title ( );
	draw_menu ( );
	draw_palette ( );
	draw_dialogs ( );
	draw_settings ( );
	draw_colors ( );
	draw_prompt ( );
	draw_discard ( );
	draw_signature ( );
	draw_history ( );
	draw_tip ( );

	if ( focus_id && !focus_drawn && !palette_open && !prompt_open && !signature_open ) {

		focus_id = 0;
		focused_field = nullptr;

	}

	focus_drawn = false;

	end_input ( );
	gpu->next_frame ( );
	gpu->prepare ( width, height );
	render_scene ( );
	gpu->draw ( canvas, gpu->chrome, nullptr, true, ink ( tone::BASE ) );

	if ( pending > 0 )
		pending--;

}

void ui::app::render_scene ( ) {

	if ( !scene_wanted )
		return;

	if ( editor_scene_wanted ) {

		particle_render ( editor_scene, editor_player, editor_camera, editor_dark_backdrop );

		return;

	}

	if ( assets_has_particles ) {

		particle_render ( assets_particles, assets_player, assets_camera, false );

		return;

	}

	if ( !assets_has_model )
		return;

	gpu->scene_show_mesh ( true );
	gpu->particle_upload ( nullptr, 0, nullptr, 0 );

	if ( assets_model_uploaded != assets_model_revision ) {

		base::list < float > packed;

		packed.reserve ( static_cast < size_t > ( assets_model.vertices.count ( ) ) * 8 );

		for ( const assets::model_vertex& vertex : assets_model.vertices ) {

			for ( int32_t i = 0; i < 3; i++ )
				packed.push ( vertex.position [ i ] );

			for ( int32_t i = 0; i < 3; i++ )
				packed.push ( vertex.normal [ i ] );

			packed.push ( vertex.uv [ 0 ] );
			packed.push ( vertex.uv [ 1 ] );

		}

		gpu->scene_mesh ( packed.data ( ), assets_model.vertices.count ( ), assets_model.indices.data ( ), assets_model.indices.count ( ) );
		assets_model_uploaded = assets_model_revision;
		assets_anim_frame = assets_anim >= 0 ? -2 : assets_anim_frame;

	}

	assets_step_animation ( );

	base::list < int32_t > parts;

	assets_model_parts ( parts );

	if ( assets_textures_uploaded != assets_textures_revision ) {

		for ( int32_t slot = 0; slot < render::scene_material_slots - 1; slot++ ) {

			int32_t base_slot = slot * render::scene_map_count;
			const model_texture* item = slot < assets_model_textures.count ( ) ? &assets_model_textures [ static_cast < size_t > ( slot ) ] : nullptr;

			if ( item && !item->pixels.empty ( ) )
				gpu->scene_texture ( base_slot, item->pixels.data ( ), item->width, item->height, item->format );
			else
				gpu->scene_texture ( base_slot, nullptr, 0, 0, 0 );

			for ( int32_t m = 0; m < 3; m++ ) {

				const model_map* map = item ? &item->maps [ m ] : nullptr;

				if ( map && !map->pixels.empty ( ) )
					gpu->scene_texture ( base_slot + 1 + m, map->pixels.data ( ), map->width, map->height, map->format );
				else
					gpu->scene_texture ( base_slot + 1 + m, nullptr, 0, 0, 0 );

			}

			gpu->scene_material_flags ( slot, item ? item->flags : 0 );

		}

		assets_textures_uploaded = assets_textures_revision;

	}

	if ( assets_skin_uploaded != assets_skin_revision ) {

		if ( !assets_skin_pixels.empty ( ) )
			gpu->scene_texture ( ( render::scene_material_slots - 1 ) * render::scene_map_count, assets_skin_pixels.data ( ), assets_skin_info.width, assets_skin_info.height, assets_skin_info.format );
		else
			gpu->scene_texture ( ( render::scene_material_slots - 1 ) * render::scene_map_count, nullptr, 0, 0, 0 );

		const model_texture* source = nullptr;

		for ( const model_texture& item : assets_model_textures )
			if ( !source && !assets_paint_folder.empty ( ) && base::contains_folded ( item.material.get ( ), assets_paint_folder.get ( ) ) )
				source = &item;

		for ( int32_t m = 0; m < 3; m++ ) {

			int32_t target = ( render::scene_material_slots - 1 ) * render::scene_map_count + 1 + m;

			if ( source && !source->maps [ m ].pixels.empty ( ) )
				gpu->scene_texture ( target, source->maps [ m ].pixels.data ( ), source->maps [ m ].width, source->maps [ m ].height, source->maps [ m ].format );
			else
				gpu->scene_texture ( target, nullptr, 0, 0, 0 );

		}

		gpu->scene_material_flags ( render::scene_material_slots - 1, source ? source->flags : 0 );
		assets_skin_uploaded = assets_skin_revision;

	}

	if ( assets_overlay_uploaded != assets_overlay_revision ) {

		base::list < float > lines;

		assets_build_overlay ( lines );
		gpu->scene_lines ( lines.data ( ), lines.count ( ) / 8 );
		assets_overlay_uploaded = assets_overlay_revision;

	}

	gpu->scene_parts ( parts.data ( ), parts.count ( ) / 3 );
	gpu->scene_render ( scene_matrix, scene_light, scene_eye, scene_width, scene_height, ink ( tone::SUNKEN ) );

}