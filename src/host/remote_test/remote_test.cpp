#ifdef PLUMB_HARNESS

#include "host/remote_test/remote_test.h"
#include "host/headless/capture.h"
#include "debugger/target/memory/memory.h"
#include "debugger/target/modules/modules.h"
#include "debugger/target/regions/regions.h"
#include "debugger/traps/breakpoints/breakpoints.h"
#include "debugger/traps/conditions/conditions.h"
#include "debugger/core/log/log.h"
#include "debugger/remote/session/session.h"
#include "debugger/target/slots/slots.h"
#include "platform/clock/clock.h"
#include "x86/decoder/decoder.h"

debugger::snapshot host::remote_settle ( uint32_t after, int32_t limit_ms ) {

	debugger::snapshot now = debugger::read ( );

	for ( int32_t waited = 0; waited < limit_ms; waited += 10 ) {

		now = debugger::read ( );

		if ( now.serial > after && now.state != debugger::status::RUNNING )
			return now;

		platform::sleep ( 10 );

	}

	return now;

}

void host::remote_report ( base::list < char >& out, const wchar_t* step, const debugger::snapshot& now, int32_t& failures, bool ok ) {

	base::writer line;

	line.add ( ok ? L"ok   " : L"FAIL " ).add ( step ).add ( L": pc " ).hex ( now.pc ).add ( L" state " ).number ( static_cast < int32_t > ( now.state ) ).add ( L" note \"" ).add ( now.note ).add ( L"\"" );
	append ( out, line );

	if ( !ok )
		failures++;

}

debugger::snapshot host::remote_order ( debugger::order value, int32_t limit_ms ) {

	uint32_t serial = debugger::read ( ).serial;

	debugger::send ( value );

	return remote_settle ( serial, limit_ms );

}

bool host::remote_same ( const wchar_t* a, const wchar_t* b ) {

	while ( *a && *a == *b )
		a++, b++;

	return *a == *b;

}

bool host::remote_test_mode ( ) {

	const wchar_t* target = argument ( L"--gdb-test" );
	const wchar_t* address = argument ( L"--gdb-address" );

	if ( !target || !address )
		return false;

	base::list < char > out;
	int32_t failures = 0;
	x86::prepare ( );

	const uint64_t entry_rva = 0x1000;
	const wchar_t* architecture = argument ( L"--gdb-arch" );
	bool arm = architecture && remote_same ( architecture, L"arm64" );
	uint64_t unit = arm ? 4 : 1;
	uint64_t call_rva = arm ? 8 : 4;
	uint64_t after_rva = arm ? 12 : 9;
	const wchar_t* condition = arm ? L"x0 == 99999" : L"rax == 99999";

	if ( !debugger::remote::connect ( address, L"", entry_rva, true ) ) {

		append ( out, base::writer ( ).add ( L"FAIL connect refused" ) );
		write_text ( target, out );

		return true;

	}

	debugger::snapshot now = remote_settle ( 0, 8000 );
	uint64_t base = now.image_base;

	remote_report ( out, L"entry", now, failures, now.state == debugger::status::PAUSED && base && now.pc == base + entry_rva && remote_same ( now.note, L"Stopped at the entry point" ) );

	debugger::register_set expected = arm ? debugger::register_set::ARM64 : debugger::register_set::X86;

	remote_report ( out, L"register set and slots", now, failures, now.set == expected && now.registers [ debugger::set_stack_slot ( now.set, true ) ] == 0x7FFFFFFFE000ull && now.registers [ debugger::set_program_slot ( now.set, true ) ] == now.pc );

	now = remote_order ( debugger::order::STEP_INTO );
	remote_report ( out, L"step into", now, failures, now.pc == base + entry_rva + unit );

	uint32_t serial = debugger::read ( ).serial;

	debugger::run_to ( entry_rva + call_rva );
	now = remote_settle ( serial, 4000 );
	remote_report ( out, L"run to cursor", now, failures, now.pc == base + entry_rva + call_rva && remote_same ( now.note, L"Reached the cursor" ) );

	now = remote_order ( debugger::order::STEP_OVER );
	remote_report ( out, L"step over call", now, failures, now.pc == base + entry_rva + after_rva );

	uint64_t points [ 2 ] = { entry_rva + 0x10, entry_rva + 0x14 };

	debugger::set_breakpoints ( points, 2 );
	debugger::set_condition ( entry_rva + 0x10, condition );
	now = remote_order ( debugger::order::CONTINUE );
	remote_report ( out, L"conditional skip then breakpoint", now, failures, now.pc == base + entry_rva + 0x14 && remote_same ( now.note, L"Breakpoint" ) );

	uint8_t code [ 4 ] = { };
	bool read_ok = debugger::read_memory ( base + entry_rva + call_rva, code, 4 );

	remote_report ( out, L"read memory", now, failures, read_ok && ( arm ? ( code [ 3 ] & 0xFC ) == 0x94 : code [ 0 ] == 0xE8 ) );

	uint8_t patch [ 3 ] = { 0xAA, 0xBB, 0xCC };
	uint8_t back [ 3 ] = { };
	bool write_ok = debugger::write_memory ( base + entry_rva + 0x150, patch, 3 ) && debugger::read_memory ( base + entry_rva + 0x150, back, 3 );

	remote_report ( out, L"write memory", now, failures, write_ok && back [ 0 ] == 0xAA && back [ 2 ] == 0xCC );
	remote_report ( out, L"stack read", now, failures, now.stack_count == 64 );

	base::list < debugger::module_info > modules;
	base::list < debugger::memory_region > regions;

	debugger::modules ( modules );
	debugger::regions ( regions );
	remote_report ( out, L"modules and regions", now, failures, modules.count ( ) == 1 && regions.count ( ) == 2 );

	int32_t first_slot = debugger::set_register_find ( expected, true, arm ? L"x1" : L"rbx" );
	bool register_ok = first_slot >= 0 && debugger::write_register ( first_slot, 0x1234ABCDull );

	now = remote_order ( debugger::order::STEP_INTO );
	remote_report ( out, L"register write", now, failures, register_ok && now.registers [ first_slot ] == 0x1234ABCDull );

	debugger::set_breakpoints ( nullptr, 0 );
	debugger::set_condition ( entry_rva + 0x10, L"" );
	now = remote_order ( debugger::order::CONTINUE );
	remote_report ( out, L"run to exit", now, failures, now.state == debugger::status::EXITED );

	wchar_t line [ 300 ];

	while ( debugger::take_log ( line, 300 ) )
		append ( out, base::writer ( ).add ( L"log: " ).add ( line ) );

	append ( out, base::writer ( ).add ( L"failures " ).number ( failures ) );
	write_text ( target, out );
	debugger::remote::release ( );

	return true;

}

#endif
