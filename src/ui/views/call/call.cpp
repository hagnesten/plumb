#include "ui/views/call/call.h"
#include "ui/views/wire/wire.h"
#include "ui/style/icons/icons.h"

void ui::app::draw_call ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;
	math::rect bar ( area.x, area.y, area.w, metric::field + 8.0f );
	float x = area.x + 10.0f;
	float y = bar.y + 4.0f;
	const wchar_t* here_label = L"Use the cursor function";
	const wchar_t* call_label = L"Call";
	const wchar_t* cancel_label = L"Cancel";
	const wchar_t* clear_label = L"Clear";
	bool paused = debug_state.state == debugger::status::PAUSED;
	float w = wire_chip_width ( c, here_label );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( gauge_chip ( make_id ( "call_here" ), math::rect ( x, y + 2.0f, w, chip_h ), here_label, false, true ) )
		call_use_cursor ( );

	x += w + 10.0f;

	float field_w = base::min ( call_field_width, base::max ( area.w - x - 220.0f, 160.0f ) );

	if ( text_field ( make_id ( "call_input" ), call_input, math::rect ( x, y, field_w, metric::field ), L"Arguments: 0x1F40 5 \"text\" 1.5 thread 1234", 0, render::font::MONO ) )
		call_run ( );

	x += field_w + 6.0f;
	w = wire_chip_width ( c, call_label );

	if ( gauge_chip ( make_id ( "call_run" ), math::rect ( x, y + 2.0f, w, chip_h ), call_label, false, paused && call_target && !call_waiting ) )
		call_run ( );

	x += w + 2.0f;
	w = wire_chip_width ( c, cancel_label );

	if ( gauge_chip ( make_id ( "call_cancel" ), math::rect ( x, y + 2.0f, w, chip_h ), cancel_label, false, call_waiting ) )
		call_abort ( );

	x += w + 2.0f;
	w = wire_chip_width ( c, clear_label );

	if ( gauge_chip ( make_id ( "call_clear" ), math::rect ( x, y + 2.0f, w, chip_h ), clear_label, false, !call_lines.empty ( ) ) )
		call_clear ( );

	math::rect heads ( area.x, bar.bottom ( ), area.w, row_h * 2.0f + 8.0f );
	math::rect log ( area.x, heads.bottom ( ), area.w, base::max ( area.bottom ( ) - heads.bottom ( ), row_h * 2.0f ) );

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( call_target ) {

		base::writer title;

		title.add ( call_name.get ( ) ).add ( L"  0x" ).hex ( call_target );
		c.text ( title.text ( ), render::font::MONO, math::vec2 ( heads.x + 12.0f, heads.y + row_h * 0.5f + 4.0f ), ink ( tone::FUNCTION ), render::align::LEFT, heads.w - 24.0f );
		c.text ( call_typed ? call_signature.get ( ) : L"No prototype known. Arguments are passed as plain numbers in RCX, RDX, R8 and R9 and then on the stack.", render::font::MONO, math::vec2 ( heads.x + 12.0f, heads.y + row_h * 1.5f + 4.0f ), call_typed ? ink ( tone::INK_SOFT ) : ink ( tone::INK_FAINT ), render::align::LEFT, heads.w - 24.0f );

	} else
		c.text ( L"Put the disassembly cursor inside a function and choose Use the cursor function, or type call <function> <arguments> in the command bar.", render::font::SMALL, math::vec2 ( heads.x + 12.0f, heads.y + row_h + 4.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, heads.w - 24.0f );

	c.fill ( log, 0.0f, ink ( tone::BASE ) );

	int32_t total = call_lines.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;

	gauge_list ( "call_log", log, call_scroll, total, first, shift, doubled );
	c.push_clip ( log );

	for ( int32_t k = 0; k < static_cast < int32_t > ( log.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t at = total - 1 - ( first + k );
		float cy = log.y + static_cast < float > ( k ) * row_h - shift + row_h * 0.5f;

		c.text ( call_lines [ static_cast < size_t > ( at ) ].get ( ), render::font::MONO, math::vec2 ( log.x + 12.0f, cy ), call_marks [ static_cast < size_t > ( at ) ] ? ink ( tone::WARNING ) : ink ( tone::INK ), render::align::LEFT, log.w - 24.0f );

	}

	if ( !total ) {

		const wchar_t* hint = !debugger::active ( ) ? L"Run the program under the debugger and pause it to call a function." : ( paused ? L"Type the arguments and press Call. The call runs on the thread that is stopped, or on thread <id>." : L"Pause the program first, then call." );

		c.text ( hint, render::font::SMALL, math::vec2 ( log.x + 14.0f, log.y + 14.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, log.w - 28.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "call_bar" ), log, call_scroll, static_cast < float > ( total ) + 1.0f, log.h / row_h );

}