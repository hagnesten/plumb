#ifdef PLUMB_HARNESS

#include "host/call_test/call_test.h"
#include "host/debug_test/debug_test.h"
#include "host/remote_test/remote_test.h"
#include "host/headless/capture.h"
#include "debugger/core/log/log.h"
#include "debugger/target/memory/memory.h"
#include "debugger/taps/calls/calls.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "platform/clock/clock.h"
#include "x86/decoder/decoder.h"

int32_t host::trace_value_after ( const wchar_t* line, const wchar_t* marker, int32_t fallback ) {

	int32_t length = base::text_length ( marker );

	for ( const wchar_t* at = line; *at; at++ ) {

		if ( !base::starts_with ( at, base::text_length ( at ), marker ) )
			continue;

		const wchar_t* cursor = at + length;
		bool negative = *cursor == 0x2212 || *cursor == L'-';
		int32_t value = 0;
		bool any = false;

		if ( negative )
			cursor++;

		while ( *cursor >= L'0' && *cursor <= L'9' ) {

			value = value * 10 + ( *cursor++ - L'0' );
			any = true;

		}

		return any ? ( negative ? -value : value ) : fallback;

	}

	return fallback;

}

bool host::call_test_mode ( ) {

	const wchar_t* target = argument ( L"--call-test" );
	const wchar_t* program = argument ( L"--debug-target" );

	if ( !target || !program )
		return false;

	base::list < char > out;
	base::list < debug_symbol > symbols;
	int32_t failures = 0;

	x86::prepare ( );
	parse_debug_symbols ( argument ( L"--debug-symbols" ), symbols );

	const debug_symbol* hit = find_debug_symbol ( symbols, L"game_hit" );
	const debug_symbol* gold = find_debug_symbol ( symbols, L"game_add_gold" );
	uint64_t entry = number_argument ( L"--debug-entry", 0 );

	if ( !hit || !gold || !entry || !debugger::start ( program, L"--nogfx --nonet --seconds 30", L"", entry, true ) ) {

		append ( out, base::writer ( ).add ( L"FAIL launch or symbols" ) );
		write_text ( target, out );

		return true;

	}

	debugger::snapshot now = remote_settle ( 0, 8000 );
	uint64_t base = now.image_base;

	remote_report ( out, L"entry", now, failures, now.state == debugger::status::PAUSED && base && now.pc == base + entry );

	debugger::trace_function functions [ 2 ];

	functions [ 0 ].rva = hit->rva;
	functions [ 0 ].name.set ( L"game_hit" );
	functions [ 0 ].arguments.set ( L"attacker={rcx}, target={rdx}, amount={r8:d}" );
	functions [ 0 ].result.set ( L"{rax:d}" );
	functions [ 1 ].rva = gold->rva;
	functions [ 1 ].name.set ( L"game_add_gold" );
	functions [ 1 ].arguments.set ( L"owner={rcx}, amount={rdx:d}" );
	functions [ 1 ].result.set ( L"{rax:d}" );
	debugger::set_trace_functions ( functions, 2 );

	uint32_t serial = now.serial;

	debugger::send ( debugger::order::CONTINUE );
	platform::sleep ( 7000 );
	debugger::send ( debugger::order::PAUSE );

	now = remote_settle ( serial, 8000 );

	base::list < debugger::trace_event > events;
	base::list < int64_t > counts;

	debugger::read_trace ( events, 0, counts );

	int32_t hits = 0;
	int32_t golds = 0;
	int32_t last_health = 0;
	int32_t last_gold = 0;
	bool health_falls = true;
	bool gold_rises = true;
	bool amounts_ok = true;

	for ( const debugger::trace_event& item : events ) {

		base::writer line;

		line.add ( L"event " ).number ( static_cast < int32_t > ( item.serial ) ).add ( L" thread " ).number ( static_cast < int32_t > ( item.thread ) ).add ( L": " ).add ( item.line.get ( ) );
		append ( out, line );

		if ( item.function == 0 ) {

			int32_t result = trace_value_after ( item.line.get ( ), L" = ", -9999 );

			amounts_ok = amounts_ok && trace_value_after ( item.line.get ( ), L"amount=", 0 ) == 3;
			health_falls = health_falls && ( !hits || result == last_health - 3 || result == 97 );
			last_health = result;
			hits++;

		} else if ( item.function == 1 ) {

			int32_t result = trace_value_after ( item.line.get ( ), L" = ", -9999 );

			amounts_ok = amounts_ok && trace_value_after ( item.line.get ( ), L"amount=", 0 ) == 5;
			gold_rises = gold_rises && ( !golds || result == last_gold + 5 );
			last_gold = result;
			golds++;

		}

	}

	remote_report ( out, L"game_hit was traced with a result each time", now, failures, hits >= 2 );
	remote_report ( out, L"game_add_gold was traced with a result each time", now, failures, golds >= 2 );
	remote_report ( out, L"arguments read as 3 and 5", now, failures, amounts_ok );
	remote_report ( out, L"health falls by 3 and gold rises by 5", now, failures, health_falls && gold_rises );
	remote_report ( out, L"call counters match the events", now, failures, counts.count ( ) == 2 && counts [ 0 ] >= hits && counts [ 1 ] >= golds );

	debugger::send ( debugger::order::STOP );
	now = remote_settle ( 0, 4000 );

	append ( out, base::writer ( ).add ( L"failures " ).number ( failures ) );
	write_text ( target, out );

	return true;

}

#endif