#include "ui/tools/tap/actions/actions.h"
#include "base/clock/clock.h"
#include "platform/keys/keys.h"

bool ui::tap_row_before ( const debugger::tap_writer& a, const debugger::tap_writer& b ) {

	int32_t left = a.writes + a.reads;
	int32_t right = b.writes + b.reads;

	if ( left != right )
		return left > right;

	return a.pc < b.pc;

}

void ui::app::tap_tick ( ) {

	if ( !view_shown ( view::TAP ) && !tap_state.active )
		return;

	double now_time = base::seconds ( );

	if ( now_time - tap_polled < tap_poll_seconds )
		return;

	tap_polled = now_time;
	tap_state = debugger::read_tap ( tap_rows );

	if ( tap_state.active && !debugger::active ( ) ) {

		debugger::stop_tap ( );
		tap_state.active = false;

	}

	for ( int32_t i = 1; i < tap_rows.count ( ); i++ ) {

		debugger::tap_writer moving = tap_rows [ static_cast < size_t > ( i ) ];
		int32_t k = i - 1;

		while ( k >= 0 && tap_row_before ( moving, tap_rows [ static_cast < size_t > ( k ) ] ) ) {

			tap_rows [ static_cast < size_t > ( k + 1 ) ] = tap_rows [ static_cast < size_t > ( k ) ];
			k--;

		}

		tap_rows [ static_cast < size_t > ( k + 1 ) ] = moving;

	}

}

void ui::app::tap_start ( uint64_t address, int32_t size ) {

	if ( !debugger::active ( ) ) {

		tap_note.set ( L"Run the program under the debugger first." );
		show_view ( view::TAP, 0 );

		return;

	}

	show_view ( view::TAP, 0 );

	if ( !debugger::start_tap ( address, size, tap_reads ) ) {

		tap_note.set ( L"All four hardware breakpoints are in use. Clear one first." );

		return;

	}

	tap_pick_pc = 0;
	tap_scroll = scroller ( );
	tap_polled = 0.0;
	tap_note.set ( L"Watching. Let the program run to see what touches it." );

}

void ui::app::tap_stop ( ) {

	debugger::stop_tap ( );

	tap_state.active = false;
	tap_polled = 0.0;

}

void ui::app::tap_jump ( ) {

	if ( !tap_pick_pc )
		return;

	wire_jump ( tap_pick_pc + 1 );

}

void ui::app::tap_from_cursor ( ) {

	uint64_t address = 0;
	int32_t size = 4;

	if ( showing == view::GAUGE && watch_pick >= 0 && watch_pick < gauge_entries.count ( ) ) {

		const gauge::watch_entry& entry = gauge_entries [ static_cast < size_t > ( watch_pick ) ];

		if ( !gauge::watch_address ( entry, gauge_source ( ), gauge_modules, address ) ) {

			tap_note.set ( L"That address cannot be resolved right now." );

			return;

		}

		size = gauge::watch_size ( entry );

	} else if ( showing == view::GAUGE && gauge_result_pick >= 0 && gauge_session.started && !gauge_session.snapshot ) {

		address = gauge::result_address ( gauge_session, gauge_result_pick );
		size = gauge_session.size;

	} else if ( showing == view::MEMORY && memory_cursor >= 0 && memory_cursor < fit_rows.count ( ) ) {

		const fit_row& at = fit_rows [ static_cast < size_t > ( memory_cursor ) ];

		address = at.address;
		size = at.size > 0 ? at.size : 4;

	} else if ( showing == view::TAP && tap_state.address ) {

		address = tap_state.address;
		size = tap_state.size;

	} else if ( debug_state.image_base && file.loaded ( ) && now ) {

		address = now->cursor_address - file.base + debug_state.image_base;
		size = 4;

	}

	if ( !address ) {

		tap_note.set ( L"Pick an address in Gauge or Fitting first." );

		return;

	}

	tap_start ( address, size );

}

bool ui::app::tap_key ( uint32_t code ) {

	if ( code == keys::RETURN && tap_pick_pc ) {

		tap_jump ( );

		return true;

	}

	return false;

}