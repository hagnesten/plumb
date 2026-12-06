#ifdef PLUMB_HARNESS

#include "host/invoke_test/invoke_test.h"
#include "host/debug_test/debug_test.h"
#include "host/remote_test/remote_test.h"
#include "host/headless/capture.h"
#include "debugger/core/log/log.h"
#include "debugger/target/memory/memory.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "platform/clock/clock.h"
#include "x86/decoder/decoder.h"
#include <windows.h>
#include <tlhelp32.h>

debugger::call_report host::invoke_and_wait ( const debugger::call_request& request, debugger::snapshot& after, uint32_t serial ) {

	base::text why;
	debugger::call_report report;

	if ( !debugger::request_call ( request, why ) ) {

		report.state = debugger::call_state::REFUSED;
		report.note.set ( why.get ( ) );

		return report;

	}

	for ( int32_t waited = 0; waited < 8000; waited += 20 ) {

		report = debugger::read_call ( );

		if ( report.state != debugger::call_state::PENDING && report.state != debugger::call_state::RUNNING )
			break;

		platform::sleep ( 20 );

	}

	after = remote_settle ( serial, 4000 );

	return report;

}

uint32_t host::other_thread_of ( uint32_t process_id, uint32_t avoid ) {

	HANDLE snap = CreateToolhelp32Snapshot ( TH32CS_SNAPTHREAD, 0 );
	THREADENTRY32 entry = { };
	uint32_t found = 0;

	entry.dwSize = sizeof ( entry );

	if ( snap == INVALID_HANDLE_VALUE )
		return 0;

	for ( BOOL ok = Thread32First ( snap, &entry ); ok; ok = Thread32Next ( snap, &entry ) ) {

		if ( entry.th32OwnerProcessID == process_id && entry.th32ThreadID != avoid )
			found = entry.th32ThreadID;

	}

	CloseHandle ( snap );

	return found;

}

uint64_t host::system_function ( const wchar_t* module, const char* name ) {

	HMODULE handle = GetModuleHandleW ( module );

	return handle ? reinterpret_cast < uint64_t > ( GetProcAddress ( handle, name ) ) : 0;

}

bool host::invoke_test_mode ( ) {

	const wchar_t* target = argument ( L"--invoke-test" );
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
	uint64_t global = number_argument ( L"--tap-global", 0 );

	if ( !hit || !gold || !entry || !global || !debugger::start ( program, L"--nogfx --nonet --seconds 60", L"", entry, true ) ) {

		append ( out, base::writer ( ).add ( L"FAIL launch, symbols or --tap-global" ) );
		write_text ( target, out );

		return true;

	}

	debugger::snapshot now = remote_settle ( 0, 8000 );
	uint64_t base = now.image_base;

	remote_report ( out, L"entry", now, failures, now.state == debugger::status::PAUSED && base && now.pc == base + entry );

	uint32_t serial = now.serial;

	debugger::send ( debugger::order::CONTINUE );
	platform::sleep ( 1500 );
	debugger::send ( debugger::order::PAUSE );

	now = remote_settle ( serial, 8000 );

	uint64_t player = 0;
	bool read_ok = debugger::read_memory ( base + global, &player, 8 );

	remote_report ( out, L"paused with the game running", now, failures, read_ok && player > 0x10000 && now.state == debugger::status::PAUSED );

	debugger::snapshot before = now;
	debugger::snapshot after;
	debugger::call_request request;

	request.function = base + gold->rva;
	request.count = 2;
	request.arguments [ 0 ].bits = player;
	request.arguments [ 1 ].bits = 1000;

	debugger::call_report first = invoke_and_wait ( request, after, before.serial );

	append ( out, base::writer ( ).add ( L"call game_add_gold ( owner=0x" ).hex ( player ).add ( L", 1000 ) = " ).number ( static_cast < int32_t > ( first.rax ) ).add ( L" state " ).number ( static_cast < int32_t > ( first.state ) ).add ( L" on thread " ).number ( static_cast < int32_t > ( first.thread ) ) );

	request.arguments [ 1 ].bits = 1;

	debugger::snapshot again;
	debugger::call_report second = invoke_and_wait ( request, again, after.serial );

	append ( out, base::writer ( ).add ( L"call game_add_gold ( owner=0x" ).hex ( player ).add ( L", 1 ) = " ).number ( static_cast < int32_t > ( second.rax ) ) );

	remote_report ( out, L"game_add_gold returned and the second call saw the first", again, failures, first.state == debugger::call_state::RETURNED && second.state == debugger::call_state::RETURNED && static_cast < int32_t > ( second.rax ) == static_cast < int32_t > ( first.rax ) + 1 );
	remote_report ( out, L"registers were restored after the calls", again, failures, again.pc == before.pc && again.registers [ 4 ] == before.registers [ 4 ] && again.registers [ 0 ] == before.registers [ 0 ] && again.state == debugger::status::PAUSED );

	request = debugger::call_request ( );
	request.function = base + hit->rva;
	request.count = 3;
	request.arguments [ 0 ].bits = player;
	request.arguments [ 1 ].bits = player;
	request.arguments [ 2 ].bits = 5;

	debugger::snapshot third_state;
	debugger::call_report third = invoke_and_wait ( request, third_state, again.serial );
	debugger::snapshot fourth_state;
	debugger::call_report fourth = invoke_and_wait ( request, fourth_state, third_state.serial );

	append ( out, base::writer ( ).add ( L"call game_hit ( player, player, 5 ) = " ).number ( static_cast < int32_t > ( third.rax ) ).add ( L" then " ).number ( static_cast < int32_t > ( fourth.rax ) ) );

	remote_report ( out, L"game_hit took five more health each call", fourth_state, failures, third.state == debugger::call_state::RETURNED && fourth.state == debugger::call_state::RETURNED && static_cast < int32_t > ( fourth.rax ) == static_cast < int32_t > ( third.rax ) - 5 );

	uint64_t narrow = system_function ( L"kernel32.dll", "lstrlenA" );
	uint64_t wide = system_function ( L"kernel32.dll", "lstrlenW" );

	request = debugger::call_request ( );
	request.function = narrow;
	request.count = 1;
	request.arguments [ 0 ].kind = debugger::argument_kind::ANSI;
	request.arguments [ 0 ].text.set ( L"plumbgame" );

	debugger::snapshot narrow_state;
	debugger::call_report length_a = invoke_and_wait ( request, narrow_state, fourth_state.serial );

	request.function = wide;
	request.arguments [ 0 ].kind = debugger::argument_kind::WIDE;
	request.arguments [ 0 ].text.set ( L"typed text" );

	debugger::snapshot wide_state;
	debugger::call_report length_w = invoke_and_wait ( request, wide_state, narrow_state.serial );

	append ( out, base::writer ( ).add ( L"lstrlenA ( \"plumbgame\" ) = " ).number ( static_cast < int32_t > ( length_a.rax ) ).add ( L", lstrlenW ( L\"typed text\" ) = " ).number ( static_cast < int32_t > ( length_w.rax ) ) );

	remote_report ( out, L"string arguments are placed in the program", wide_state, failures, length_a.state == debugger::call_state::RETURNED && length_a.rax == 9 && length_w.state == debugger::call_state::RETURNED && length_w.rax == 10 );

	uint32_t chosen = other_thread_of ( now.process_id, now.thread_id );
	uint64_t thread_id_function = system_function ( L"kernel32.dll", "GetCurrentThreadId" );

	request = debugger::call_request ( );
	request.function = thread_id_function;
	request.thread = chosen;

	debugger::snapshot thread_state;
	debugger::call_report on_chosen = invoke_and_wait ( request, thread_state, wide_state.serial );

	append ( out, base::writer ( ).add ( L"GetCurrentThreadId on thread " ).number ( static_cast < int32_t > ( chosen ) ).add ( L" = " ).number ( static_cast < int32_t > ( on_chosen.rax ) ) );

	remote_report ( out, L"the call ran on the chosen thread", thread_state, failures, chosen && on_chosen.state == debugger::call_state::RETURNED && on_chosen.rax == chosen && on_chosen.thread == chosen );

	request = debugger::call_request ( );
	request.function = base + hit->rva;
	request.count = 3;
	request.arguments [ 2 ].bits = 1;

	debugger::snapshot crash_state;
	debugger::call_report crashed = invoke_and_wait ( request, crash_state, thread_state.serial );

	append ( out, base::writer ( ).add ( L"call game_hit ( 0, 0, 1 ) state " ).number ( static_cast < int32_t > ( crashed.state ) ).add ( L" code 0x" ).hex ( crashed.code ).add ( L" at 0x" ).hex ( crashed.fault_at ).add ( L" address 0x" ).hex ( crashed.fault_address ) );

	remote_report ( out, L"a crashing call is reported without killing the program", crash_state, failures, crashed.state == debugger::call_state::CRASHED && crashed.code == 0xC0000005 && crash_state.state == debugger::status::PAUSED );
	remote_report ( out, L"registers were restored after the crash", crash_state, failures, crash_state.pc == thread_state.pc && crash_state.registers [ 4 ] == thread_state.registers [ 4 ] && crash_state.registers [ 0 ] == thread_state.registers [ 0 ] );

	request = debugger::call_request ( );
	request.function = base + gold->rva;
	request.count = 2;
	request.arguments [ 0 ].bits = player;
	request.arguments [ 1 ].bits = 1;

	debugger::snapshot recover_state;
	debugger::call_report recovered = invoke_and_wait ( request, recover_state, crash_state.serial );

	remote_report ( out, L"calls still work after a crash", recover_state, failures, recovered.state == debugger::call_state::RETURNED && static_cast < int32_t > ( recovered.rax ) == static_cast < int32_t > ( second.rax ) + 1 );

	uint32_t resume_serial = recover_state.serial;

	debugger::send ( debugger::order::CONTINUE );
	platform::sleep ( 1500 );
	debugger::send ( debugger::order::PAUSE );

	debugger::snapshot alive = remote_settle ( resume_serial, 8000 );

	remote_report ( out, L"the program keeps running after the calls", alive, failures, alive.state == debugger::status::PAUSED );

	debugger::send ( debugger::order::STOP );
	now = remote_settle ( 0, 4000 );

	append ( out, base::writer ( ).add ( L"failures " ).number ( failures ) );
	write_text ( target, out );

	return true;

}

#endif