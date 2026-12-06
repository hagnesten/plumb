#ifdef PLUMB_HARNESS

#include "host/debug_test/debug_test.h"
#include "host/headless/capture.h"
#include "host/remote_test/remote_test.h"
#include "debugger/core/log/log.h"
#include "debugger/remote/session/session.h"
#include "debugger/target/memory/memory.h"
#include "debugger/traps/breakpoints/breakpoints.h"
#include "debugger/target/slots/slots.h"
#include "debugger/wire/exports/exports.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "platform/clock/clock.h"
#include "x86/decoder/decoder.h"

void host::parse_debug_symbols ( const wchar_t* text, base::list < debug_symbol >& out ) {

	out.clear ( );

	auto hex = [ ] ( const wchar_t*& at ) {

		uint64_t value = 0;

		if ( at [ 0 ] == L'0' && ( at [ 1 ] == L'x' || at [ 1 ] == L'X' ) )
			at += 2;

		for ( ;; at++ ) {

			wchar_t c = *at;
			int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) );

			if ( digit < 0 )
				break;

			value = value * 16 + static_cast < uint64_t > ( digit );

		}

		return value;

	};

	for ( const wchar_t* at = text; at && *at; ) {

		wchar_t name [ 128 ] = { };
		int32_t length = 0;

		while ( *at && *at != L'=' && length < 127 )
			name [ length++ ] = *at++;

		if ( *at != L'=' )
			break;

		at++;

		debug_symbol& item = out.emplace ( );

		item.name.set ( name );
		item.rva = hex ( at );

		if ( *at == L'+' ) {

			at++;
			item.size = hex ( at );

		}

		while ( *at && *at != L',' )
			at++;

		if ( *at == L',' )
			at++;

	}

}

const host::debug_symbol* host::find_debug_symbol ( const base::list < debug_symbol >& symbols, const wchar_t* name ) {

	for ( const debug_symbol& item : symbols ) {

		if ( base::same_text ( item.name.get ( ), name ) )
			return &item;

	}

	return nullptr;

}

const wchar_t* host::frame_owner ( const base::list < debug_symbol >& symbols, uint64_t base, uint64_t pc ) {

	for ( const debug_symbol& item : symbols ) {

		if ( pc >= base + item.rva && pc < base + item.rva + ( item.size ? item.size : 1 ) )
			return item.name.get ( );

	}

	return L"";

}

bool host::debug_test_mode ( ) {

	const wchar_t* target = argument ( L"--debug-test" );
	const wchar_t* program = argument ( L"--debug-target" );

	if ( !target || !program )
		return false;

	base::list < char > out;
	base::list < debug_symbol > symbols;
	int32_t failures = 0;

	x86::prepare ( );
	parse_debug_symbols ( argument ( L"--debug-symbols" ), symbols );

	const debug_symbol* twice = find_debug_symbol ( symbols, L"twice" );
	const debug_symbol* lanes = find_debug_symbol ( symbols, L"lanes" );
	uint64_t entry = number_argument ( L"--debug-entry", 0 );
	const wchar_t* trace_path = argument ( L"--debug-trace" );

	if ( !twice || !lanes || !entry ) {

		append ( out, base::writer ( ).add ( L"FAIL symbols twice, lanes and --debug-entry are needed" ) );
		write_text ( target, out );

		return true;

	}

	if ( !debugger::start ( program, L"", L"", entry, true ) ) {

		append ( out, base::writer ( ).add ( L"FAIL launch" ) );
		write_text ( target, out );

		return true;

	}

	debugger::snapshot now = remote_settle ( 0, 8000 );
	uint64_t base = now.image_base;

	remote_report ( out, L"entry", now, failures, now.state == debugger::status::PAUSED && base && now.pc == base + entry );

	uint64_t points [ 2 ] = { twice->rva, lanes->rva };

	debugger::set_breakpoints ( points, 2 );
	now = remote_order ( debugger::order::CONTINUE );
	remote_report ( out, L"breakpoint at twice", now, failures, now.pc == base + twice->rva );

	int32_t rdi = debugger::set_register_find ( now.set, true, L"rdi" );
	uint32_t serial = debugger::read ( ).serial;
	bool queued = rdi >= 0 && debugger::write_register ( rdi, 50 );

	now = remote_settle ( serial, 2000 );
	remote_report ( out, L"write rdi", now, failures, queued && now.registers [ rdi ] == 50 && now.pc == base + twice->rva );

	uint64_t flags = now.registers [ 17 ];

	serial = now.serial;
	debugger::write_register ( 17, flags ^ 0x1 );
	now = remote_settle ( serial, 2000 );
	remote_report ( out, L"toggle carry flag", now, failures, ( now.registers [ 17 ] & 0x1 ) != ( flags & 0x1 ) );

	serial = now.serial;
	debugger::write_register ( 17, flags );
	now = remote_settle ( serial, 2000 );

	if ( trace_path ) {

		serial = now.serial;

		bool started = debugger::start_trace ( 40, trace_path );

		now = remote_settle ( serial, 8000 );

		base::list < char > traced;
		int32_t lines = 0;

		if ( started && files::read ( trace_path, traced ) ) {

			for ( char c : traced )
				lines += c == '\n';

		}

		remote_report ( out, L"run trace", now, failures, started && lines >= 40 && now.state == debugger::status::PAUSED );

	}

	now = remote_order ( debugger::order::CONTINUE );
	remote_report ( out, L"breakpoint at lanes", now, failures, now.pc == base + lanes->rva );

	uint8_t pattern [ 32 ];

	for ( int32_t i = 0; i < 32; i++ )
		pattern [ i ] = static_cast < uint8_t > ( i * 7 + 1 );

	serial = now.serial;
	queued = debugger::write_vector ( 0, pattern, 32 );
	now = remote_settle ( serial, 2000 );

	bool same = now.vector_count >= 16 && now.avx;

	for ( int32_t i = 0; i < 32 && same; i++ )
		same = now.vectors [ 0 ] [ i ] == pattern [ i ];

	remote_report ( out, L"write ymm0", now, failures, queued && same );

	uint8_t low [ 16 ];

	for ( int32_t i = 0; i < 16; i++ )
		low [ i ] = static_cast < uint8_t > ( 0xF0 + i );

	serial = now.serial;
	debugger::write_vector ( 15, low, 16 );
	now = remote_settle ( serial, 2000 );
	remote_report ( out, L"write xmm15", now, failures, now.vectors [ 15 ] [ 0 ] == 0xF0 && now.vectors [ 15 ] [ 15 ] == 0xFF );

	debugger::set_breakpoints ( nullptr, 0 );

	debugger::exception_rule rules [ 1 ];

	rules [ 0 ].code = 10;
	rules [ 0 ].mode = debugger::fault_mode::BREAK;
	debugger::set_exception_rules ( rules, 1 );
	now = remote_order ( debugger::order::CONTINUE );
	remote_report ( out, L"break on SIGUSR1", now, failures, now.state == debugger::status::PAUSED && remote_same ( now.note, L"Program received SIGUSR1" ) );

	int32_t deep3 = -1;
	int32_t deep2 = -1;
	int32_t deep1 = -1;
	int32_t main_frame = -1;

	for ( int32_t i = 0; i < now.frame_count; i++ ) {

		const wchar_t* owner = frame_owner ( symbols, base, now.frames [ i ].pc - ( i ? 1 : 0 ) );

		if ( base::same_text ( owner, L"deep3" ) && deep3 < 0 )
			deep3 = i;
		else if ( base::same_text ( owner, L"deep2" ) && deep2 < 0 )
			deep2 = i;
		else if ( base::same_text ( owner, L"deep1" ) && deep1 < 0 )
			deep1 = i;
		else if ( base::same_text ( owner, L"main" ) && main_frame < 0 )
			main_frame = i;

		base::writer line;

		line.add ( L"  frame " ).number ( i ).add ( L" " ).hex ( now.frames [ i ].pc ).add ( L" " ).add ( owner ).add ( now.frames [ i ].from_tables ? L" cfi " : L" " );
		debugger::name_frame ( now.frames [ i ].pc, line );
		append ( out, line );

	}

	remote_report ( out, L"stack through libc", now, failures, deep3 > 0 && deep2 == deep3 + 1 && deep1 == deep2 + 1 && main_frame == deep1 + 1 );

	rules [ 0 ].mode = debugger::fault_mode::PASS;
	debugger::set_exception_rules ( rules, 1 );

	debugger::exception_rule more [ 2 ];

	more [ 0 ].code = 10;
	more [ 0 ].mode = debugger::fault_mode::HANDLE;
	more [ 1 ].code = 11;
	more [ 1 ].mode = debugger::fault_mode::SECOND_CHANCE;

	uint64_t pause_points [ 1 ] = { lanes->rva };

	debugger::set_breakpoints ( pause_points, 1 );
	now = remote_order ( debugger::order::CONTINUE );
	remote_report ( out, L"pass SIGUSR1 then breakpoint", now, failures, now.pc == base + lanes->rva );

	debugger::set_exception_rules ( more, 2 );
	debugger::set_breakpoints ( nullptr, 0 );
	now = remote_order ( debugger::order::CONTINUE );
	remote_report ( out, L"handle SIGUSR1, second chance SIGSEGV stops", now, failures, now.state == debugger::status::PAUSED && remote_same ( now.note, L"Program received SIGSEGV" ) );

	now = remote_order ( debugger::order::STOP );
	remote_report ( out, L"stop", now, failures, now.state == debugger::status::EXITED );

	wchar_t line [ 300 ];

	while ( debugger::take_log ( line, 300 ) )
		append ( out, base::writer ( ).add ( L"log: " ).add ( line ) );

	append ( out, base::writer ( ).add ( L"failures " ).number ( failures ) );
	write_text ( target, out );

	return true;

}

bool host::remote_real_mode ( ) {

	const wchar_t* target = argument ( L"--remote-test" );
	const wchar_t* address = argument ( L"--gdb-address" );
	const wchar_t* architecture = argument ( L"--remote-arch" );

	if ( !target || !address || !architecture )
		return false;

	base::list < char > out;
	base::list < debug_symbol > symbols;
	int32_t failures = 0;

	parse_debug_symbols ( argument ( L"--debug-symbols" ), symbols );

	const debug_symbol* twice = find_debug_symbol ( symbols, L"twice" );
	uint64_t entry = number_argument ( L"--debug-entry", 0 );
	bool narrow = remote_same ( architecture, L"arm" ) || remote_same ( architecture, L"mips" );
	bool big = remote_same ( architecture, L"mips" );
	const wchar_t* argument_register = L"rdi";

	if ( remote_same ( architecture, L"arm64" ) )
		argument_register = L"x0";
	else if ( remote_same ( architecture, L"arm" ) )
		argument_register = L"r0";
	else if ( remote_same ( architecture, L"riscv64" ) )
		argument_register = L"a0";
	else if ( remote_same ( architecture, L"mips" ) )
		argument_register = L"r4";
	else if ( remote_same ( architecture, L"ppc64le" ) )
		argument_register = L"r3";

	if ( !twice || !entry || !debugger::remote::connect ( address, L"", entry, !narrow, big ) ) {

		append ( out, base::writer ( ).add ( L"FAIL connect or symbols" ) );
		write_text ( target, out );

		return true;

	}

	auto check = [ & ] ( const wchar_t* step, const debugger::snapshot& value, bool ok ) {

		remote_report ( out, step, value, failures, ok );
		write_text ( target, out );

	};

	debugger::snapshot now = remote_settle ( 0, 30000 );
	uint64_t base = now.image_base;

	check ( L"entry", now, now.state == debugger::status::PAUSED && base && now.pc == base + entry );

	uint64_t points [ 1 ] = { twice->rva };

	debugger::set_breakpoints ( points, 1 );
	now = remote_order ( debugger::order::CONTINUE, 30000 );
	check ( L"breakpoint at twice", now, now.state == debugger::status::PAUSED && now.pc == base + twice->rva );

	int32_t slot = debugger::set_register_find ( now.set, now.wide, argument_register );
	bool written = slot >= 0 && debugger::write_register ( slot, 50 );

	now = debugger::read ( );
	check ( L"write argument register", now, written && now.registers [ slot ] == 50 );

	uint64_t before = now.pc;

	now = remote_order ( debugger::order::STEP_INTO, 30000 );
	check ( L"single step", now, now.state == debugger::status::PAUSED && now.pc != before && now.pc > base );

	uint8_t code [ 4 ] = { };

	check ( L"read memory", now, debugger::read_memory ( base + twice->rva, code, 4 ) );

	debugger::set_breakpoints ( nullptr, 0 );
	now = remote_order ( debugger::order::CONTINUE, 30000 );
	check ( L"run to exit", now, now.state == debugger::status::EXITED );

	wchar_t line [ 300 ];

	while ( debugger::take_log ( line, 300 ) )
		append ( out, base::writer ( ).add ( L"log: " ).add ( line ) );

	append ( out, base::writer ( ).add ( L"failures " ).number ( failures ) );
	write_text ( target, out );
	debugger::remote::release ( );

	return true;

}

#endif