#include "dalvik/tests/tests.h"
#include "dalvik/decoder/decoder.h"
#include "dalvik/printer/printer.h"
#include "base/strings/strings.h"

const dalvik::text_case dalvik::text_cases [ ] = {
	{ { 0x00, 0x00 }, 2, L"nop" },
	{ { 0x01, 0x21 }, 2, L"move v1, v2" },
	{ { 0x02, 0x05, 0x00, 0x01 }, 4, L"move/from16 v5, v256" },
	{ { 0x12, 0x10 }, 2, L"const/4 v0, 0x1" },
	{ { 0x12, 0xF1 }, 2, L"const/4 v1, -0x1" },
	{ { 0x13, 0x02, 0x34, 0x12 }, 4, L"const/16 v2, 0x1234" },
	{ { 0x14, 0x03, 0x78, 0x56, 0x34, 0x12 }, 6, L"const v3, 0x12345678" },
	{ { 0x15, 0x00, 0x20, 0x41 }, 4, L"const/high16 v0, 0x41200000" },
	{ { 0x16, 0x00, 0xFF, 0xFF }, 4, L"const-wide/16 v0, -0x1L" },
	{ { 0x18, 0x00, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11 }, 10, L"const-wide v0, 0x1122334455667788L" },
	{ { 0x19, 0x00, 0xF0, 0x3F }, 4, L"const-wide/high16 v0, 0x3ff0000000000000L" },
	{ { 0x1A, 0x01, 0x05, 0x00 }, 4, L"const-string v1, string@5" },
	{ { 0x1B, 0x01, 0x05, 0x00, 0x01, 0x00 }, 6, L"const-string/jumbo v1, string@65541" },
	{ { 0x22, 0x00, 0x02, 0x00 }, 4, L"new-instance v0, type@2" },
	{ { 0x6E, 0x20, 0x03, 0x00, 0x10, 0x00 }, 6, L"invoke-virtual {v0, v1}, method@3" },
	{ { 0x71, 0x00, 0x07, 0x00, 0x00, 0x00 }, 6, L"invoke-static {}, method@7" },
	{ { 0x74, 0x03, 0x02, 0x00, 0x04, 0x00 }, 6, L"invoke-virtual/range {v4 .. v6}, method@2" },
	{ { 0x24, 0x54, 0x09, 0x00, 0x10, 0x32 }, 6, L"filled-new-array {v0, v1, v2, v3, v4}, type@9" },
	{ { 0x28, 0xFE }, 2, L"goto loc_000000FC" },
	{ { 0x29, 0x00, 0x10, 0x00 }, 4, L"goto/16 loc_00000120" },
	{ { 0x38, 0x00, 0x05, 0x00 }, 4, L"if-eqz v0, loc_0000010A" },
	{ { 0x32, 0x10, 0xFD, 0xFF }, 4, L"if-eq v0, v1, loc_000000FA" },
	{ { 0x2B, 0x02, 0x08, 0x00, 0x00, 0x00 }, 6, L"packed-switch v2, loc_00000110" },
	{ { 0x26, 0x02, 0x06, 0x00, 0x00, 0x00 }, 6, L"fill-array-data v2, loc_0000010C" },
	{ { 0x52, 0x10, 0x04, 0x00 }, 4, L"iget v0, v1, field@4" },
	{ { 0x62, 0x00, 0x01, 0x00 }, 4, L"sget-object v0, field@1" },
	{ { 0x90, 0x00, 0x01, 0x02 }, 4, L"add-int v0, v1, v2" },
	{ { 0xB0, 0x10 }, 2, L"add-int/2addr v0, v1" },
	{ { 0xD8, 0x00, 0x01, 0xFF }, 4, L"add-int/lit8 v0, v1, -0x1" },
	{ { 0xD1, 0x10, 0x0A, 0x00 }, 4, L"rsub-int v0, v1, 0xa" },
	{ { 0x0E, 0x00 }, 2, L"return-void" },
	{ { 0x0F, 0x07 }, 2, L"return v7" },
	{ { 0x27, 0x03 }, 2, L"throw v3" },
	{ { 0x2D, 0x00, 0x01, 0x02 }, 4, L"cmpl-float v0, v1, v2" },
	{ { 0x8F, 0x10 }, 2, L"int-to-short v0, v1" },
	{ { 0xFA, 0x20, 0x01, 0x00, 0x10, 0x00, 0x02, 0x00 }, 8, L"invoke-polymorphic {v0, v1}, method@1, proto@2" },
	{ { 0xFD, 0x02, 0x03, 0x00, 0x05, 0x00 }, 6, L"invoke-custom/range {v5 .. v6}, call_site@3" },
	{ { 0xFE, 0x01, 0x02, 0x00 }, 4, L"const-method-handle v1, method_handle@2" },
	{ { 0xFF, 0x01, 0x02, 0x00 }, 4, L"const-method-type v1, proto@2" },
	{ { 0x3E, 0x00 }, 2, nullptr },
	{ { 0x14, 0x00, 0x00, 0x00 }, 4, nullptr },
	{ { 0x00, 0x04 }, 2, nullptr },
};

const int32_t dalvik::text_case_count = static_cast < int32_t > ( sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] ) );

const dalvik::flow_case dalvik::flow_cases [ ] = {
	{ { 0x28, 0x02 }, 2, flow::JUMP, 0x104 },
	{ { 0x39, 0x00, 0x04, 0x00 }, 4, flow::BRANCH, 0x108 },
	{ { 0x6E, 0x10, 0x03, 0x00, 0x00, 0x00 }, 6, flow::CALL, 0 },
	{ { 0x11, 0x00 }, 2, flow::RETURN, 0 },
	{ { 0x27, 0x00 }, 2, flow::STOP, 0 },
	{ { 0x2B, 0x02, 0x08, 0x00, 0x00, 0x00 }, 6, flow::BRANCH, 0 },
	{ { 0x26, 0x02, 0x08, 0x00, 0x00, 0x00 }, 6, flow::NONE, 0 },
};

const int32_t dalvik::flow_case_count = static_cast < int32_t > ( sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] ) );

const dalvik::piece_case dalvik::packed_cases [ ] = {
	{ 0x110, 8, L".packed-switch 0x5" },
	{ 0x118, 4, L".case 0x5, loc_00000106" },
	{ 0x11C, 4, L".case 0x6, loc_0000010C" },
	{ 0x114, 0, nullptr },
};

const int32_t dalvik::packed_case_count = static_cast < int32_t > ( sizeof ( packed_cases ) / sizeof ( packed_cases [ 0 ] ) );

const dalvik::piece_case dalvik::array_cases [ ] = {
	{ 0x200, 8, L".array-data 0x1" },
	{ 0x208, 1, L".element 0x1t" },
	{ 0x209, 1, L".element 0x2t" },
	{ 0x20A, 2, L".element -0x1t" },
};

const int32_t dalvik::array_case_count = static_cast < int32_t > ( sizeof ( array_cases ) / sizeof ( array_cases [ 0 ] ) );

const uint8_t dalvik::packed_payload [ 16 ] = { 0x00, 0x01, 0x02, 0x00, 0x05, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00 };

const uint8_t dalvik::array_payload [ 12 ] = { 0x00, 0x03, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00, 0x01, 0x02, 0xFF, 0x00 };

int32_t dalvik::self_test ( wchar_t* report, int32_t room ) {

	text_line out = { report, room, 0 };
	int32_t failures = 0;
	int32_t passed = 0;

	if ( report && room > 0 )
		report [ 0 ] = 0;

	auto check = [ & ] ( bool ok, const instruction& ins, const wchar_t* want, const wchar_t* what, int32_t index ) {

		wchar_t text [ 200 ];

		format_text ( ins, text, 200 );

		if ( want ? ( ok && base::same_text ( text, want ) ) : !ok ) {

			passed++;

			return;

		}

		failures++;
		out.put ( what );
		out.put ( L" fail " );
		put_decimal ( out, static_cast < uint64_t > ( index ) );
		out.put ( L": got \"" );
		out.put ( ok ? text : L"(bad)" );
		out.put ( L"\" want \"" );
		out.put ( want ? want : L"(bad)" );
		out.put ( L"\"\n" );

	};

	for ( int32_t i = 0; i < text_case_count; i++ ) {

		const text_case& item = text_cases [ i ];
		instruction ins;
		bool ok = decode ( item.bytes, item.length, test_base, ins ) && ins.length == item.length;

		check ( ok, ins, item.text, L"text", i );

	}

	for ( int32_t i = 0; i < flow_case_count; i++ ) {

		const flow_case& item = flow_cases [ i ];
		instruction ins;
		bool ok = decode ( item.bytes, item.length, test_base, ins ) && ins.control == item.control && ins.direct ( ) == ( item.target != 0 ) && ins.target ( ) == item.target;

		if ( ok ) {

			passed++;

			continue;

		}

		failures++;
		out.put ( L"flow fail " );
		put_decimal ( out, static_cast < uint64_t > ( i ) );
		out.put ( L"\n" );

	}

	const uint8_t* packed = packed_payload;
	const uint8_t* array = array_payload;
	payload_piece where;

	where.start = 0x110;
	where.owner = 0x100;

	for ( int32_t i = 0; i < packed_case_count; i++ ) {

		instruction ins;
		bool ok = decode_piece ( packed, sizeof ( packed_payload ), where, packed_cases [ i ].address, ins ) && ins.length == packed_cases [ i ].length;

		check ( ok, ins, packed_cases [ i ].text, L"packed", i );

	}

	where.start = 0x200;
	where.owner = 0x1F0;

	for ( int32_t i = 0; i < array_case_count; i++ ) {

		instruction ins;
		bool ok = decode_piece ( array, sizeof ( array_payload ), where, array_cases [ i ].address, ins ) && ins.length == array_cases [ i ].length;

		check ( ok, ins, array_cases [ i ].text, L"array", i );

	}

	if ( payload_length ( packed, sizeof ( packed_payload ) ) == 16 && payload_length ( array, sizeof ( array_payload ) ) == 12 )
		passed++;
	else {

		failures++;
		out.put ( L"payload length fail\n" );

	}

	out.put ( L"dalvik: " );
	put_decimal ( out, static_cast < uint64_t > ( passed ) );
	out.put ( L" passed, " );
	put_decimal ( out, static_cast < uint64_t > ( failures ) );
	out.put ( L" failed\n" );

	return failures;

}
