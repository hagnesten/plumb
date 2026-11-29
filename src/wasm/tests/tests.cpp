#include "wasm/tests/tests.h"
#include "wasm/decoder/decoder.h"
#include "wasm/printer/printer.h"
#include "base/strings/strings.h"

const wasm::text_case wasm::text_cases [ ] = {
	{ { 0x20, 0x00 }, 2, L"local.get 0" },
	{ { 0x21, 0x83, 0x01 }, 3, L"local.set 131" },
	{ { 0x6A }, 1, L"i32.add" },
	{ { 0x41, 0x7F }, 2, L"i32.const -1" },
	{ { 0x41, 0x80, 0x01 }, 3, L"i32.const 128" },
	{ { 0x41, 0xFF, 0xFF, 0xFF, 0xFF, 0x07 }, 6, L"i32.const 2147483647" },
	{ { 0x42, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x7F }, 11, L"i64.const -9223372036854775808" },
	{ { 0x28, 0x02, 0x08 }, 3, L"i32.load offset=8" },
	{ { 0x28, 0x00, 0x00 }, 3, L"i32.load align=1" },
	{ { 0x2D, 0x00, 0x00 }, 3, L"i32.load8_u" },
	{ { 0x37, 0x03, 0x90, 0x03 }, 4, L"i64.store offset=400" },
	{ { 0x10, 0x05 }, 2, L"call 5" },
	{ { 0x11, 0x03, 0x00 }, 3, L"call_indirect (type 3)" },
	{ { 0x11, 0x03, 0x01 }, 3, L"call_indirect (type 3) 1" },
	{ { 0x02, 0x40 }, 2, L"block" },
	{ { 0x03, 0x7F }, 2, L"loop (result i32)" },
	{ { 0x04, 0x05 }, 2, L"if (type 5)" },
	{ { 0x0E, 0x03, 0x00, 0x01, 0x02, 0x03 }, 6, L"br_table 0 1 2 3" },
	{ { 0x0C, 0x02 }, 2, L"br 2" },
	{ { 0x0D, 0x00 }, 2, L"br_if 0" },
	{ { 0x43, 0x00, 0x00, 0xC0, 0x3F }, 5, L"f32.const 0x1.8p+0 (;=1.5;)" },
	{ { 0x43, 0x00, 0x00, 0xC0, 0x7F }, 5, L"f32.const nan" },
	{ { 0x44, 0, 0, 0, 0, 0, 0, 0xF0, 0x7F }, 9, L"f64.const inf" },
	{ { 0x44, 0, 0, 0, 0, 0, 0, 0, 0x80 }, 9, L"f64.const -0x0p+0" },
	{ { 0x44, 0, 0, 0, 0, 0, 0, 0x24, 0x40 }, 9, L"f64.const 0x1.4p+3 (;=10;)" },
	{ { 0x3F, 0x00 }, 2, L"memory.size" },
	{ { 0xFC, 0x0A, 0x00, 0x00 }, 4, L"memory.copy" },
	{ { 0xFC, 0x08, 0x03, 0x00 }, 4, L"memory.init 3" },
	{ { 0xFC, 0x0C, 0x01, 0x00 }, 4, L"table.init 1 0" },
	{ { 0xFC, 0x02 }, 2, L"i32.trunc_sat_f64_s" },
	{ { 0xFD, 0x0C, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF }, 18, L"v128.const i32x4 0x00000001 0x00000002 0x00000003 0xffffffff" },
	{ { 0xFD, 0x0D, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 }, 18, L"i8x16.shuffle 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15" },
	{ { 0xFD, 0x15, 0x03 }, 3, L"i8x16.extract_lane_s 3" },
	{ { 0xFD, 0x54, 0x00, 0x00, 0x01 }, 5, L"v128.load8_lane 1" },
	{ { 0xFD, 0x00, 0x04, 0x10 }, 4, L"v128.load offset=16" },
	{ { 0xFD, 0xAE, 0x01 }, 3, L"i32x4.add" },
	{ { 0xFD, 0x93, 0x02 }, 3, L"i32x4.relaxed_dot_i8x16_i7x16_add_s" },
	{ { 0xFE, 0x03, 0x00 }, 3, L"atomic.fence" },
	{ { 0xFE, 0x10, 0x02, 0x04 }, 4, L"i32.atomic.load offset=4" },
	{ { 0xFE, 0x48, 0x02, 0x00 }, 4, L"i32.atomic.rmw.cmpxchg" },
	{ { 0x1C, 0x01, 0x7F }, 3, L"select (result i32)" },
	{ { 0xD0, 0x70 }, 2, L"ref.null func" },
	{ { 0xD2, 0x07 }, 2, L"ref.func 7" },
	{ { 0x1F, 0x40, 0x02, 0x00, 0x01, 0x02, 0x02, 0x00 }, 8, L"try_table (catch 1 2) (catch_all 0)" },
	{ { 0xC4 }, 1, L"i64.extend32_s" },
	{ { 0xFF }, 1, nullptr },
	{ { 0x41 }, 1, nullptr },
	{ { 0x28, 0x02 }, 2, nullptr },
	{ { 0xFD, 0x9A, 0x01 }, 3, nullptr },
};

const int32_t wasm::text_case_count = static_cast < int32_t > ( sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] ) );

const wasm::flow_case wasm::flow_cases [ ] = {
	{ { 0x0C, 0x00 }, 2, flow::JUMP, role::BREAK },
	{ { 0x0D, 0x01 }, 2, flow::BRANCH, role::BREAK_IF },
	{ { 0x04, 0x40 }, 2, flow::BRANCH, role::IF },
	{ { 0x05 }, 1, flow::JUMP, role::ELSE },
	{ { 0x0B }, 1, flow::NONE, role::END },
	{ { 0x0F }, 1, flow::RETURN, role::RETURN },
	{ { 0x00 }, 1, flow::STOP, role::STOP },
	{ { 0x10, 0x00 }, 2, flow::CALL, role::CALL },
	{ { 0x12, 0x00 }, 2, flow::JUMP, role::TAIL },
	{ { 0x0E, 0x00, 0x00 }, 3, flow::JUMP, role::BREAK_TABLE },
};

const int32_t wasm::flow_case_count = static_cast < int32_t > ( sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] ) );

const uint8_t wasm::locals_case [ 9 ] = { 0x07, 0x02, 0x02, 0x7F, 0x01, 0x7C, 0x20, 0x00, 0x0B };

int32_t wasm::self_test ( wchar_t* report, int32_t room ) {

	text_line out = { report, room, 0 };
	int32_t failures = 0;
	int32_t passed = 0;

	if ( report && room > 0 )
		report [ 0 ] = 0;

	for ( int32_t i = 1; i < opcode_count; i++ ) {

		if ( opcodes [ i - 1 ].code < opcodes [ i ].code ) {

			passed++;

			continue;

		}

		failures++;
		out.put ( L"opcode table out of order at " );
		put_hex ( out, opcodes [ i ].code, 0 );
		out.put ( L"\n" );

	}

	for ( int32_t i = 0; i < text_case_count; i++ ) {

		const text_case& item = text_cases [ i ];
		instruction ins;
		wchar_t text [ 200 ];
		bool ok = decode ( item.bytes, item.length, 0x100, ins ) && ins.length == item.length;

		format_text ( ins, text, 200 );

		if ( item.text ? ( ok && base::same_text ( text, item.text ) ) : !ok ) {

			passed++;

			continue;

		}

		failures++;
		out.put ( L"fail case " );
		put_decimal ( out, static_cast < uint64_t > ( i ) );
		out.put ( L": got \"" );
		out.put ( ok ? text : L"(bad)" );
		out.put ( L"\" want \"" );
		out.put ( item.text ? item.text : L"(bad)" );
		out.put ( L"\"\n" );

	}

	for ( int32_t i = 0; i < flow_case_count; i++ ) {

		const flow_case& item = flow_cases [ i ];
		instruction ins;

		if ( decode ( item.bytes, item.length, 0x100, ins ) && ins.control == item.control && ins.kind == item.kind ) {

			passed++;

			continue;

		}

		failures++;
		out.put ( L"flow fail case " );
		put_decimal ( out, static_cast < uint64_t > ( i ) );
		out.put ( L"\n" );

	}

	instruction head;
	wchar_t text [ 200 ];
	bool ok = decode_locals ( locals_case, sizeof ( locals_case ), 0x100, head ) && head.length == 6;

	format_text ( head, text, 200 );

	if ( ok && base::same_text ( text, L".local i32 x2, f64" ) )
		passed++;
	else {

		failures++;
		out.put ( L"locals fail: " );
		out.put ( ok ? text : L"(bad)" );
		out.put ( L"\n" );

	}

	out.put ( L"wasm: " );
	put_decimal ( out, static_cast < uint64_t > ( passed ) );
	out.put ( L" passed, " );
	put_decimal ( out, static_cast < uint64_t > ( failures ) );
	out.put ( L" failed\n" );

	return failures;

}
