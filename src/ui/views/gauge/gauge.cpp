#include "ui/views/gauge/gauge.h"
#include "ui/style/icons/icons.h"
#include "gauge/live/live.h"
#include "gauge/process/process.h"
#include "debugger/control/session/session.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"
#include "platform/keys/keys.h"

gauge::source ui::app::gauge_source ( ) {

	if ( gauge::process_open ( gauge_process ) )
		return gauge::process_source ( gauge_process );

	return gauge::live_source ( debug_state.wide ? 8 : 4 );

}

bool ui::app::gauge_ready ( ) {

	return gauge::process_open ( gauge_process ) || debugger::active ( );

}

void ui::app::gauge_open_process ( int32_t index ) {

	if ( index < 0 || index >= gauge_processes.count ( ) )
		return;

	const gauge::process_entry& item = gauge_processes [ static_cast < size_t > ( index ) ];

	gauge_attach ( item.id, item.name.get ( ) );

}

bool ui::app::gauge_attach ( uint32_t id, const wchar_t* name ) {

	base::writer line;

	if ( !gauge::open_process ( gauge_process, id, name ) ) {

		line.add ( L"Could not open " ).add ( name ).add ( L". It may need Plumb to run as administrator." );
		gauge_status.set ( line.text ( ) );

		return false;

	}

	gauge::reset ( gauge_session );
	gauge_paths = gauge::pointer_scan ( );
	gauge_modules_at = -10.0;
	gauge_picking = false;
	line.add ( L"Opened " ).add ( name ).add ( L", process " ).number ( id ).add ( gauge_process.wide ? L", 64-bit" : L", 32-bit" );
	gauge_status.set ( line.text ( ) );
	show_memory_tools ( );
	pending = base::max ( pending, 2 );

	return true;

}

void ui::app::show_memory_tools ( ) {

	uint64_t here = now ? now->cursor_address : 0;

	show_view ( view::MEMORY, here );
	show_view ( view::GAUGE, here );

}

void ui::app::gauge_use_debugger ( ) {

	gauge::close_process ( gauge_process );
	gauge::reset ( gauge_session );
	gauge_paths = gauge::pointer_scan ( );
	gauge_modules_at = -10.0;
	gauge_status.set ( debugger::active ( ) ? L"Reading the process under the debugger." : L"" );

	if ( debugger::active ( ) )
		show_memory_tools ( );

	pending = base::max ( pending, 2 );

}

void ui::app::draw_gauge_processes ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	math::rect bar ( area.x, area.y, area.w, metric::header + 4.0f );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Processes", render::font::SMALL_STRONG, math::vec2 ( bar.x + 12.0f, bar.center ( ).y ), ink ( tone::INK_SOFT ) );
	bool filter_enter = text_field ( make_id ( "gauge_process_filter" ), gauge_process_filter, math::rect ( bar.x + 90.0f, bar.y + 3.0f, base::min ( 260.0f, bar.w - 200.0f ), bar.h - 6.0f ), L"Filter by name or ID", icons::FILTER, render::font::UI );

	float bw = c.measure ( L"Refresh", render::font::SMALL ) + 16.0f;

	if ( gauge_chip ( make_id ( "gauge_process_refresh" ), math::rect ( bar.right ( ) - bw - 8.0f, bar.y + 4.0f, bw, bar.h - 8.0f ), L"Refresh", false, true ) || gauge_processes.empty ( ) )
		gauge::list_processes ( gauge_processes );

	base::list < int32_t > shown;
	wchar_t filter [ 257 ];

	base::copy_text ( gauge_process_filter.text, filter, base::min ( gauge_process_filter.length + 1, 257 ) );
	filter [ gauge_process_filter.length ] = 0;

	for ( int32_t i = 0; i < gauge_processes.count ( ); i++ ) {

		const gauge::process_entry& item = gauge_processes [ static_cast < size_t > ( i ) ];

		if ( filter [ 0 ] ) {

			base::writer id;

			id.number ( item.id );

			bool hit = false;
			const wchar_t* name = item.name.get ( );
			int32_t length = base::text_length ( filter );

			for ( int32_t k = 0; name [ k ] && !hit; k++ ) {

				int32_t m = 0;

				while ( m < length && name [ k + m ] && base::fold_case ( name [ k + m ] ) == base::fold_case ( filter [ m ] ) )
					m++;

				hit = m == length;

			}

			if ( !hit && !base::same_text ( id.text ( ), filter ) )
				continue;

		}

		shown.push ( i );

	}

	math::rect heads ( area.x, bar.bottom ( ), area.w, row_h );
	math::rect list ( area.x, heads.bottom ( ), area.w, area.bottom ( ) - heads.bottom ( ) );

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"ID", render::font::SMALL, math::vec2 ( list.x + 12.0f, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Name", render::font::SMALL, math::vec2 ( list.x + 90.0f, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.fill ( list, 0.0f, ink ( tone::BASE ) );

	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "gauge_processes", list, gauge_process_scroll, shown.count ( ), first, shift, doubled );

	if ( picked >= 0 ) {

		gauge_process_pick = shown [ static_cast < size_t > ( picked ) ];

		if ( doubled )
			gauge_open_process ( gauge_process_pick );

	}

	if ( filter_enter && !shown.empty ( ) )
		gauge_open_process ( shown [ 0 ] );

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < shown.count ( ); k++ ) {

		int32_t index = shown [ static_cast < size_t > ( first + k ) ];
		const gauge::process_entry& item = gauge_processes [ static_cast < size_t > ( index ) ];
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;
		base::writer id;

		if ( index == gauge_process_pick )
			c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		id.number ( item.id );
		c.text ( id.text ( ), render::font::MONO, math::vec2 ( list.x + 12.0f, ry ), ink ( tone::NUMBER ) );
		c.text ( item.name.get ( ), render::font::UI, math::vec2 ( list.x + 90.0f, ry ), item.id == gauge_process.id ? ink ( tone::ACCENT ) : ink ( tone::INK ), render::align::LEFT, list.w - 110.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "gauge_processes_bar" ), list, gauge_process_scroll, static_cast < float > ( shown.count ( ) ) + 1.0f, list.h / row_h );

}

bool ui::app::gauge_chip ( uint64_t id, math::rect chip, const wchar_t* label, bool picked, bool enabled ) {

	render::canvas& c = canvas;
	widget& item = state ( id );

	chip = math::rect ( math::round ( chip.x ), math::round ( chip.y ), math::round ( chip.w ), math::round ( chip.h ) );

	bool clicked = interact ( id, chip, item ) && enabled;
	float text_w = c.measure ( label, render::font::SMALL );

	c.fill ( chip, metric::radius, picked ? ink ( tone::ACCENT_SOFT ) : ( item.hover > 0.5f && enabled ? ink ( tone::HOVER ) : render::color ( 0.0f, 0.0f, 0.0f, 0.0f ) ) );
	c.text ( label, render::font::SMALL, math::vec2 ( chip.x + math::floor ( ( chip.w - text_w ) * 0.5f + 0.5f ), chip.center ( ).y ), picked ? ink ( tone::INK ) : ( enabled ? ink ( tone::INK_SOFT ) : ink ( tone::INK_FAINT ) ), render::align::LEFT );

	if ( item.hover > 0.5f && enabled )
		wanted_cursor = pointer::HAND;

	return clicked;

}

int32_t ui::app::gauge_list ( const char* name, math::rect list, scroller& scroll, int32_t total, int32_t& first, float& shift, bool& doubled ) {

	float row_h = metric::list_row;
	uint64_t id = make_id ( name );
	widget& surface = state ( id );
	float visible = list.h / row_h;

	scroll_region ( id, list );
	scroll.target -= take_wheel ( id ) * 3.0f;
	glide ( scroll, static_cast < float > ( total ) - visible + 1.0f, row_h );

	float offset = base::max ( scroll.shown, 0.0f );

	first = static_cast < int32_t > ( offset );
	shift = ( offset - static_cast < float > ( first ) ) * row_h;
	doubled = false;
	interact ( id, list, surface );

	if ( active_id == id && press_event ) {

		int32_t row = first + static_cast < int32_t > ( ( mouse.y - list.y + shift ) / row_h );

		if ( row >= 0 && row < total ) {

			doubled = double_event;

			return row;

		}

	}

	return -1;

}

void ui::app::gauge_scan ( bool first ) {

	gauge::source from = gauge_source ( );
	gauge::query q;
	gauge::scan_options options;
	base::writer problem;
	wchar_t a [ 257 ];
	wchar_t b [ 257 ];

	base::copy_text ( gauge_value.text, a, base::min ( gauge_value.length + 1, 257 ) );
	base::copy_text ( gauge_second.text, b, base::min ( gauge_second.length + 1, 257 ) );
	a [ gauge_value.length ] = 0;
	b [ gauge_second.length ] = 0;
	q.aligned = gauge_aligned;
	q.case_blind = gauge_case;
	options.writable_only = gauge_writable;

	if ( !gauge::build_query ( q, static_cast < gauge::value_type > ( gauge_type ), static_cast < gauge::rule > ( gauge_rule ), a, b, gauge_hex, problem ) ) {

		gauge_status.set ( problem.text ( ) );
		pending = base::max ( pending, 2 );

		return;

	}

	bool ok = first ? gauge::first_scan ( gauge_session, from, q, options, problem ) : gauge::next_scan ( gauge_session, from, q, options, problem );

	if ( !ok ) {

		gauge_status.set ( problem.text ( ) );
		pending = base::max ( pending, 2 );

		return;

	}

	base::writer line;

	line.grouped ( static_cast < uint64_t > ( gauge_session.total ) ).add ( gauge_session.total == 1 ? L" result" : L" results" );

	if ( gauge_session.truncated )
		line.add ( L" (stopped at the limit)" );

	if ( gauge_session.scanned >= ( 1ull << 20 ) )
		line.add ( L" from " ).grouped ( gauge_session.scanned >> 20 ).add ( L" MB" );
	else
		line.add ( L" from " ).grouped ( ( gauge_session.scanned + 1023 ) >> 10 ).add ( L" KB" );

	line.add ( L" in " ).fixed ( gauge_session.elapsed, 0 ).add ( L" ms, scan " ).number ( gauge_session.rounds );
	gauge_status.set ( line.text ( ) );
	gauge_result_pick = -1;
	gauge_paths_shown = false;
	gauge_scroll = scroller ( );

	if ( gauge_rule == static_cast < int32_t > ( gauge::rule::UNKNOWN ) )
		gauge_rule = static_cast < int32_t > ( gauge::rule::CHANGED );

	pending = base::max ( pending, 2 );

}

void ui::app::gauge_add_result ( int64_t index ) {

	if ( index < 0 || index >= gauge_session.total )
		return;

	remember_undo ( );

	gauge::watch_entry& entry = gauge_entries.emplace ( );

	entry.address = gauge::result_address ( gauge_session, index );
	entry.type = gauge_session.q.type;
	entry.length = gauge::is_sequence ( entry.type ) ? gauge_session.size : 0;
	entry.hex = gauge_hex;
	watch_pick = gauge_entries.count ( ) - 1;
	changed ( );
	pending = base::max ( pending, 2 );

}

void ui::app::gauge_add_path ( int32_t index ) {

	if ( index < 0 || index >= gauge_paths.paths.count ( ) )
		return;

	const gauge::pointer_path& path = gauge_paths.paths [ static_cast < size_t > ( index ) ];

	if ( path.module < 0 || path.module >= gauge_paths.modules.count ( ) )
		return;

	remember_undo ( );

	gauge::watch_entry& entry = gauge_entries.emplace ( );

	entry.pointer = true;
	entry.module.set ( gauge_paths.modules [ static_cast < size_t > ( path.module ) ].name.get ( ) );
	entry.path = path;
	entry.type = static_cast < gauge::value_type > ( gauge_path_type );
	entry.length = gauge_path_length;
	entry.description.set ( L"Pointer path" );
	watch_pick = gauge_entries.count ( ) - 1;
	changed ( );
	pending = base::max ( pending, 2 );

}

void ui::app::gauge_pointer_scan ( ) {

	if ( watch_pick < 0 || watch_pick >= gauge_entries.count ( ) ) {

		gauge_status.set ( L"Pick an entry in the address list to find pointers to it." );

		return;

	}

	gauge::source from = gauge_source ( );
	const gauge::watch_entry& entry = gauge_entries [ static_cast < size_t > ( watch_pick ) ];
	uint64_t target = 0;
	base::writer problem;
	gauge::pointer_options options;

	if ( !gauge::watch_address ( entry, from, gauge_modules, target ) ) {

		gauge_status.set ( L"That entry does not resolve right now." );

		return;

	}

	if ( !gauge::scan_pointers ( gauge_paths, from, target, options, problem ) ) {

		gauge_status.set ( problem.text ( ) );

		return;

	}

	gauge_path_type = static_cast < int32_t > ( entry.type );
	gauge_path_length = entry.length;

	base::writer line;

	line.grouped ( static_cast < uint64_t > ( gauge_paths.paths.count ( ) ) ).add ( gauge_paths.paths.count ( ) == 1 ? L" pointer path to " : L" pointer paths to " ).hex ( target ).add ( L", depth " ).number ( options.max_depth ).add ( L", offsets up to " ).hex ( static_cast < uint64_t > ( options.max_offset ) ).add ( L", " ).fixed ( gauge_paths.elapsed, 0 ).add ( L" ms" );

	if ( gauge_paths.truncated )
		line.add ( L" (stopped at the limit)" );

	gauge_status.set ( line.text ( ) );
	gauge_paths_shown = true;
	gauge_path_pick = -1;
	gauge_scroll = scroller ( );
	pending = base::max ( pending, 2 );

}

void ui::app::gauge_rescan ( ) {

	if ( gauge_paths.paths.empty ( ) ) {

		gauge_status.set ( L"Run a pointer scan first." );

		return;

	}

	gauge::source from = gauge_source ( );
	uint64_t target = 0;

	if ( watch_pick >= 0 && watch_pick < gauge_entries.count ( ) && !gauge_entries [ static_cast < size_t > ( watch_pick ) ].pointer )
		gauge::watch_address ( gauge_entries [ static_cast < size_t > ( watch_pick ) ], from, gauge_modules, target );

	int32_t kept = gauge::rescan_pointers ( gauge_paths, from, target );
	base::writer line;

	line.grouped ( static_cast < uint64_t > ( kept ) ).add ( kept == 1 ? L" path" : L" paths" );

	if ( target )
		line.add ( L" still lead to " ).hex ( target );
	else
		line.add ( L" still resolve" );

	gauge_status.set ( line.text ( ) );
	gauge_paths_shown = true;
	gauge_path_pick = -1;
	pending = base::max ( pending, 2 );

}

void ui::app::gauge_tick ( ) {

	if ( gauge::process_open ( gauge_process ) && clock - gauge_modules_at > 1.0 && !gauge::process_alive ( gauge_process ) ) {

		base::writer line;

		line.add ( gauge_process.name.get ( ) ).add ( L" has exited." );
		gauge::close_process ( gauge_process );
		gauge::reset ( gauge_session );
		gauge_status.set ( line.text ( ) );
		pending = base::max ( pending, 2 );

	}

	if ( !gauge_ready ( ) )
		return;

	bool live = view_shown ( view::GAUGE ) || view_shown ( view::MEMORY ) || gauge_frozen ( );

	if ( live && clock - gauge_modules_at > 2.0 ) {

		gauge::source from = gauge_source ( );

		if ( from.modules )
			from.modules ( from.context, gauge_modules );

		gauge_modules_at = clock;

	}

	if ( clock - gauge_freeze_at < gauge_freeze_every )
		return;

	gauge_freeze_at = clock;

	bool any = false;

	for ( const gauge::watch_entry& entry : gauge_entries )
		any = any || entry.frozen;

	if ( any )
		gauge::freeze_tick ( gauge_entries, gauge_source ( ), gauge_modules );

}

bool ui::app::gauge_key ( uint32_t code ) {

	if ( code == keys::DELETE_KEY&& watch_pick >= 0 && watch_pick < gauge_entries.count ( ) ) {

		remember_undo ( );
		gauge_entries.remove_at ( static_cast < size_t > ( watch_pick ) );
		watch_pick = base::min ( watch_pick, gauge_entries.count ( ) - 1 );
		changed ( );

		return true;

	}

	if ( code == keys::SPACE && watch_pick >= 0 && watch_pick < gauge_entries.count ( ) ) {

		gauge::watch_entry& entry = gauge_entries [ static_cast < size_t > ( watch_pick ) ];

		remember_undo ( );
		gauge::watch_freeze ( entry, gauge_source ( ), gauge_modules, !entry.frozen );
		changed ( );

		return true;

	}

	if ( code == keys::RETURN ) {

		if ( gauge_paths_shown )
			gauge_add_path ( gauge_path_pick );
		else
			gauge_add_result ( gauge_result_pick );

		return true;

	}

	return false;

}

void ui::app::begin_watch_edit ( int32_t row, int32_t column ) {

	if ( row < 0 || row >= gauge_entries.count ( ) )
		return;

	const gauge::watch_entry& entry = gauge_entries [ static_cast < size_t > ( row ) ];
	base::writer text;

	if ( column == 0 )
		text.add ( entry.description.get ( ) );
	else
		gauge::watch_text ( entry, gauge_source ( ), gauge_modules, text );

	watch_editing = row;
	watch_edit_column = column;
	set_field_text ( gauge_edit, column == 1 && base::same_text ( text.text ( ), L"??" ) ? L"" : text.text ( ) );
	focus_field ( make_id ( "watch_edit" ), gauge_edit, true );

}

void ui::app::finish_watch_edit ( ) {

	if ( watch_editing < 0 || watch_editing >= gauge_entries.count ( ) ) {

		watch_editing = -1;

		return;

	}

	gauge::watch_entry& entry = gauge_entries [ static_cast < size_t > ( watch_editing ) ];
	wchar_t text [ 257 ];

	base::copy_text ( gauge_edit.text, text, base::min ( gauge_edit.length + 1, 257 ) );
	text [ gauge_edit.length ] = 0;
	remember_undo ( );

	if ( watch_edit_column == 0 )
		entry.description.set ( text );
	else {

		base::writer problem;

		if ( !gauge::watch_write ( entry, gauge_source ( ), gauge_modules, text, problem ) )
			gauge_status.set ( problem.text ( ) );

	}

	watch_editing = -1;
	focus_id = 0;
	focused_field = nullptr;
	changed ( );

}

void ui::app::draw_gauge_controls ( math::rect area ) {

	render::canvas& c = canvas;
	float row = metric::field;
	float y = area.y + 6.0f;
	float x = area.x + 10.0f;
	bool started = gauge_session.started;
	bool sequence = gauge::is_sequence ( static_cast < gauge::value_type > ( gauge_type ) );

	c.text ( L"Type", render::font::SMALL, math::vec2 ( x, y + row * 0.5f ), ink ( tone::INK_FAINT ) );
	x += 62.0f;

	for ( int32_t i = 0; i < static_cast < int32_t > ( gauge::value_type::COUNT ); i++ ) {

		float w = c.measure ( gauge::type_names [ i ], render::font::SMALL ) + 16.0f;

		if ( gauge_chip ( make_id ( "gauge_type", i ), math::rect ( x, y + 2.0f, w, row - 4.0f ), gauge::type_names [ i ], gauge_type == i, !started ) ) {

			gauge_type = i;

			if ( gauge::is_sequence ( static_cast < gauge::value_type > ( i ) ) && gauge_rule != 0 )
				gauge_rule = 0;

		}

		x += w + 2.0f;

	}

	x += 16.0f;

	const int32_t* rules = sequence ? gauge_text_rules : ( started ? gauge_next_rules : gauge_first_rules );
	int32_t rule_count = sequence ? ( started ? 3 : 1 ) : ( started ? 10 : 5 );
	bool allowed = false;
	float rules_end = area.x + 10.0f + 62.0f;

	for ( int32_t i = 0; i < rule_count; i++ ) {

		allowed = allowed || rules [ i ] == gauge_rule;
		rules_end += c.measure ( gauge::rule_names [ rules [ i ] ], render::font::SMALL ) + 18.0f;

	}

	if ( !allowed )
		gauge_rule = rules [ 0 ];

	float limit = area.right ( ) - 10.0f;
	float second_x = rules_end + 16.0f;
	float second_y = y + row + 4.0f;

	auto toggle = [ & ] ( uint64_t id, const wchar_t* label, bool& value, bool enabled ) {

		float w = c.measure ( label, render::font::SMALL ) + 34.0f;

		if ( x + w <= limit || second_x + w > limit )
			gauge_toggle ( id, x, y, row, label, value, enabled );
		else
			gauge_toggle ( id, second_x, second_y, row, label, value, enabled );

	};

	toggle ( make_id ( "gauge_hex" ), L"Hex", gauge_hex, !gauge::is_real ( static_cast < gauge::value_type > ( gauge_type ) ) && !sequence );
	toggle ( make_id ( "gauge_aligned" ), L"Aligned", gauge_aligned, !started );
	toggle ( make_id ( "gauge_case" ), L"Ignore case", gauge_case, sequence && gauge_type != static_cast < int32_t > ( gauge::value_type::BYTES ) );
	toggle ( make_id ( "gauge_writable" ), L"Writable only", gauge_writable, !started );

	y += row + 4.0f;
	x = area.x + 10.0f;
	c.text ( L"Compare", render::font::SMALL, math::vec2 ( x, y + row * 0.5f ), ink ( tone::INK_FAINT ) );
	x += 62.0f;

	for ( int32_t i = 0; i < rule_count; i++ ) {

		const wchar_t* label = gauge::rule_names [ rules [ i ] ];
		float w = c.measure ( label, render::font::SMALL ) + 16.0f;

		if ( gauge_chip ( make_id ( "gauge_rule", rules [ i ] ), math::rect ( x, y + 2.0f, w, row - 4.0f ), label, gauge_rule == rules [ i ], true ) )
			gauge_rule = rules [ i ];

		x += w + 2.0f;

	}

	y += row + 6.0f;
	x = area.x + 10.0f;

	gauge::rule test = static_cast < gauge::rule > ( gauge_rule );
	bool wants_value = gauge::needs_value ( test ) || ( sequence && !started );
	float value_w = base::min ( 280.0f, area.w * 0.3f );
	const wchar_t* hint = sequence ? ( gauge_type == static_cast < int32_t > ( gauge::value_type::BYTES ) ? L"Bytes, like 48 8B ?? 05" : L"Text to find" ) : ( test == gauge::rule::INCREASED_BY || test == gauge::rule::DECREASED_BY ? L"Amount" : ( test == gauge::rule::BETWEEN ? L"From" : L"Value, like 100, -5 or 2.5" ) );

	if ( wants_value ) {

		if ( text_field ( make_id ( "gauge_value" ), gauge_value, math::rect ( x, y, value_w, row ), hint, icons::SEARCH, render::font::MONO ) )
			gauge_scan ( !started );

		x += value_w + 6.0f;

	} else {

		c.text ( started ? L"Compares every result with its value from the last scan." : L"Copies writable memory now, so the next scan can compare against it.", render::font::SMALL, math::vec2 ( x + 4.0f, y + row * 0.5f ), ink ( tone::INK_FAINT ) );
		x += value_w + 6.0f;

	}

	if ( gauge::needs_second ( test ) ) {

		c.text ( L"and", render::font::SMALL, math::vec2 ( x, y + row * 0.5f ), ink ( tone::INK_FAINT ) );
		x += 26.0f;

		if ( text_field ( make_id ( "gauge_second" ), gauge_second, math::rect ( x, y, 140.0f, row ), L"To", 0, render::font::MONO ) )
			gauge_scan ( !started );

		x += 146.0f;

	}

	if ( button ( make_id ( "gauge_first" ), math::rect ( x, y, 92.0f, row ), started ? L"New scan" : L"First scan", 0, !started ) ) {

		if ( started ) {

			gauge::reset ( gauge_session );
			gauge_status.set ( L"" );
			gauge_result_pick = -1;

			if ( !gauge::is_sequence ( static_cast < gauge::value_type > ( gauge_type ) ) )
				gauge_rule = 0;

		} else
			gauge_scan ( true );

	}

	x += 98.0f;

	if ( started && button ( make_id ( "gauge_next" ), math::rect ( x, y, 92.0f, row ), L"Next scan", 0, true ) )
		gauge_scan ( false );

}

void ui::app::gauge_toggle ( uint64_t id, float& x, float y, float row, const wchar_t* label, bool& value, bool enabled ) {

	render::canvas& c = canvas;
	float w = c.measure ( label, render::font::SMALL ) + 30.0f;
	math::rect chip ( x, y + 2.0f, w, row - 4.0f );
	widget& item = state ( id );

	if ( interact ( id, chip, item ) && enabled )
		value = !value;

	math::rect box ( chip.x + 6.0f, chip.center ( ).y - 6.0f, 12.0f, 12.0f );

	c.fill ( chip, metric::radius, item.hover > 0.5f && enabled ? ink ( tone::HOVER ) : render::color ( 0.0f, 0.0f, 0.0f, 0.0f ) );
	c.outline ( box, 2.0f, value ? ink ( tone::ACCENT ) : ink ( tone::SUNKEN ), 1.0f, value ? ink ( tone::ACCENT ) : ink ( tone::LINE_STRONG ) );

	if ( value )
		c.icon ( icons::CHECK, box.center ( ), 9.0f, ink ( tone::ACCENT_INK ) );

	c.text ( label, render::font::SMALL, math::vec2 ( box.right ( ) + 6.0f, chip.center ( ).y ), enabled ? ink ( tone::INK_SOFT ) : ink ( tone::INK_FAINT ) );
	x += w + 4.0f;

}

void ui::app::draw_gauge_results ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	math::rect bar ( area.x, area.y, area.w, metric::header );
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	float x = area.x + 10.0f;
	gauge::source from = gauge_source ( );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	float w = c.measure ( L"Results", render::font::SMALL ) + 16.0f;

	if ( gauge_chip ( make_id ( "gauge_tab", 0 ), math::rect ( x, bar.y + 3.0f, w, bar.h - 6.0f ), L"Results", !gauge_paths_shown, true ) )
		gauge_paths_shown = false;

	x += w + 2.0f;
	w = c.measure ( L"Pointer paths", render::font::SMALL ) + 16.0f;

	if ( gauge_chip ( make_id ( "gauge_tab", 1 ), math::rect ( x, bar.y + 3.0f, w, bar.h - 6.0f ), L"Pointer paths", gauge_paths_shown, !gauge_paths.paths.empty ( ) ) )
		gauge_paths_shown = true;

	math::rect heads ( area.x, bar.bottom ( ), area.w, row_h );
	math::rect list ( area.x, heads.bottom ( ), area.w, area.bottom ( ) - heads.bottom ( ) );
	float cx = list.x + 12.0f;

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( list, 0.0f, ink ( tone::BASE ) );

	if ( gauge_paths_shown ) {

		c.text ( L"Path", render::font::SMALL, math::vec2 ( cx, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
		c.text ( L"Value", render::font::SMALL, math::vec2 ( list.right ( ) - 14.0f, heads.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT );

		int32_t total = gauge_paths.paths.count ( );
		int32_t first = 0;
		float shift = 0.0f;
		bool doubled = false;
		int32_t picked = gauge_list ( "gauge_paths", list, gauge_scroll, total, first, shift, doubled );

		if ( picked >= 0 ) {

			gauge_path_pick = picked;

			if ( doubled )
				gauge_add_path ( picked );

		}

		c.push_clip ( list );

		for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

			const gauge::pointer_path& path = gauge_paths.paths [ static_cast < size_t > ( first + k ) ];
			float y = list.y + static_cast < float > ( k ) * row_h - shift;
			float ry = y + row_h * 0.5f;
			base::writer text;
			base::writer value;
			uint64_t landed = 0;

			if ( first + k == gauge_path_pick )
				c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

			gauge::describe_path ( gauge_paths.modules, path, text );

			if ( gauge::resolve_path ( from, gauge_paths.modules, path, landed ) )
				value.hex ( landed );
			else
				value.add ( L"??" );

			c.text ( text.text ( ), render::font::MONO, math::vec2 ( cx, ry ), ink ( tone::ADDRESS ), render::align::LEFT, list.w - adv * 18.0f );
			c.text ( value.text ( ), render::font::MONO, math::vec2 ( list.right ( ) - 14.0f, ry ), landed == gauge_paths.target ? ink ( tone::NUMBER ) : ink ( tone::WARNING ), render::align::RIGHT );

		}

		if ( !total )
			c.text ( L"No pointer paths. Pick an address list entry and press Pointer scan.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

		c.pop_clip ( );
		draw_scrollbar ( make_id ( "gauge_paths_bar" ), list, gauge_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

		return;

	}

	c.text ( L"Address", render::font::SMALL, math::vec2 ( cx, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Value", render::font::SMALL, math::vec2 ( cx + adv * 17.0f, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Previous", render::font::SMALL, math::vec2 ( cx + adv * 37.0f, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	bool listed = gauge_session.started && !gauge_session.snapshot;
	int32_t total = listed ? static_cast < int32_t > ( gauge_session.total ) : 0;
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "gauge_results", list, gauge_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		gauge_result_pick = picked;

		if ( doubled )
			gauge_add_result ( picked );

	}

	c.push_clip ( list );

	if ( gauge_session.started && gauge_session.snapshot ) {

		base::writer line;

		line.grouped ( static_cast < uint64_t > ( gauge_session.total ) ).add ( L" places are still in play. Narrow them down with Next scan to list them." );
		c.text ( line.text ( ), render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	} else if ( !gauge_session.started )
		c.text ( gauge_ready ( ) ? L"Pick a type, type a value and press First scan." : L"Open a process with Process above, or start one under the debugger.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );
	else if ( !total )
		c.text ( L"No matches. Start a new scan with a different value or type.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	int32_t size = gauge_session.size;

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int64_t index = first + k;
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;
		uint64_t address = gauge::result_address ( gauge_session, index );
		uint8_t before [ gauge::pattern_room ] = { };
		uint8_t now [ gauge::pattern_room ] = { };
		bool live = from.read && size > 0 && from.read ( from.context, address, now, static_cast < size_t > ( size ) );
		base::writer where;
		base::writer now_text;
		base::writer before_text;
		base::writer note;

		gauge::result_previous ( gauge_session, index, before, gauge::pattern_room );

		if ( index == gauge_result_pick )
			c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		where.hex ( address, debug_state.wide ? 12 : 8 );

		if ( live )
			gauge::format_value ( gauge_session.q.type, now, size, gauge_hex, now_text );
		else
			now_text.add ( L"??" );

		gauge::format_value ( gauge_session.q.type, before, size, gauge_hex, before_text );
		describe_pointer ( address, note );

		bool moved = live && __builtin_memcmp ( now, before, static_cast < size_t > ( size ) ) != 0;

		c.text ( where.text ( ), render::font::MONO, math::vec2 ( cx, ry ), ink ( tone::ADDRESS ) );
		c.text ( now_text.text ( ), render::font::MONO, math::vec2 ( cx + adv * 17.0f, ry ), moved ? ink ( tone::WARNING ) : ink ( tone::NUMBER ), render::align::LEFT, adv * 19.0f );
		c.text ( before_text.text ( ), render::font::MONO, math::vec2 ( cx + adv * 37.0f, ry ), ink ( tone::INK_FAINT ), render::align::LEFT, adv * 19.0f );

		if ( note.size ( ) )
			c.text ( note.text ( ), render::font::MONO, math::vec2 ( cx + adv * 57.0f, ry ), ink ( tone::FUNCTION ), render::align::LEFT, list.right ( ) - cx - adv * 57.0f - 20.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "gauge_results_bar" ), list, gauge_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void ui::app::draw_gauge_watches ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	math::rect bar ( area.x, area.y, area.w, metric::header );
	gauge::source from = gauge_source ( );
	bool picked_entry = watch_pick >= 0 && watch_pick < gauge_entries.count ( );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	float caption_w = c.measure ( L"Address list", render::font::SMALL_STRONG );
	float bx = bar.right ( ) - 8.0f;
	float bw = c.measure ( L"Rescan", render::font::SMALL ) + 16.0f;

	bx -= bw;

	if ( gauge_chip ( make_id ( "gauge_rescan" ), math::rect ( bx, bar.y + 3.0f, bw, bar.h - 6.0f ), L"Rescan", false, !gauge_paths.paths.empty ( ) ) )
		gauge_rescan ( );

	bw = c.measure ( L"Pointer scan", render::font::SMALL ) + 16.0f;
	bx -= bw + 2.0f;

	if ( gauge_chip ( make_id ( "gauge_pointer" ), math::rect ( bx, bar.y + 3.0f, bw, bar.h - 6.0f ), L"Pointer scan", false, picked_entry && gauge_ready ( ) ) )
		gauge_pointer_scan ( );

	bw = c.measure ( L"Anchor", render::font::SMALL ) + 16.0f;
	bx -= bw + 2.0f;

	if ( gauge_chip ( make_id ( "gauge_anchor" ), math::rect ( bx, bar.y + 3.0f, bw, bar.h - 6.0f ), L"Anchor", false, picked_entry && gauge_entries [ static_cast < size_t > ( watch_pick ) ].pointer && analysis_applied ) )
		pointers_anchor ( );

	bw = c.measure ( L"Writers", render::font::SMALL ) + 16.0f;
	bx -= bw + 2.0f;

	if ( gauge_chip ( make_id ( "gauge_tap" ), math::rect ( bx, bar.y + 3.0f, bw, bar.h - 6.0f ), L"Writers", false, picked_entry && debugger::active ( ) ) )
		tap_from_cursor ( );

	bw = c.measure ( L"Remove", render::font::SMALL ) + 16.0f;
	bx -= bw + 2.0f;

	if ( gauge_chip ( make_id ( "gauge_remove" ), math::rect ( bx, bar.y + 3.0f, bw, bar.h - 6.0f ), L"Remove", false, picked_entry ) )
		gauge_key ( keys::DELETE_KEY);

	if ( bar.x + 12.0f + caption_w + 10.0f < bx )
		c.text ( L"Address list", render::font::SMALL_STRONG, math::vec2 ( bar.x + 12.0f, bar.center ( ).y ), ink ( tone::INK_SOFT ) );

	math::rect heads ( area.x, bar.bottom ( ), area.w, row_h );
	math::rect list ( area.x, heads.bottom ( ), area.w, area.bottom ( ) - heads.bottom ( ) );
	float x_freeze = list.x + 10.0f;
	float x_name = list.x + 34.0f;
	float x_where = x_name + list.w * 0.28f;
	float x_type = x_where + list.w * 0.30f;
	float x_value = x_type + 64.0f;

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( list, 0.0f, ink ( tone::BASE ) );
	c.text ( L"Freeze", render::font::SMALL, math::vec2 ( x_freeze - 2.0f, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Description", render::font::SMALL, math::vec2 ( x_name + 10.0f, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Address", render::font::SMALL, math::vec2 ( x_where, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Type", render::font::SMALL, math::vec2 ( x_type, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Value", render::font::SMALL, math::vec2 ( x_value, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t total = gauge_entries.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "gauge_watches", list, watch_scroll, total, first, shift, doubled );

	if ( watch_editing >= 0 && focus_id != make_id ( "watch_edit" ) )
		watch_editing = -1;

	if ( picked >= 0 ) {

		watch_pick = picked;

		if ( mouse.x < x_name ) {

			gauge::watch_entry& entry = gauge_entries [ static_cast < size_t > ( picked ) ];

			remember_undo ( );

			if ( !gauge::watch_freeze ( entry, from, gauge_modules, !entry.frozen ) )
				gauge_status.set ( L"That entry does not resolve right now, so it cannot freeze." );

			changed ( );

		} else if ( doubled ) {

			if ( mouse.x >= x_value )
				begin_watch_edit ( picked, 1 );
			else if ( mouse.x >= x_where && mouse.x < x_type ) {

				uint64_t address = 0;

				if ( gauge::watch_address ( gauge_entries [ static_cast < size_t > ( picked ) ], from, gauge_modules, address ) )
					memory_go ( address, true );

			} else
				begin_watch_edit ( picked, 0 );

		}

	}

	c.push_clip ( list );

	if ( !total )
		c.text ( L"Double-click a result or a pointer path to keep it here.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t index = first + k;
		gauge::watch_entry& entry = gauge_entries [ static_cast < size_t > ( index ) ];
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;
		math::rect box ( x_freeze + 4.0f, ry - 6.0f, 12.0f, 12.0f );
		base::writer where;
		base::writer value;

		if ( index == watch_pick )
			c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		c.outline ( box, 2.0f, entry.frozen ? ink ( tone::ACCENT ) : ink ( tone::SUNKEN ), 1.0f, entry.frozen ? ink ( tone::ACCENT ) : ink ( tone::LINE_STRONG ) );

		if ( entry.frozen )
			c.icon ( icons::CHECK, box.center ( ), 9.0f, ink ( tone::ACCENT_INK ) );

		gauge::watch_where ( entry, gauge_modules, where );
		gauge::watch_text ( entry, from, gauge_modules, value );

		if ( watch_editing == index && watch_edit_column == 0 ) {

			if ( text_field ( make_id ( "watch_edit" ), gauge_edit, math::rect ( x_name, y + 1.0f, x_where - x_name - 8.0f, row_h - 2.0f ), L"Description", 0, render::font::UI ) )
				finish_watch_edit ( );

		} else
			c.text ( entry.description.empty ( ) ? L"No description" : entry.description.get ( ), render::font::UI, math::vec2 ( x_name + 10.0f, ry ), entry.description.empty ( ) ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, x_where - x_name - 18.0f );

		c.text ( where.text ( ), render::font::MONO, math::vec2 ( x_where, ry ), entry.pointer ? ink ( tone::GLOBAL ) : ink ( tone::ADDRESS ), render::align::LEFT, x_type - x_where - 8.0f );
		c.text ( gauge::type_names [ static_cast < int32_t > ( entry.type ) ], render::font::SMALL, math::vec2 ( x_type, ry ), ink ( tone::INK_SOFT ) );

		if ( watch_editing == index && watch_edit_column == 1 ) {

			if ( text_field ( make_id ( "watch_edit" ), gauge_edit, math::rect ( x_value - 6.0f, y + 1.0f, list.right ( ) - x_value - 6.0f, row_h - 2.0f ), L"New value", 0, render::font::MONO ) )
				finish_watch_edit ( );

		} else
			c.text ( value.text ( ), render::font::MONO, math::vec2 ( x_value, ry ), entry.frozen ? ink ( tone::ACCENT ) : ink ( tone::NUMBER ), render::align::LEFT, list.right ( ) - x_value - 12.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "gauge_watches_bar" ), list, watch_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void ui::app::draw_gauge ( math::rect area ) {

	render::canvas& c = canvas;
	math::rect header ( area.x, area.y, area.w, metric::header );
	math::rect controls ( area.x, header.bottom ( ), area.w, metric::field * 3.0f + 22.0f );
	math::rect body ( area.x, controls.bottom ( ), area.w, area.bottom ( ) - controls.bottom ( ) );
	float split = base::max ( 360.0f, body.w * 0.52f );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::GAUGE, math::vec2 ( area.x + 19.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Gauge", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );

	base::writer target;
	float hx = area.x + 86.0f;

	if ( gauge::process_open ( gauge_process ) )
		target.add ( L"Process: " ).add ( gauge_process.name.get ( ) ).add ( L" (" ).number ( gauge_process.id ).add ( L")" );
	else if ( debugger::active ( ) )
		target.add ( L"Process: under the debugger" );
	else
		target.add ( L"Process: none" );

	float tw = c.measure ( target.text ( ), render::font::SMALL ) + 16.0f;

	if ( gauge_chip ( make_id ( "gauge_process" ), math::rect ( hx, header.y + 3.0f, tw, header.h - 6.0f ), target.text ( ), gauge_picking, true ) ) {

		gauge_picking = !gauge_picking;

		if ( gauge_picking )
			gauge::list_processes ( gauge_processes );

	}

	hx += tw + 4.0f;

	if ( gauge::process_open ( gauge_process ) ) {

		float dw = c.measure ( debugger::active ( ) ? L"Use the debugger's process" : L"Close", render::font::SMALL ) + 16.0f;

		if ( gauge_chip ( make_id ( "gauge_close_process" ), math::rect ( hx, header.y + 3.0f, dw, header.h - 6.0f ), debugger::active ( ) ? L"Use the debugger's process" : L"Close", false, true ) )
			gauge_use_debugger ( );

		hx += dw + 4.0f;

	}

	if ( !gauge_status.empty ( ) )
		c.text ( gauge_status.get ( ), render::font::SMALL, math::vec2 ( header.right ( ) - 14.0f, header.center ( ).y ), ink ( tone::INK_FAINT ).fade ( gauge_status.alpha ( base::seconds ( ) ) ),render::align::RIGHT, header.right ( ) - hx - 30.0f );

	c.fill ( controls, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( controls.x, controls.bottom ( ) - 1.0f, controls.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	draw_gauge_controls ( controls );
	if ( gauge_picking )
		draw_gauge_processes ( math::rect ( body.x, body.y, split, body.h ) );
	else
		draw_gauge_results ( math::rect ( body.x, body.y, split, body.h ) );
	c.fill ( math::rect ( body.x + split, body.y, 1.0f, body.h ), 0.0f, ink ( tone::LINE ) );
	draw_gauge_watches ( math::rect ( body.x + split + 1.0f, body.y, body.w - split - 1.0f, body.h ) );

}