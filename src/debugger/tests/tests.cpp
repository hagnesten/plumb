#ifdef PLUMB_HARNESS

#include "debugger/tests/tests.h"
#include "debugger/target/unwind/unwind.h"
#include "debugger/traps/conditions/conditions.h"
#include "debugger/events/faults/faults.h"
#include "debugger/taps/finder/finder.h"
#include "debugger/taps/formats/formats.h"
#include "debugger/taps/arguments/arguments.h"
#include "debugger/patches/runtime/runtime.h"
#include "x86/decoder/decoder.h"
#include "base/strings/strings.h"

void debugger::confirm ( gauge::test_tally& tally, bool ok, const wchar_t* what ) {

	if ( ok ) {

		tally.passed++;

		return;

	}

	tally.failed++;
	tally.notes.add ( L"debugger fail " ).add ( what ).add ( L"\n" );

}

void debugger::test_unwind ( gauge::test_tally& tally ) {

	gauge::fake_memory memory;
	uint64_t base = 0x140000000ull;

	gauge::fake_add ( memory, base, 0x3000, false, true );
	gauge::fake_add ( memory, 0x20000, 0x1000, true, false );

	for ( gauge::fake_area& area : memory.areas ) {

		for ( int32_t i = 0; i < area.bytes.count ( ); i++ )
			area.bytes [ static_cast < size_t > ( i ) ] = 0;

	}

	auto put8 = [ & ] ( uint64_t at, uint8_t value ) { gauge::fake_put ( memory, at, &value, 1 ); };
	auto put16 = [ & ] ( uint64_t at, uint16_t value ) { gauge::fake_put ( memory, at, &value, 2 ); };
	auto put32 = [ & ] ( uint64_t at, uint32_t value ) { gauge::fake_put ( memory, at, &value, 4 ); };
	auto put64 = [ & ] ( uint64_t at, uint64_t value ) { gauge::fake_put ( memory, at, &value, 8 ); };

	put8 ( base, 'M' );
	put8 ( base + 1, 'Z' );
	put32 ( base + 0x3C, 0x80 );
	put8 ( base + 0x80, 'P' );
	put8 ( base + 0x81, 'E' );
	put16 ( base + 0x80 + 24, 0x20B );
	put32 ( base + 0x80 + 24 + 112 + 24, 0x2800 );
	put32 ( base + 0x80 + 24 + 112 + 28, 24 );

	put32 ( base + 0x2800, 0x1000 );
	put32 ( base + 0x2804, 0x1100 );
	put32 ( base + 0x2808, 0x2000 );
	put32 ( base + 0x280C, 0x1200 );
	put32 ( base + 0x2810, 0x1300 );
	put32 ( base + 0x2814, 0x2100 );

	put8 ( base + 0x2000, 1 );
	put8 ( base + 0x2001, 8 );
	put8 ( base + 0x2002, 3 );
	put8 ( base + 0x2003, 0 );
	put8 ( base + 0x2004, 8 );
	put8 ( base + 0x2005, static_cast < uint8_t > ( 2 | ( 3 << 4 ) ) );
	put8 ( base + 0x2006, 4 );
	put8 ( base + 0x2007, static_cast < uint8_t > ( 0 | ( 3 << 4 ) ) );
	put8 ( base + 0x2008, 1 );
	put8 ( base + 0x2009, static_cast < uint8_t > ( 0 | ( 5 << 4 ) ) );

	put8 ( base + 0x2100, 1 );
	put8 ( base + 0x2101, 8 );
	put8 ( base + 0x2102, 3 );
	put8 ( base + 0x2103, 5 );
	put8 ( base + 0x2104, 8 );
	put8 ( base + 0x2105, 3 );
	put8 ( base + 0x2106, 4 );
	put8 ( base + 0x2107, static_cast < uint8_t > ( 2 | ( 1 << 4 ) ) );
	put8 ( base + 0x2108, 1 );
	put8 ( base + 0x2109, static_cast < uint8_t > ( 0 | ( 5 << 4 ) ) );

	put64 ( 0x20010, 0x20090 );
	put64 ( 0x20018, base + 0x1050 );
	put64 ( 0x20040, 0xB0B0 );
	put64 ( 0x20048, 0x200F0 );
	put64 ( 0x20050, 0x7FF000123456ull );

	unwind_reader reader;
	base::list < unwind_module > modules;
	unwind_module& image = modules.emplace ( );

	reader.context = &memory;
	reader.read = gauge::fake_read;
	image.base = base;
	image.size = 0x3000;

	confirm ( tally, load_unwind_table ( reader, image ) && image.table.count ( ) == 24, L"read the exception directory" );

	uint32_t begin = 0;
	uint32_t end = 0;
	uint32_t info = 0;

	confirm ( tally, find_function ( image, 0x1250, begin, end, info ) && begin == 0x1200 && info == 0x2100, L"find a function by address" );
	confirm ( tally, !find_function ( image, 0x1150, begin, end, info ), L"gap between functions" );

	uint64_t registers [ unwind_registers ] = { };

	registers [ 4 ] = 0x20000;
	registers [ 5 ] = 0x20000;

	stack_frame frames [ 8 ];
	int32_t count = walk_stack ( reader, modules, base + 0x1250, registers, frames, 8 );

	confirm ( tally, count >= 3 && frames [ 1 ].pc == base + 0x1050 && frames [ 2 ].pc == 0x7FF000123456ull, L"unwind through a frame pointer and pushes" );
	confirm ( tally, count >= 3 && frames [ 1 ].sp == 0x20020 && frames [ 2 ].sp == 0x20058, L"stack pointers after each unwind" );

	uint64_t state [ unwind_registers ] = { };
	uint64_t pc = base + 0x1250;
	bool tables = false;

	state [ 4 ] = 0x20000;
	state [ 5 ] = 0x20000;
	unwind_step ( reader, modules, state, pc, tables );
	unwind_step ( reader, modules, state, pc, tables );
	confirm ( tally, state [ 3 ] == 0xB0B0 && state [ 5 ] == 0x200F0 && tables, L"callee-saved registers come back" );

	uint64_t partial [ unwind_registers ] = { };

	partial [ 4 ] = 0x20100;
	put64 ( 0x20100, 0x5555 );
	put64 ( 0x20108, 0x7FF000999999ull );
	pc = base + 0x1002;
	unwind_step ( reader, modules, partial, pc, tables );
	confirm ( tally, pc == 0x7FF000999999ull && partial [ 5 ] == 0x5555 && partial [ 4 ] == 0x20110, L"unwind inside a prologue only undoes what ran" );

	uint64_t leaf [ unwind_registers ] = { };

	leaf [ 4 ] = 0x20200;
	put64 ( 0x20200, base + 0x1060 );
	pc = base + 0x1180;
	unwind_step ( reader, modules, leaf, pc, tables );
	confirm ( tally, pc == base + 0x1060 && leaf [ 4 ] == 0x20208 && !tables, L"leaf functions pop the return address" );

	stack_frame chain [ 4 ];

	put32 ( 0x20300, 0x20320 );
	put32 ( 0x20304, 0x401234 );
	put32 ( 0x20320, 0 );
	put32 ( 0x20324, 0x405678 );
	count = walk_frames32 ( reader, 0x401000, 0x202F0, 0x20300, chain, 4 );
	confirm ( tally, count == 3 && chain [ 1 ].pc == 0x401234 && chain [ 2 ].pc == 0x405678, L"32-bit frame chain" );

}

void debugger::test_logs ( gauge::test_tally& tally ) {

	gauge::fake_memory memory;

	gauge::fake_add ( memory, 0x30000, 0x100, true, false );

	uint64_t stored = 0xDEADBEEF;

	gauge::fake_put ( memory, 0x30010, &stored, 8 );

	uint64_t registers [ 18 ] = { };

	registers [ 0 ] = 42;
	registers [ 4 ] = 0x30008;
	registers [ 16 ] = 0x140001000ull;

	base::writer line;

	format_log ( L"rax={rax:d} top={[rsp+8]} pc={pc} bad={zz}", registers, register_set::X86, true, gauge::fake_read, &memory, line );
	confirm ( tally, base::same_text ( line.text ( ), L"rax=42 top=0xDEADBEEF pc=0x140001000 bad={?}" ), L"logging breakpoint text" );

	bool valid = false;

	confirm ( tally, test_condition ( L"rax == 0x2A", registers, true, valid ) && valid, L"condition holds" );
	confirm ( tally, !test_condition ( L"rax > 100", registers, true, valid ) && valid, L"condition fails" );

}

void debugger::test_faults ( gauge::test_tally& tally ) {

	if ( fault_codes_are_signals ) {

		confirm ( tally, base::same_text ( fault_label ( 11 ), L"SIGSEGV: invalid memory access" ) && base::same_text ( fault_label ( 40 ), L"Signal" ), L"fault names" );
		confirm ( tally, default_mode ( 11 ) == fault_mode::BREAK && default_mode ( 10 ) == fault_mode::PASS && default_mode ( 13 ) == fault_mode::SECOND_CHANCE && default_mode ( 40 ) == fault_mode::PASS && default_mode ( 30 ) == fault_mode::SECOND_CHANCE, L"default fault modes" );

	} else {

		confirm ( tally, base::same_text ( fault_label ( 0xC0000005u ), L"Access violation" ), L"fault names" );
		confirm ( tally, default_mode ( 0x406D1388u ) == fault_mode::PASS && default_mode ( 0xE06D7363u ) == fault_mode::SECOND_CHANCE && default_mode ( 0x12345678u ) == fault_mode::BREAK, L"default fault modes" );

	}

}

void debugger::test_taps ( gauge::test_tally& tally ) {

	uint64_t registers [ 16 ] = { };
	tap_finding found;

	registers [ 1 ] = 0x4FF8;

	static const uint8_t store [ 4 ] = { 0x48, 0x89, 0x41, 0x08 };

	bool ok = find_accessor ( store, 4, 0x1004, registers, 0x5000, 4, true, found );

	confirm ( tally, ok && found.pc == 0x1000 && found.length == 4 && found.wrote && found.verified, L"tap finds a store through rcx" );

	registers [ 0 ] = 0x4FF8;

	static const uint8_t junk_then_store [ 9 ] = { 0x90, 0x90, 0xC7, 0x40, 0x08, 0x05, 0x00, 0x00, 0x00 };

	found = tap_finding ( );
	ok = find_accessor ( junk_then_store, 9, 0x2009, registers, 0x5000, 4, true, found );

	confirm ( tally, ok && found.pc == 0x2002 && found.length == 7 && found.wrote && found.verified, L"tap skips a store lookalike in the trailing zero bytes" );

	registers [ 0 ] = 0x1234;

	static const uint8_t load [ 3 ] = { 0x8B, 0x40, 0x08 };

	found = tap_finding ( );
	ok = find_accessor ( load, 3, 0x3003, registers, 0x5000, 4, false, found );

	confirm ( tally, ok && found.length == 3 && !found.wrote && found.inferred && !found.verified, L"tap infers a load that overwrote its base" );

	static const uint8_t compare [ 4 ] = { 0x83, 0x79, 0x08, 0x00 };

	found = tap_finding ( );

	ok = find_accessor ( compare, 4, 0x4004, registers, 0x5000, 4, true, found );

	confirm ( tally, !ok || ( !found.verified && !found.inferred && found.length != 4 ), L"tap never reports a compare as a verified write" );

	found = tap_finding ( );
	ok = find_accessor ( compare, 4, 0x4004, registers, 0x5000, 4, false, found );

	confirm ( tally, ok && found.length == 4 && !found.wrote && found.verified, L"tap sees a compare as a read" );
	confirm ( tally, gpr_number ( x86::RCX ) == 1 && gpr_number ( x86::R9D ) == 9 && gpr_number ( x86::RIP ) == -1, L"gpr numbering" );

	base::text name;
	base::text arguments;
	base::text result;

	ok = trace_from_prototype ( L"int __fastcall game_hit ( struct entity* attacker, struct entity* target, int amount )", name, arguments, result );

	confirm ( tally, ok && base::same_text ( name.get ( ), L"game_hit" ) && base::same_text ( arguments.get ( ), L"attacker={rcx}, target={rdx}, amount={r8:d}" ) && base::same_text ( result.get ( ), L"{rax:d}" ), L"trace formats typed arguments" );

	ok = trace_from_prototype ( L"void* make ( void )", name, arguments, result );

	confirm ( tally, ok && base::same_text ( name.get ( ), L"make" ) && arguments.empty ( ) && base::same_text ( result.get ( ), L"{rax}" ), L"trace formats a pointer result and no arguments" );

	ok = trace_from_prototype ( L"void tick ( int a, int b, int c, int d, int e )", name, arguments, result );

	confirm ( tally, ok && base::same_text ( arguments.get ( ), L"a={rcx:d}, b={rdx:d}, c={r8:d}, d={r9:d}" ) && result.empty ( ), L"trace stops at four register arguments and skips void results" );

	call_line line;
	base::text why;

	ok = split_call_line ( L"game_hit 0x1F40 5 \"two words\" L\"wide\" thread 77", line, why );

	confirm ( tally, ok && line.thread == 0 && line.arguments.count ( ) == 6, L"thread after arguments is read as an argument" );

	ok = split_call_line ( L"game_hit thread 77 0x1F40 5 \"two words\" L\"wide\"", line, why );

	confirm ( tally, ok && line.thread == 77 && line.arguments.count ( ) == 4 && base::same_text ( line.function.get ( ), L"game_hit" ) && base::same_text ( line.arguments [ 2 ].get ( ), L"\"two words\"" ) && base::same_text ( line.arguments [ 3 ].get ( ), L"L\"wide\"" ), L"call line splits thread, numbers and quoted strings" );

	confirm ( tally, !split_call_line ( L"f \"open", line, why ), L"call line rejects an unterminated string" );

	call_argument made;

	ok = build_argument ( L"0x1F40", L"struct entity*", made, why );

	confirm ( tally, ok && made.kind == argument_kind::INTEGER && made.bits == 0x1F40, L"pointer argument from hex" );

	ok = build_argument ( L"-3", L"int", made, why );

	confirm ( tally, ok && static_cast < int32_t > ( made.bits ) == -3, L"negative integer argument" );

	ok = build_argument ( L"1.5", L"float scale", made, why );

	confirm ( tally, ok && made.kind == argument_kind::SINGLE && made.bits == 0x3FC00000, L"float argument keeps its single precision bits" );

	ok = build_argument ( L"2.5", L"double", made, why );

	confirm ( tally, ok && made.kind == argument_kind::DOUBLE && made.bits == 0x4004000000000000ull, L"double argument keeps its bits" );

	ok = build_argument ( L"\"name\"", L"const wchar_t*", made, why );

	confirm ( tally, ok && made.kind == argument_kind::WIDE && base::same_text ( made.text.get ( ), L"name" ), L"string for a wide pointer parameter is wide" );

	ok = build_argument ( L"\"name\"", L"const char*", made, why );

	confirm ( tally, ok && made.kind == argument_kind::ANSI, L"string for a char pointer parameter is narrow" );
	confirm ( tally, !build_argument ( L"nonsense", L"int", made, why ), L"a word that is not a number is refused" );

	static const uint8_t prologue [ 16 ] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
	static const uint8_t relative [ 16 ] = { 0x48, 0x8B, 0x05, 0x10, 0x00, 0x00, 0x00, 0xC3, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
	static const uint8_t getter [ 16 ] = { 0x8B, 0x41, 0x08, 0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC };

	patch_plan plan;

	ok = plan_nop ( getter, 16, 0x1000, 0, plan, why );

	confirm ( tally, ok && plan.length == 3 && plan.patched [ 0 ] == 0x90 && plan.patched [ 2 ] == 0x90 && plan.original [ 0 ] == 0x8B, L"nop covers exactly one instruction" );

	ok = plan_jump ( prologue, 16, 0x1000, 0x2000, plan, why );

	confirm ( tally, ok && plan.length == 5 && plan.patched [ 0 ] == 0xE9 && plan.patched [ 1 ] == 0xFB && plan.patched [ 2 ] == 0x0F && plan.patched [ 3 ] == 0 && plan.patched [ 4 ] == 0, L"jump encodes its relative target" );
	confirm ( tally, !plan_jump ( prologue, 16, 0x1000, 0x1000ull + 0x90000000ull, plan, why ), L"jump refuses a target out of rel32 range" );

	ok = plan_inject ( prologue, 16, 0x1000, 0x3000, L"nop", false, plan, why );

	confirm ( tally, ok && plan.length == 5 && plan.cave_length == 1 + 5 + 5 && plan.cave [ 0 ] == 0x90 && plan.cave [ 1 ] == 0x48 && plan.cave [ 6 ] == 0xE9 && plan.cave [ 7 ] == 0xFA && plan.cave [ 8 ] == 0xDF && plan.cave [ 9 ] == 0xFF && plan.cave [ 10 ] == 0xFF, L"inject copies the moved instructions and jumps back" );
	confirm ( tally, !plan_inject ( relative, 16, 0x1000, 0x3000, L"nop", false, plan, why ), L"inject refuses to move relative instructions" );

	ok = plan_inject ( relative, 16, 0x1000, 0x3000, L"mov eax, 5; ret", true, plan, why );

	confirm ( tally, ok && plan.cave_length > 5 && plan.cave [ 0 ] == 0xB8 && plan.cave [ 1 ] == 5, L"replace lets the snippet stand in for relative instructions" );
	confirm ( tally, !plan_inject ( prologue, 16, 0x1000, 0x3000, L"notamnemonic eax", false, plan, why ) && !why.empty ( ), L"inject reports an instruction it cannot assemble" );

	patch_spec spec;
	patch_spec back;
	base::writer encoded;

	spec.name.set ( L"fixed gold" );
	spec.kind = patch_kind::INJECT;
	spec.rva = 0x1220;
	spec.snippet.set ( L"mov eax, 7777; ret" );
	spec.replace = true;
	spec.enabled = true;
	spec.original [ 0 ] = 0x01;
	spec.original [ 1 ] = 0xAB;
	spec.original_length = 2;
	format_patch ( spec, encoded );

	confirm ( tally, parse_patch ( encoded.text ( ), back ) && back.kind == patch_kind::INJECT && back.rva == 0x1220 && back.replace && back.enabled && back.original_length == 2 && back.original [ 1 ] == 0xAB && base::same_text ( back.name.get ( ), L"fixed gold" ) && base::same_text ( back.snippet.get ( ), L"mov eax, 7777; ret" ), L"patch lines round-trip" );
	confirm ( tally, !parse_patch ( L"patch kind=wobble rva=0x10", back ) && !parse_patch ( L"nothing", back ), L"patch lines with unknown kinds are refused" );

	prototype_parts parts;

	ok = split_prototype ( L"float __fastcall scale ( struct entity* target, int count, float factor )", parts );

	bool single = false;

	confirm ( tally, ok && parts.count == 3 && base::same_text ( parts.names [ 0 ].get ( ), L"target" ) && base::same_text ( parts.names [ 2 ].get ( ), L"factor" ) && real_result_type ( parts.result.get ( ), single ) && single, L"prototype splits into typed parameters and a float result" );

}

int32_t debugger::self_test ( wchar_t* report, int32_t room ) {

	gauge::test_tally tally;

	test_unwind ( tally );
	test_taps ( tally );
	test_logs ( tally );
	test_faults ( tally );

	base::writer line;

	line.add ( tally.notes.text ( ) ).add ( L"debugger: " ).number ( tally.passed ).add ( L" passed, " ).number ( tally.failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return tally.failed;

}

#endif