#include "ui/views/tap/tap.h"
#include "ui/views/wire/wire.h"
#include "ui/views/trace/trace.h"
#include "ui/views/call/call.h"
#include "ui/views/patches/patches.h"
#include "ui/views/protocol/protocol.h"
#include "ui/views/decrypt/decrypt.h"
#include "ui/views/assets/assets.h"
#include "ui/style/icons/icons.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"
#include "x86/decoder/decoder.h"
#include "x86/printer/printer.h"

const wchar_t* const ui::tap_register_names [ 16 ] = { L"RAX", L"RCX", L"RDX", L"RBX", L"RSP", L"RBP", L"RSI", L"RDI", L"R8", L"R9", L"R10", L"R11", L"R12", L"R13", L"R14", L"R15" };

void ui::app::draw_tap ( math::rect area ) {

	render::canvas& c = canvas;
	math::rect header ( area.x, area.y, area.w, metric::header );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::TAP, math::vec2 ( area.x + 19.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Tap", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );

	base::writer summary;

	if ( tap_mode == 1 ) {

		summary.number ( snap_timeline.items.count ( ) ).add ( snap_timeline.items.count ( ) == 1 ? L" snapshot" : L" snapshots" );

		if ( snap_changes.count ( ) )
			summary.add ( L", " ).number ( snap_changes.count ( ) ).add ( snap_changes.count ( ) == 1 ? L" field changed" : L" fields changed" );

	} else if ( tap_mode == 7 ) {

		if ( assets_archive.entries.empty ( ) )
			summary.add ( L"No archive open" );
		else
			summary.add ( assets::format_name ( assets_archive.format ) ).add ( L", " ).number ( assets_shown.count ( ) ).add ( L" of " ).number ( assets_archive.entries.count ( ) ).add ( L" files shown" );

	} else if ( tap_mode == 6 ) {

		int32_t keys = decrypt_state [ 0 ].keys.count ( ) + decrypt_state [ 1 ].keys.count ( );

		summary.number ( keys ).add ( keys == 1 ? L" key recovered" : L" keys recovered" );

		if ( decrypt_phase )
			summary.add ( L", reading memory" );

	} else if ( tap_mode == 5 ) {

		if ( protocol_ready )
			summary.number ( protocol_found.types.count ( ) ).add ( protocol_found.types.count ( ) == 1 ? L" message type, " : L" message types, " ).number ( protocol_found.messages ).add ( protocol_outgoing ? L" messages sent" : L" messages received" );
		else
			summary.add ( L"No protocol analyzed" );

	} else if ( tap_mode == 4 ) {

		int32_t on = 0;

		for ( const debugger::patch_spec& item : patch_items )
			on += item.applied ? 1 : 0;

		summary.number ( patch_items.count ( ) ).add ( patch_items.count ( ) == 1 ? L" patch, " : L" patches, " ).number ( on ).add ( L" applied" );

	} else if ( tap_mode == 3 ) {

		summary.number ( call_lines.count ( ) ).add ( call_lines.count ( ) == 1 ? L" call made" : L" calls made" );

		if ( call_waiting )
			summary.add ( L", waiting for the return" );

	} else if ( tap_mode == 2 ) {

		summary.number ( trace_items.count ( ) ).add ( trace_items.count ( ) == 1 ? L" function traced, " : L" functions traced, " ).grouped ( static_cast < uint64_t > ( trace_log.count ( ) ) ).add ( L" calls logged" );

	} else if ( tap_state.active ) {

		summary.add ( L"Watching 0x" ).hex ( tap_state.address ).add ( L", " ).number ( tap_state.size ).add ( tap_state.size == 1 ? L" byte, " : L" bytes, " ).add ( tap_state.reads ? L"reads and writes" : L"writes" ).add ( L", " ).grouped ( static_cast < uint64_t > ( tap_state.hits ) ).add ( tap_state.hits == 1 ? L" hit" : L" hits" );

		if ( tap_state.unknown )
			summary.add ( L", " ).number ( static_cast < int32_t > ( tap_state.unknown ) ).add ( L" unmatched" );

	} else if ( tap_rows.count ( ) )
		summary.add ( L"Stopped at 0x" ).hex ( tap_state.address ).add ( L", " ).grouped ( static_cast < uint64_t > ( tap_state.hits ) ).add ( L" hits" );
	else
		summary.add ( L"Nothing watched" );

	float summary_w = c.text ( summary.text ( ), render::font::SMALL, math::vec2 ( area.x + 64.0f, header.center ( ).y ), ink ( tone::INK_FAINT ) );

	if ( !tap_note.empty ( ) )
		c.text ( tap_note.get ( ), render::font::SMALL, math::vec2 ( header.right ( ) - 14.0f, header.center ( ).y ), ink ( tone::INK_FAINT ).fade ( tap_note.alpha ( base::seconds ( ) ) ), render::align::RIGHT, header.right ( ) - area.x - 64.0f - summary_w - 40.0f );

	math::rect modes ( area.x, header.bottom ( ), area.w, metric::header );
	float mx = area.x + 10.0f;
	const wchar_t* mode_labels [ 8 ] = { L"Writers", L"Snapshots", L"Trace", L"Call", L"Patches", L"Protocol", L"Decrypt", L"Assets" };

	c.fill ( modes, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( modes.x, modes.bottom ( ) - 1.0f, modes.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	for ( int32_t i = 0; i < 8; i++ ) {

		float mw = c.measure ( mode_labels [ i ], render::font::SMALL ) + 16.0f;

		if ( gauge_chip ( make_id ( "tap_mode", i ), math::rect ( mx, modes.y + 3.0f, mw, modes.h - 6.0f ), mode_labels [ i ], tap_mode == i, true ) )
			tap_mode = i;

		mx += mw + 2.0f;

	}

	math::rect body ( area.x, modes.bottom ( ), area.w, area.bottom ( ) - modes.bottom ( ) );

	if ( tap_mode == 1 )
		draw_snapshots ( body );
	else if ( tap_mode == 2 )
		draw_trace ( body );
	else if ( tap_mode == 3 )
		draw_call ( body );
	else if ( tap_mode == 4 )
		draw_patches ( body );
	else if ( tap_mode == 5 )
		draw_protocol ( body );
	else if ( tap_mode == 6 )
		draw_decrypt ( body );
	else if ( tap_mode == 7 )
		draw_assets ( body );
	else
		draw_tap_writers ( body );

}

void ui::app::draw_tap_writers ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	float chip_h = metric::field - 4.0f;
	math::rect bar ( area.x, area.y, area.w, metric::field + 8.0f );
	float x = area.x + 10.0f;
	float y = bar.y + 4.0f;
	const wchar_t* stop_label = L"Stop";
	const wchar_t* clear_label = L"Clear";
	const wchar_t* reads_label = L"Include reads";
	const wchar_t* here_label = L"Watch the cursor address";
	float w = wire_chip_width ( c, here_label );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( gauge_chip ( make_id ( "tap_here" ), math::rect ( x, y + 2.0f, w, chip_h ), here_label, false, debugger::active ( ) ) )
		tap_from_cursor ( );

	x += w + 2.0f;
	w = wire_chip_width ( c, reads_label );

	if ( gauge_chip ( make_id ( "tap_reads" ), math::rect ( x, y + 2.0f, w, chip_h ), reads_label, tap_reads, true ) )
		tap_reads = !tap_reads;

	x += w + 10.0f;
	w = wire_chip_width ( c, stop_label );

	if ( gauge_chip ( make_id ( "tap_stop" ), math::rect ( x, y + 2.0f, w, chip_h ), stop_label, false, tap_state.active ) )
		tap_stop ( );

	x += w + 2.0f;
	w = wire_chip_width ( c, clear_label );

	if ( gauge_chip ( make_id ( "tap_clear" ), math::rect ( x, y + 2.0f, w, chip_h ), clear_label, false, !tap_rows.empty ( ) ) ) {

		tap_rows.clear ( );
		tap_pick_pc = 0;

	}

	const debugger::tap_writer* chosen = nullptr;

	for ( const debugger::tap_writer& item : tap_rows ) {

		if ( item.pc == tap_pick_pc )
			chosen = &item;

	}

	float strip_h = chosen ? row_h * 5.0f + 10.0f : 0.0f;
	math::rect heads ( area.x, bar.bottom ( ), area.w, row_h + 4.0f );
	math::rect list ( area.x, heads.bottom ( ), area.w, base::max ( area.bottom ( ) - heads.bottom ( ) - strip_h, row_h * 2.0f ) );
	math::rect strip ( area.x, list.bottom ( ), area.w, area.bottom ( ) - list.bottom ( ) );
	bool wide = list.w >= 1000.0f;
	float gap = adv * 2.0f;
	float w_pc = adv * 10.0f;
	float w_count = adv * 7.0f;
	float w_value = adv * ( wide ? 14.0f : 8.0f );
	float w_thread = wide ? adv * 8.0f : 0.0f;
	float spare = list.w - 24.0f - w_pc - w_count * 2.0f - w_value - w_thread - gap * ( wide ? 6.0f : 5.0f );
	float w_where = math::floor ( spare * 0.5f );
	float w_code = spare - w_where;
	float x_pc = list.x + 12.0f;
	float x_where = x_pc + w_pc + gap;
	float x_writes = x_where + w_where + gap;
	float x_reads = x_writes + w_count + gap;
	float x_value = x_reads + w_count + gap;
	float x_text = x_value + w_value + gap;
	float x_thread = x_text + w_code + gap;

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( list, 0.0f, ink ( tone::BASE ) );
	c.text ( L"Offset", render::font::SMALL, math::vec2 ( x_pc, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Where", render::font::SMALL, math::vec2 ( x_where, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Writes", render::font::SMALL, math::vec2 ( x_writes, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Reads", render::font::SMALL, math::vec2 ( x_reads, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Value", render::font::SMALL, math::vec2 ( x_value, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Code", render::font::SMALL, math::vec2 ( x_text, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	if ( wide )
		c.text ( L"Thread", render::font::SMALL, math::vec2 ( x_thread, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t total = tap_rows.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "tap_rows", list, tap_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		tap_pick_pc = tap_rows [ static_cast < size_t > ( picked ) ].pc;

		if ( doubled )
			tap_jump ( );

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		const debugger::tap_writer& item = tap_rows [ static_cast < size_t > ( first + k ) ];
		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		base::writer where;
		base::writer value;
		wchar_t code [ 120 ] = { };
		x86::instruction ins;

		if ( item.pc == tap_pick_pc )
			c.fill ( math::rect ( list.x, ry, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		frame_symbol ( item.pc + 1, 0, where );

		const wchar_t* shown = where.text ( );
		const wchar_t* bang = shown;

		while ( *bang && *bang != L'!' )
			bang++;

		if ( *bang == L'!' )
			shown = bang + 1;

		value.number ( static_cast < int32_t > ( item.value ) );

		if ( wide && item.value > 9 )
			value.add ( L"  " ).hex ( item.value & 0xFFFFFFFFull );

		if ( x86::decode ( item.bytes, static_cast < size_t > ( item.length ), item.pc, true, ins ) )
			x86::format_text ( ins, code, 120, nullptr, 0 );

		uint64_t offset = debug_state.image_base && item.pc >= debug_state.image_base ? item.pc - debug_state.image_base : item.pc;

		c.text ( base::writer ( ).hex ( offset, 8 ).text ( ), render::font::MONO, math::vec2 ( x_pc, cy ), ink ( tone::ADDRESS ) );
		c.text ( shown, render::font::MONO, math::vec2 ( x_where, cy ), ink ( tone::FUNCTION ), render::align::LEFT, w_where );
		c.text ( base::writer ( ).number ( item.writes ).text ( ), render::font::MONO, math::vec2 ( x_writes, cy ), item.writes ? ink ( tone::WARNING ) : ink ( tone::INK_FAINT ) );
		c.text ( base::writer ( ).number ( item.reads ).text ( ), render::font::MONO, math::vec2 ( x_reads, cy ), item.reads ? ink ( tone::NUMBER ) : ink ( tone::INK_FAINT ) );
		c.text ( value.text ( ), render::font::MONO, math::vec2 ( x_value, cy ), ink ( tone::NUMBER ), render::align::LEFT, w_value );
		c.text ( code, render::font::MONO, math::vec2 ( x_text, cy ), item.verified || item.inferred ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), render::align::LEFT, w_code );

		if ( wide )
			c.text ( base::writer ( ).number ( static_cast < int32_t > ( item.thread ) ).text ( ), render::font::MONO, math::vec2 ( x_thread, cy ), ink ( tone::INK_FAINT ) );

	}

	if ( !total ) {

		const wchar_t* hint = !debugger::active ( ) ? L"Run the program under the debugger, then pick an address in Gauge or Fitting and choose What writes this." : ( tap_state.active ? L"Waiting for the program to touch that address." : L"Press Watch the cursor address, or use What writes this from Gauge or Fitting." );

		c.text ( hint, render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "tap_bar" ), list, tap_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

	if ( !chosen )
		return;

	float column = math::floor ( ( strip.w - 24.0f ) / 4.0f );

	c.fill ( strip, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( strip.x, strip.y, strip.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	base::writer caption;

	caption.add ( L"Registers at the last hit, thread " ).number ( static_cast < int32_t > ( chosen->thread ) ).add ( L", flags 0x" ).hex ( chosen->flags );
	c.text ( caption.text ( ), render::font::SMALL, math::vec2 ( strip.x + 12.0f, strip.y + row_h * 0.5f + 3.0f ), ink ( tone::INK_FAINT ) );

	for ( int32_t i = 0; i < 16; i++ ) {

		float cx = strip.x + 12.0f + static_cast < float > ( i % 4 ) * column;
		float cy = strip.y + row_h * ( 1.5f + static_cast < float > ( i / 4 ) ) + 5.0f;
		base::writer value;

		value.hex ( chosen->registers [ i ], 16 );
		c.text ( tap_register_names [ i ], render::font::MONO, math::vec2 ( cx, cy ), ink ( tone::INK_SOFT ) );
		c.text ( value.text ( ), render::font::MONO, math::vec2 ( cx + adv * 4.0f, cy ), ink ( tone::NUMBER ), render::align::LEFT, column - adv * 4.0f - 8.0f );

	}

}