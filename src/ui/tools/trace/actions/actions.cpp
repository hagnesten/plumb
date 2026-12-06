#include "ui/tools/trace/actions/actions.h"
#include "debugger/taps/formats/formats.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"

void ui::app::trace_apply ( ) {

	debugger::set_trace_functions ( trace_items.empty ( ) ? nullptr : trace_items.data ( ), trace_items.count ( ) );

}

void ui::app::trace_tick ( ) {

	if ( trace_items.empty ( ) && trace_log.empty ( ) )
		return;

	double now_time = base::seconds ( );

	if ( now_time - trace_polled < trace_poll_seconds )
		return;

	trace_polled = now_time;

	base::list < debugger::trace_event > fresh;

	debugger::read_trace ( fresh, trace_after, trace_counts );

	for ( const debugger::trace_event& item : fresh ) {

		trace_log.push ( item );

		if ( item.serial > trace_after )
			trace_after = item.serial;

	}

	while ( trace_log.count ( ) > trace_log_limit )
		trace_log.remove_at ( 0 );

}

void ui::app::trace_add_rva ( uint64_t rva, const wchar_t* name ) {

	if ( trace_items.count ( ) >= debugger::trace_function_limit ) {

		tap_note.set ( L"Sixteen functions are already traced. Remove one first." );

		return;

	}

	for ( const debugger::trace_function& item : trace_items ) {

		if ( item.rva == rva ) {

			tap_note.set ( L"That function is already traced." );

			return;

		}

	}

	debugger::trace_function made;

	made.rva = rva;
	made.name.set ( name );
	made.arguments.set ( L"rcx={rcx}, rdx={rdx}, r8={r8}, r9={r9}" );
	made.result.set ( L"{rax}" );

	if ( file.loaded ( ) ) {

		const wchar_t* prototype = prototype_for ( rva + file.base );
		base::text shown_name;
		base::text arguments;
		base::text result;

		if ( prototype && debugger::trace_from_prototype ( prototype, shown_name, arguments, result ) ) {

			made.arguments.set ( arguments.get ( ) );
			made.result.set ( result.get ( ) );

		}

	}

	trace_items.push ( made );
	trace_pick = trace_items.count ( ) - 1;
	trace_apply ( );
	tap_note.set ( L"Tracing. Let the program run to log calls." );

}

bool ui::app::trace_add ( uint64_t start ) {

	if ( !debugger::active ( ) ) {

		tap_note.set ( L"Run the program under the debugger first." );
		show_view ( view::TAP, 0 );
		tap_mode = 2;

		return false;

	}

	if ( !file.loaded ( ) || !db || !analysis_applied ) {

		tap_note.set ( L"Open and analyze the program file first." );

		return false;

	}

	int32_t index = db->function_at ( start );

	if ( index < 0 ) {

		tap_note.set ( L"The cursor is not inside a function." );

		return false;

	}

	uint64_t at = db->functions [ static_cast < size_t > ( index ) ].start;
	wchar_t name [ 200 ];

	if ( !symbol_name ( at, true, name, 200 ) ) {

		base::writer made;

		made.add ( L"sub_" ).hex ( at - file.base );
		base::copy_text ( made.text ( ), name, 200 );

	}

	show_view ( view::TAP, 0 );
	tap_mode = 2;
	trace_add_rva ( at - file.base, name );

	return true;

}

void ui::app::trace_capture ( uint64_t rva, const wchar_t* name ) {

	show_view ( view::TAP, 0 );
	tap_mode = 2;
	trace_add_rva ( rva, name );

}

void ui::app::trace_add_cursor ( ) {

	if ( !now ) {

		tap_note.set ( L"Put the cursor inside a function first." );

		return;

	}

	trace_add ( now->cursor_address );

}

void ui::app::trace_remove ( ) {

	if ( trace_pick < 0 || trace_pick >= trace_items.count ( ) )
		return;

	trace_items.remove_at ( static_cast < size_t > ( trace_pick ) );
	trace_pick = trace_items.empty ( ) ? -1 : base::min ( trace_pick, trace_items.count ( ) - 1 );
	trace_apply ( );

}

void ui::app::trace_clear ( ) {

	debugger::clear_trace ( );
	trace_log.clear ( );
	trace_counts.clear ( );
	trace_after = debugger::trace_serial;

}

void ui::app::trace_command ( const wchar_t* rest ) {

	const wchar_t* at = rest;

	while ( *at == L' ' )
		at++;

	const wchar_t* verb = at;

	while ( *at && *at != L' ' )
		at++;

	int32_t verb_length = static_cast < int32_t > ( at - verb );

	while ( *at == L' ' )
		at++;

	if ( verb_length == 3 && base::starts_with ( verb, 3, L"add" ) )
		trace_add_cursor ( );
	else if ( verb_length == 6 && base::starts_with ( verb, 6, L"remove" ) )
		trace_remove ( );
	else if ( verb_length == 5 && base::starts_with ( verb, 5, L"clear" ) )
		trace_clear ( );
	else if ( verb_length == 2 && base::starts_with ( verb, 2, L"if" ) && trace_pick >= 0 && trace_pick < trace_items.count ( ) ) {

		trace_items [ static_cast < size_t > ( trace_pick ) ].condition.set ( at );
		trace_apply ( );

	} else if ( verb_length == 4 && base::starts_with ( verb, 4, L"args" ) && *at && trace_pick >= 0 && trace_pick < trace_items.count ( ) ) {

		trace_items [ static_cast < size_t > ( trace_pick ) ].arguments.set ( at );
		trace_apply ( );

	} else
		log ( log_kind::WARN, L"trace add, trace remove, trace clear, trace if <condition> or trace args <format>" );

}