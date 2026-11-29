#include "cil/tests/tests.h"
#include "cil/decoder/decoder.h"
#include "cil/printer/printer.h"
#include "base/reals/reals.h"
#include "base/strings/strings.h"

const cil::text_case cil::text_cases [ ] = {
	{ { 0x00 }, 1, L"nop" },
	{ { 0x02 }, 1, L"ldarg.0" },
	{ { 0x11, 0x04 }, 2, L"ldloc.s 4" },
	{ { 0x1F, 0xF6 }, 2, L"ldc.i4.s -10" },
	{ { 0x20, 0x0A, 0x00, 0x00, 0x00 }, 5, L"ldc.i4 10" },
	{ { 0x20, 0xE8, 0x03, 0x00, 0x00 }, 5, L"ldc.i4 0x3e8" },
	{ { 0x20, 0x00, 0x00, 0x00, 0x80 }, 5, L"ldc.i4 0x80000000" },
	{ { 0x21, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F }, 9, L"ldc.i8 0x7fffffffffffffff" },
	{ { 0x22, 0x00, 0x00, 0xC0, 0x3F }, 5, L"ldc.r4 1.5" },
	{ { 0x23, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x40 }, 9, L"ldc.r8 2.5" },
	{ { 0x28, 0x01, 0x00, 0x00, 0x0A }, 5, L"call 0x0a000001" },
	{ { 0x6F, 0x10, 0x00, 0x00, 0x06 }, 5, L"callvirt 0x06000010" },
	{ { 0x72, 0x01, 0x00, 0x00, 0x70 }, 5, L"ldstr 0x70000001" },
	{ { 0x7B, 0x02, 0x00, 0x00, 0x04 }, 5, L"ldfld 0x04000002" },
	{ { 0x8D, 0x05, 0x00, 0x00, 0x01 }, 5, L"newarr 0x01000005" },
	{ { 0xD0, 0x01, 0x00, 0x00, 0x02 }, 5, L"ldtoken 0x02000001" },
	{ { 0x2B, 0x02 }, 2, L"br.s IL_0004" },
	{ { 0x2C, 0xFE }, 2, L"brfalse.s IL_0000" },
	{ { 0x38, 0x00, 0x00, 0x00, 0x00 }, 5, L"br IL_0005" },
	{ { 0x45, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00 }, 13, L"switch (IL_000d, IL_0011)" },
	{ { 0xDE, 0x00 }, 2, L"leave.s IL_0002" },
	{ { 0xDD, 0x10, 0x00, 0x00, 0x00 }, 5, L"leave IL_0015" },
	{ { 0xFE, 0x01 }, 2, L"ceq" },
	{ { 0xFE, 0x06, 0x03, 0x00, 0x00, 0x06 }, 6, L"ldftn 0x06000003" },
	{ { 0xFE, 0x0C, 0x05, 0x01 }, 4, L"ldloc 261" },
	{ { 0xFE, 0x12, 0x01 }, 3, L"unaligned. 1" },
	{ { 0xFE, 0x14 }, 2, L"tail." },
	{ { 0xFE, 0x16, 0x02, 0x00, 0x00, 0x1B }, 6, L"constrained. 0x1b000002" },
	{ { 0xFE, 0x1A }, 2, L"rethrow" },
	{ { 0xA5, 0x07, 0x00, 0x00, 0x01 }, 5, L"unbox.any 0x01000007" },
	{ { 0xDC }, 1, L"endfinally" },
	{ { 0x2A }, 1, L"ret" },
	{ { 0x24 }, 1, nullptr },
	{ { 0xFE, 0x30 }, 2, nullptr },
	{ { 0x20, 0x00 }, 2, nullptr },
	{ { 0x45, 0x05, 0x00, 0x00, 0x00, 0x00 }, 6, nullptr },
};

const int32_t cil::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const cil::flow_case cil::flow_cases [ ] = {
	{ { 0x2A }, 1, flow::RETURN, 0 },
	{ { 0x7A }, 1, flow::STOP, 0 },
	{ { 0x28, 0x01, 0x00, 0x00, 0x06 }, 5, flow::CALL, 0 },
	{ { 0x2B, 0x10 }, 2, flow::JUMP, test_base + 0x12 },
	{ { 0x2D, 0xF0 }, 2, flow::BRANCH, test_base - 0x0E },
	{ { 0x3A, 0x00, 0x01, 0x00, 0x00 }, 5, flow::BRANCH, test_base + 0x105 },
	{ { 0xDE, 0x03 }, 2, flow::JUMP, test_base + 5 },
	{ { 0x45, 0x00, 0x00, 0x00, 0x00 }, 5, flow::SWITCH, 0 },
	{ { 0xFE, 0x11 }, 2, flow::RETURN, 0 },
	{ { 0x27, 0x01, 0x00, 0x00, 0x06 }, 5, flow::JUMP, 0 },
};

const int32_t cil::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

const cil::real_case cil::real_cases [ ] = {
	{ 1.5, false, L"1.5" },
	{ 2.0, false, L"2.0" },
	{ 0.1, false, L"0.1" },
	{ static_cast < double > ( 0.1f ), true, L"0.1" },
	{ 1e10, false, L"1.0E10" },
	{ 0.001, false, L"0.001" },
	{ 1e-4, false, L"1.0E-4" },
	{ -0.0, false, L"-0.0" },
	{ 123456.7, false, L"123456.7" },
	{ 1e7, false, L"1.0E7" },
	{ 3.141592653589793, false, L"3.141592653589793" },
	{ -2.5e-10, false, L"-2.5E-10" },
	{ 6.02e23, false, L"6.02E23" },
};

const int32_t cil::real_case_count = sizeof ( real_cases ) / sizeof ( real_cases [ 0 ] );

int32_t cil::self_test ( wchar_t* report, int32_t room ) {

	text_line out = { report, room, 0 };
	int32_t passed = 0;
	int32_t failures = 0;

	if ( report && room > 0 ) {

		while ( report [ out.length ] && out.length < room - 1 )
			out.length++;

	}

	for ( int32_t i = 0; i < text_case_count; i++ ) {

		const text_case& item = text_cases [ i ];
		instruction ins;
		wchar_t text [ 200 ] = { };
		bool ok = decode ( item.bytes, item.length, test_base, ins ) && ins.length == item.length;

		if ( ok )
			format_text ( ins, text, 200, test_base );

		if ( item.text ? ( ok && base::same_text ( text, item.text ) ) : !ok ) {

			passed++;

			continue;

		}

		failures++;

		if ( report ) {

			out.put ( L"cil fail " );
			put_hex ( out, item.bytes [ 0 ], 2 );
			out.put ( L": got \"" );
			out.put ( ok ? text : L"(bad)" );
			out.put ( L"\" want \"" );
			out.put ( item.text ? item.text : L"(bad)" );
			out.put ( L"\"\n" );

		}

	}

	for ( int32_t i = 0; i < flow_case_count; i++ ) {

		const flow_case& item = flow_cases [ i ];
		instruction ins;
		bool ok = decode ( item.bytes, item.length, test_base, ins ) && ins.control == item.control && ins.target ( ) == item.target;

		if ( ok ) {

			passed++;

			continue;

		}

		failures++;

		if ( report ) {

			out.put ( L"cil flow fail " );
			put_hex ( out, item.bytes [ 0 ], 2 );
			out.put ( L"\n" );

		}

	}

	for ( int32_t i = 0; i < real_case_count; i++ ) {

		const real_case& item = real_cases [ i ];
		wchar_t text [ 48 ];

		base::real_text ( item.value, item.single, text, 48 );

		if ( base::same_text ( text, item.text ) ) {

			passed++;

			continue;

		}

		failures++;

		if ( report ) {

			out.put ( L"real fail: got \"" );
			out.put ( text );
			out.put ( L"\" want \"" );
			out.put ( item.text );
			out.put ( L"\"\n" );

		}

	}

	if ( report ) {

		out.put ( L"cil: " );
		put_decimal ( out, passed );
		out.put ( L" passed, " );
		put_decimal ( out, failures );
		out.put ( L" failed\n" );

	}

	return failures;

}
