#ifdef PLUMB_HARNESS

#include "host/tap_test/tap_test.h"
#include "host/debug_test/debug_test.h"
#include "host/remote_test/remote_test.h"
#include "host/headless/capture.h"
#include "debugger/core/log/log.h"
#include "debugger/target/memory/memory.h"
#include "debugger/taps/writers/writers.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "platform/clock/clock.h"
#include "x86/decoder/decoder.h"

bool host::tap_test_mode ( ) {

	const wchar_t* target = argument ( L"--tap-test" );
	const wchar_t* program = argument ( L"--debug-target" );

	if ( !target || !program )
		return false;

	base::list < char > out;
	base::list < debug_symbol > symbols;
	int32_t failures = 0;

	x86::prepare ( );
	parse_debug_symbols ( argument ( L"--debug-symbols" ), symbols );

	uint64_t entry = number_argument ( L"--debug-entry", 0 );
	uint64_t global = number_argument ( L"--tap-global", 0 );
	uint64_t field = number_argument ( L"--tap-field", 8 );
	bool reads = number_argument ( L"--tap-reads", 1 ) != 0;

	if ( !entry || !global ) {

		append ( out, base::writer ( ).add ( L"FAIL --debug-entry and --tap-global are needed" ) );
		write_text ( target, out );

		return true;

	}

	if ( !debugger::start ( program, L"--nogfx --nonet --seconds 30", L"", entry, true ) ) {

		append ( out, base::writer ( ).add ( L"FAIL launch" ) );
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

	remote_report ( out, L"read game state", now, failures, read_ok && player > 0x10000 && now.state == debugger::status::PAUSED );

	bool started = read_ok && debugger::start_tap ( player + field, 4, reads );

	remote_report ( out, L"start tap", now, failures, started );

	serial = now.serial;

	debugger::send ( debugger::order::CONTINUE );
	platform::sleep ( 4500 );
	debugger::send ( debugger::order::PAUSE );

	now = remote_settle ( serial, 8000 );

	base::list < debugger::tap_writer > writers;
	debugger::tap_info info = debugger::read_tap ( writers );

	base::writer head;

	head.add ( L"tap address " ).hex ( info.address ).add ( L" size " ).number ( info.size ).add ( L" hits " ).number ( static_cast < int32_t > ( info.hits ) ).add ( L" unknown " ).number ( static_cast < int32_t > ( info.unknown ) ).add ( L" writers " ).number ( writers.count ( ) );
	append ( out, head );

	bool wrote_in_damage = false;
	bool read_in_loop = false;
	bool all_verified = writers.count ( ) > 0;

	for ( const debugger::tap_writer& item : writers ) {

		const wchar_t* owner = frame_owner ( symbols, base, item.pc );
		base::writer line;

		line.add ( L"writer " ).add ( owner ).add ( L" rva " ).hex ( item.pc - base ).add ( L" length " ).number ( item.length ).add ( L" writes " ).number ( item.writes ).add ( L" reads " ).number ( item.reads ).add ( L" value " ).number ( static_cast < int32_t > ( item.value ) ).add ( item.verified ? L" verified" : ( item.inferred ? L" inferred" : L" guessed" ) );
		append ( out, line );

		if ( item.writes > 0 && base::same_text ( owner, L"take_damage" ) )
			wrote_in_damage = true;

		if ( item.reads > 0 && base::same_text ( owner, L"thread_main" ) )
			read_in_loop = true;

		all_verified = all_verified && ( item.verified || item.inferred );

	}

	remote_report ( out, L"writer found in take_damage", now, failures, wrote_in_damage );
	remote_report ( out, L"reader found in thread_main", now, failures, !reads || read_in_loop );
	remote_report ( out, L"every hit verified by address", now, failures, all_verified && info.unknown == 0 );

	debugger::stop_tap ( );
	debugger::send ( debugger::order::STOP );

	now = remote_settle ( 0, 4000 );

	append ( out, base::writer ( ).add ( L"failures " ).number ( failures ) );
	write_text ( target, out );

	return true;

}

#endif