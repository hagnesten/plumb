#include "ui/views/trace/trace.h"
#include "ui/views/wire/wire.h"

void ui::app::draw_trace ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	float chip_h = metric::field - 4.0f;
	math::rect bar ( area.x, area.y, area.w, metric::field + 8.0f );
	float x = area.x + 10.0f;
	float y = bar.y + 4.0f;
	const wchar_t* here_label = L"Trace the cursor function";
	const wchar_t* remove_label = L"Remove";
	const wchar_t* clear_label = L"Clear log";
	float w = wire_chip_width ( c, here_label );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( gauge_chip ( make_id ( "trace_here" ), math::rect ( x, y + 2.0f, w, chip_h ), here_label, false, debugger::active ( ) ) )
		trace_add_cursor ( );

	x += w + 10.0f;
	w = wire_chip_width ( c, remove_label );

	if ( gauge_chip ( make_id ( "trace_remove" ), math::rect ( x, y + 2.0f, w, chip_h ), remove_label, false, trace_pick >= 0 ) )
		trace_remove ( );

	x += w + 2.0f;
	w = wire_chip_width ( c, clear_label );

	if ( gauge_chip ( make_id ( "trace_clear" ), math::rect ( x, y + 2.0f, w, chip_h ), clear_label, false, !trace_log.empty ( ) ) )
		trace_clear ( );

	int32_t shown_rows = base::max ( 1, base::min ( trace_items.count ( ), trace_function_rows ) );
	math::rect heads ( area.x, bar.bottom ( ), area.w, row_h + 4.0f );
	math::rect functions ( area.x, heads.bottom ( ), area.w, row_h * static_cast < float > ( shown_rows ) );
	math::rect log_heads ( area.x, functions.bottom ( ), area.w, row_h + 4.0f );
	math::rect log ( area.x, log_heads.bottom ( ), area.w, base::max ( area.bottom ( ) - log_heads.bottom ( ), row_h * 2.0f ) );
	float gap = adv * 2.0f;
	float w_rva = adv * 10.0f;
	float w_calls = adv * 8.0f;
	float w_name = math::floor ( ( functions.w - 24.0f - w_rva - w_calls - gap * 4.0f ) * 0.3f );
	float w_args = functions.w - 24.0f - w_rva - w_calls - w_name - gap * 4.0f;
	float x_rva = functions.x + 12.0f;
	float x_name = x_rva + w_rva + gap;
	float x_calls = x_name + w_name + gap;
	float x_args = x_calls + w_calls + gap;

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( functions, 0.0f, ink ( tone::BASE ) );
	c.text ( L"Offset", render::font::SMALL, math::vec2 ( x_rva, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Function", render::font::SMALL, math::vec2 ( x_name, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Calls", render::font::SMALL, math::vec2 ( x_calls, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Arguments, result and condition", render::font::SMALL, math::vec2 ( x_args, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t total = trace_items.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "trace_functions", functions, trace_list_scroll, total, first, shift, doubled );

	if ( picked >= 0 )
		trace_pick = picked;

	c.push_clip ( functions );

	for ( int32_t k = 0; k < shown_rows + 1 && first + k < total; k++ ) {

		const debugger::trace_function& item = trace_items [ static_cast < size_t > ( first + k ) ];
		float ry = functions.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		int64_t calls = first + k < trace_counts.count ( ) ? trace_counts [ static_cast < size_t > ( first + k ) ] : 0;
		base::writer detail;

		if ( first + k == trace_pick )
			c.fill ( math::rect ( functions.x, ry, functions.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		detail.add ( item.arguments.get ( ) );

		if ( !item.result.empty ( ) )
			detail.add ( L"  ->  " ).add ( item.result.get ( ) );

		if ( !item.condition.empty ( ) )
			detail.add ( L"  if " ).add ( item.condition.get ( ) );

		c.text ( base::writer ( ).hex ( item.rva, 8 ).text ( ), render::font::MONO, math::vec2 ( x_rva, cy ), ink ( tone::ADDRESS ) );
		c.text ( item.name.get ( ), render::font::MONO, math::vec2 ( x_name, cy ), ink ( tone::FUNCTION ), render::align::LEFT, w_name );
		c.text ( base::writer ( ).grouped ( static_cast < uint64_t > ( calls ) ).text ( ), render::font::MONO, math::vec2 ( x_calls, cy ), calls ? ink ( tone::NUMBER ) : ink ( tone::INK_FAINT ) );
		c.text ( detail.text ( ), render::font::MONO, math::vec2 ( x_args, cy ), ink ( tone::INK_SOFT ), render::align::LEFT, w_args );

	}

	if ( !total ) {

		const wchar_t* hint = !debugger::active ( ) ? L"Run the program under the debugger, put the cursor in a function and choose Trace the cursor function." : L"Put the disassembly cursor inside a function and choose Trace the cursor function.";

		c.text ( hint, render::font::SMALL, math::vec2 ( functions.x + 14.0f, functions.y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, functions.w - 28.0f );

	}

	c.pop_clip ( );

	c.fill ( log_heads, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( log_heads.x, log_heads.y, log_heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( log_heads.x, log_heads.bottom ( ) - 1.0f, log_heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( base::writer ( ).grouped ( static_cast < uint64_t > ( trace_log.count ( ) ) ).add ( L" calls logged, newest first" ).text ( ), render::font::SMALL, math::vec2 ( log_heads.x + 12.0f, log_heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.fill ( log, 0.0f, ink ( tone::BASE ) );

	int32_t log_total = trace_log.count ( );
	int32_t log_first = 0;
	float log_shift = 0.0f;
	bool log_doubled = false;

	gauge_list ( "trace_log", log, trace_log_scroll, log_total, log_first, log_shift, log_doubled );

	float w_serial = adv * 7.0f;
	float w_thread = adv * 7.0f;
	float x_serial = log.x + 12.0f;
	float x_thread = x_serial + w_serial + gap;
	float x_line = x_thread + w_thread + gap;

	c.push_clip ( log );

	for ( int32_t k = 0; k < static_cast < int32_t > ( log.h / row_h ) + 2 && log_first + k < log_total; k++ ) {

		const debugger::trace_event& item = trace_log [ static_cast < size_t > ( log_total - 1 - ( log_first + k ) ) ];
		float ry = log.y + static_cast < float > ( k ) * row_h - log_shift;
		float cy = ry + row_h * 0.5f;

		c.text ( base::writer ( ).number ( static_cast < int64_t > ( item.serial ) ).text ( ), render::font::MONO, math::vec2 ( x_serial, cy ), ink ( tone::INK_FAINT ) );
		c.text ( base::writer ( ).number ( static_cast < int32_t > ( item.thread ) ).text ( ), render::font::MONO, math::vec2 ( x_thread, cy ), ink ( tone::INK_FAINT ) );
		c.text ( item.line.get ( ), render::font::MONO, math::vec2 ( x_line, cy ), ink ( tone::INK ), render::align::LEFT, log.right ( ) - x_line - 12.0f );

	}

	if ( !log_total ) {

		const wchar_t* hint = trace_items.empty ( ) ? L"Nothing traced yet." : L"Waiting for the program to call the traced functions.";

		c.text ( hint, render::font::SMALL, math::vec2 ( log.x + 14.0f, log.y + 14.0f ), ink ( tone::INK_FAINT ) );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "trace_bar" ), log, trace_log_scroll, static_cast < float > ( log_total ) + 1.0f, log.h / row_h );

}