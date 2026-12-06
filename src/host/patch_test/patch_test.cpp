#ifdef PLUMB_HARNESS

#include "host/patch_test/patch_test.h"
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

int32_t host::call_result ( uint64_t function, uint64_t first, uint64_t second, debugger::snapshot& state, uint32_t& serial, bool& ok ) {

	debugger::call_request request;

	request.function = function;
	request.count = 2;
	request.arguments [ 0 ].bits = first;
	request.arguments [ 1 ].bits = second;

	debugger::call_report report = invoke_and_wait ( request, state, serial );

	serial = state.serial;
	ok = report.state == debugger::call_state::RETURNED;

	return static_cast < int32_t > ( report.rax );

}

bool host::patch_test_mode ( ) {

	const wchar_t* target = argument ( L"--patch-test" );
	const wchar_t* program = argument ( L"--debug-target" );

	if ( !target || !program )
		return false;

	base::list < char > out;
	base::list < debug_symbol > symbols;
	int32_t failures = 0;

	x86::prepare ( );
	parse_debug_symbols ( argument ( L"--debug-symbols" ), symbols );

	const debug_symbol* gold = find_debug_symbol ( symbols, L"game_add_gold" );
	const debug_symbol* health = find_debug_symbol ( symbols, L"get_health" );
	uint64_t entry = number_argument ( L"--debug-entry", 0 );
	uint64_t global = number_argument ( L"--tap-global", 0 );

	if ( !gold || !health || !entry || !global || !debugger::start ( program, L"--nogfx --nonet --seconds 60", L"", entry, true ) ) {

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
	serial = now.serial;

	uint64_t player = 0;

	debugger::read_memory ( base + global, &player, 8 );

	bool ok = false;
	debugger::snapshot state;
	int32_t plain_health = call_result ( base + health->rva, player, 0, state, serial, ok );
	int32_t plain_gold_a = call_result ( base + gold->rva, player, 5, state, serial, ok );
	int32_t plain_gold_b = call_result ( base + gold->rva, player, 5, state, serial, ok );

	append ( out, base::writer ( ).add ( L"plain get_health " ).number ( plain_health ).add ( L", gold " ).number ( plain_gold_a ).add ( L" then " ).number ( plain_gold_b ) );
	remote_report ( out, L"unpatched calls behave", state, failures, ok && plain_health > 0 && plain_gold_b == plain_gold_a + 5 );

	debugger::patch_spec nop;

	nop.name.set ( L"remove the health read" );
	nop.kind = debugger::patch_kind::NOP;
	nop.rva = health->rva;
	nop.enabled = true;

	base::text why;
	bool applied = debugger::apply_patch ( nop, base, why );
	int32_t nopped = call_result ( base + health->rva, player, 0, state, serial, ok );

	append ( out, base::writer ( ).add ( L"nop applied " ).number ( applied ? 1 : 0 ).add ( L" length " ).number ( nop.original_length ).add ( L" get_health now " ).number ( nopped ) );
	remote_report ( out, L"NOP changes what the function returns", state, failures, applied && nop.original_length > 0 && nopped == 0 );

	bool reverted = debugger::revert_patch ( nop, base, why );
	int32_t restored = call_result ( base + health->rva, player, 0, state, serial, ok );

	remote_report ( out, L"toggling the NOP off restores the original bytes", state, failures, reverted && restored == plain_health );

	debugger::patch_spec inject;

	inject.name.set ( L"fixed gold" );
	inject.kind = debugger::patch_kind::INJECT;
	inject.rva = gold->rva;
	inject.snippet.set ( L"mov eax, 7777; ret" );
	inject.replace = true;
	inject.enabled = true;

	applied = debugger::apply_patch ( inject, base, why );

	int32_t injected = call_result ( base + gold->rva, player, 5, state, serial, ok );

	append ( out, base::writer ( ).add ( L"inject applied " ).number ( applied ? 1 : 0 ).add ( L" cave 0x" ).hex ( inject.cave ).add ( L" gold now " ).number ( injected ) );
	remote_report ( out, L"an injected snippet runs in a cave and its result comes back", state, failures, applied && inject.cave && injected == 7777 );

	debugger::revert_patch ( inject, base, why );

	int32_t after_off = call_result ( base + gold->rva, player, 5, state, serial, ok );

	remote_report ( out, L"toggling the injection off brings the original function back", state, failures, after_off == plain_gold_b + 5 );

	debugger::apply_patch ( inject, base, why );

	int32_t after_on = call_result ( base + gold->rva, player, 5, state, serial, ok );

	remote_report ( out, L"toggling it on again reuses the cave", state, failures, after_on == 7777 );

	debugger::revert_patch ( inject, base, why );

	debugger::patch_spec jump;

	jump.name.set ( L"gold becomes health" );
	jump.kind = debugger::patch_kind::JUMP;
	jump.rva = gold->rva;
	jump.target_rva = health->rva;
	jump.enabled = true;
	applied = debugger::apply_patch ( jump, base, why );

	int32_t jumped = call_result ( base + gold->rva, player, 5, state, serial, ok );

	append ( out, base::writer ( ).add ( L"jump applied " ).number ( applied ? 1 : 0 ).add ( L" gold call now " ).number ( jumped ) );
	remote_report ( out, L"a jump patch sends the call to the other function", state, failures, applied && jumped == plain_health );

	debugger::revert_patch ( jump, base, why );

	base::writer saved;

	debugger::format_patch ( inject, saved );
	append ( out, base::writer ( ).add ( L"saved: " ).add ( saved.text ( ) ) );

	debugger::patch_spec loaded;

	remote_report ( out, L"a patch survives saving and loading", state, failures, debugger::parse_patch ( saved.text ( ), loaded ) && loaded.kind == inject.kind && loaded.rva == inject.rva && base::same_text ( loaded.snippet.get ( ), L"mov eax, 7777; ret" ) && loaded.replace && loaded.enabled && loaded.original_length == inject.original_length && base::same_text ( loaded.name.get ( ), L"fixed gold" ) );

	applied = debugger::apply_patch ( loaded, base, why );

	int32_t from_file = call_result ( base + gold->rva, player, 5, state, serial, ok );

	remote_report ( out, L"a loaded patch applies to this run's addresses", state, failures, applied && from_file == 7777 );

	debugger::revert_patch ( loaded, base, why );

	debugger::patch_spec mismatch = loaded;

	mismatch.original [ 0 ] ^= 0xFF;
	applied = debugger::apply_patch ( mismatch, base, why );

	remote_report ( out, L"a patch made for other bytes is refused", state, failures, !applied && !why.empty ( ) );

	debugger::patch_spec bytes;

	bytes.name.set ( L"raw bytes" );
	bytes.kind = debugger::patch_kind::BYTES;
	bytes.rva = health->rva;
	bytes.bytes [ 0 ] = 0xB0;
	bytes.bytes [ 1 ] = 0x2A;
	bytes.bytes [ 2 ] = 0x90;
	bytes.byte_count = 3;
	applied = debugger::apply_patch ( bytes, base, why );

	int32_t from_bytes = call_result ( base + health->rva, player, 0, state, serial, ok );

	append ( out, base::writer ( ).add ( L"bytes applied " ).number ( applied ? 1 : 0 ).add ( L" get_health now " ).number ( from_bytes ) );
	remote_report ( out, L"raw bytes make get_health return 42", state, failures, applied && from_bytes == 42 );

	debugger::revert_patch ( bytes, base, why );

	int32_t final_health = call_result ( base + health->rva, player, 0, state, serial, ok );

	remote_report ( out, L"everything is back to the original code", state, failures, final_health == plain_health );

	uint32_t resume_serial = state.serial;

	debugger::send ( debugger::order::CONTINUE );
	platform::sleep ( 1200 );
	debugger::send ( debugger::order::PAUSE );

	debugger::snapshot alive = remote_settle ( resume_serial, 8000 );

	remote_report ( out, L"the program keeps running", alive, failures, alive.state == debugger::status::PAUSED );

	debugger::send ( debugger::order::STOP );
	now = remote_settle ( 0, 4000 );

	append ( out, base::writer ( ).add ( L"failures " ).number ( failures ) );
	write_text ( target, out );

	return true;

}

#endif