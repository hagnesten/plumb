#include "ui/tools/call/actions/actions.h"
#include "base/strings/strings.h"

void ui::app::call_select ( uint64_t file_address ) {

	call_target = file_address;
	call_typed = false;
	call_signature.set ( L"" );
	call_name.set ( L"" );

	wchar_t name [ 200 ];

	if ( symbol_name ( file_address, true, name, 200 ) )
		call_name.set ( name );
	else
		call_name.set ( base::writer ( ).add ( L"sub_" ).hex ( file_address ).text ( ) );

	const wchar_t* prototype = prototype_for ( file_address );

	if ( prototype && debugger::split_prototype ( prototype, call_parts ) ) {

		call_typed = true;
		call_signature.set ( prototype );

	}

}

void ui::app::call_capture ( uint64_t rva, uint64_t pointer, const wchar_t* rest ) {

	base::writer text;

	call_select ( rva + file.base );
	show_view ( view::TAP, 0 );
	tap_mode = 3;
	text.hex ( pointer ).add ( L" " ).add ( rest );
	base::copy_text ( text.text ( ), call_input.text, 256 );
	call_input.length = base::text_length ( call_input.text );
	call_input.caret = call_input.length;
	call_input.anchor = call_input.length;
	call_input.revision++;
	call_run ( );

}

void ui::app::call_use_cursor ( ) {

	if ( !now || !db || !analysis_applied ) {

		tap_note.set ( L"Open and analyze the program file first." );

		return;

	}

	int32_t index = db->function_at ( now->cursor_address );

	if ( index < 0 ) {

		tap_note.set ( L"The cursor is not inside a function." );

		return;

	}

	call_select ( db->functions [ static_cast < size_t > ( index ) ].start );
	show_view ( view::TAP, 0 );
	tap_mode = 3;

}

void ui::app::call_run ( ) {

	if ( !call_target ) {

		tap_note.set ( L"Choose a function first." );

		return;

	}

	base::writer text;
	debugger::call_line line;
	base::text why;

	text.add ( L"f " ).add ( call_input.text );

	if ( !debugger::split_call_line ( text.text ( ), line, why ) ) {

		tap_note.set ( why.empty ( ) ? L"Could not read the arguments." : why.get ( ) );

		return;

	}

	call_issue ( line );

}

void ui::app::call_command ( const wchar_t* rest ) {

	debugger::call_line line;
	base::text why;
	const wchar_t* at = rest;

	while ( *at == L' ' )
		at++;

	if ( !*at ) {

		call_use_cursor ( );

		return;

	}

	if ( !debugger::split_call_line ( at, line, why ) ) {

		log ( log_kind::WARN, why.empty ( ) ? L"call <function or .> [thread <id>] <arguments>" : why.get ( ) );

		return;

	}

	if ( base::same_text ( line.function.get ( ), L"." ) )
		call_use_cursor ( );
	else {

		uint64_t address = 0;

		if ( !parse_address ( line.function.get ( ), address ) ) {

			log ( log_kind::FAIL, base::writer ( ).add ( L"Nothing called \"" ).add ( line.function.get ( ) ).add ( L"\" in this image." ).text ( ) );

			return;

		}

		call_select ( address );
		show_view ( view::TAP, 0 );
		tap_mode = 3;

	}

	if ( call_target )
		call_issue ( line );

}

bool ui::app::call_issue ( const debugger::call_line& line ) {

	if ( !call_target || !file.loaded ( ) || !debug_state.image_base ) {

		tap_note.set ( L"Run the program under the debugger and choose a function first." );

		return false;

	}

	if ( debug_state.state != debugger::status::PAUSED ) {

		tap_note.set ( L"Pause the program first, then call." );

		return false;

	}

	debugger::call_request request;
	base::text why;

	request.function = call_target - file.base + debug_state.image_base;
	request.thread = line.thread;
	request.count = line.arguments.count ( );

	if ( call_typed && line.arguments.count ( ) < call_parts.count ) {

		tap_note.set ( base::writer ( ).add ( L"The prototype takes " ).number ( call_parts.count ).add ( L" arguments, " ).number ( line.arguments.count ( ) ).add ( L" given." ).text ( ) );

		return false;

	}

	for ( int32_t i = 0; i < line.arguments.count ( ); i++ ) {

		const wchar_t* type = call_typed && i < call_parts.count ? call_parts.types [ i ].get ( ) : L"";

		if ( !debugger::build_argument ( line.arguments [ static_cast < size_t > ( i ) ].get ( ), type, request.arguments [ i ], why ) ) {

			tap_note.set ( why.get ( ) );

			return false;

		}

	}

	if ( !debugger::request_call ( request, why ) ) {

		tap_note.set ( why.get ( ) );

		return false;

	}

	call_sent = request;
	call_waiting = true;
	tap_note.set ( L"Calling." );

	return true;

}

void ui::app::call_tick ( ) {

	if ( !call_waiting )
		return;

	debugger::call_report report = debugger::read_call ( );

	if ( report.state == debugger::call_state::PENDING || report.state == debugger::call_state::RUNNING ) {

		if ( !debugger::active ( ) )
			call_waiting = false;

		return;

	}

	call_waiting = false;

	base::writer line;
	bool real = false;
	bool single = false;

	if ( call_typed )
		real = debugger::real_result_type ( call_parts.result.get ( ), single );

	line.add ( call_name.get ( ) ).add ( L" ( " );
	debugger::format_call_arguments ( call_sent, call_typed ? &call_parts : nullptr, line );
	line.add ( L" )  ->  " );
	debugger::format_call_result ( report, real, single, line );

	if ( report.thread )
		line.add ( L"   thread " ).number ( static_cast < int32_t > ( report.thread ) );

	call_lines.push ( base::text ( line.text ( ) ) );
	call_marks.push ( report.state == debugger::call_state::RETURNED ? 0 : 1 );

	while ( call_lines.count ( ) > call_log_limit ) {

		call_lines.remove_at ( 0 );
		call_marks.remove_at ( 0 );

	}

	tap_note.set ( report.note.get ( ) );

}

void ui::app::call_abort ( ) {

	debugger::cancel_call ( );

}

void ui::app::call_clear ( ) {

	call_lines.clear ( );
	call_marks.clear ( );

}