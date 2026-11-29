#include "dalvik/tests/tests.h"
#include "dalvik/decoder/decoder.h"
#include "dalvik/printer/printer.h"
#include "loader/dex/dex.h"
#include "loader/dexdebug/dexdebug.h"
#include "loader/dexvalues/dexvalues.h"
#include "loader/dexcontainer/dexcontainer.h"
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

	case_tally tally;

	tally.out = &out;
	dex_tests ( tally );
	passed += tally.passed;
	failures += tally.failures;

	out.put ( L"dalvik: " );
	put_decimal ( out, static_cast < uint64_t > ( passed ) );
	out.put ( L" passed, " );
	put_decimal ( out, static_cast < uint64_t > ( failures ) );
	out.put ( L" failed\n" );

	return failures;

}

const uint8_t dalvik::mutf8_bytes [ 19 ] = { 0x41, 0xC3, 0xA9, 0xE2, 0x9C, 0x93, 0xED, 0xA0, 0xBD, 0xED, 0xB8, 0x80, 0xC0, 0x80, 0xF0, 0x9F, 0x98, 0x80, 0xC3 };

const uint16_t dalvik::mutf8_units [ 9 ] = { 0x41, 0xE9, 0x2713, 0xD83D, 0xDE00, 0x0000, 0xD83D, 0xDE00, 0xFFFD };

const uint8_t dalvik::value_bytes [ 28 ] = { 0x04, 0x2A, 0x24, 0xFE, 0xFF, 0x30, 0xC0, 0x3F, 0x31, 0x02, 0xC0, 0x3F, 0x1E, 0x1C, 0x02, 0x00, 0x05, 0x00, 0xFB, 0x86, 0x89, 0x67, 0x45, 0x23, 0x01, 0x23, 0x36, 0x04 };

const wchar_t* const dalvik::value_texts [ 9 ] = { L"0x2a", L"-0x2", L"1.5f", L"-2.25", L"true", L"null", L"{ 0x5t, -0x5t }", L"0x123456789L", L"'\x0436'" };

const uint8_t dalvik::debug_bytes [ 18 ] = { 0x00, 0x0A, 0x00, 0x07, 0x0E, 0x03, 0x01, 0x00, 0x00, 0x01, 0x03, 0x05, 0x01, 0x1F, 0x06, 0x01, 0x08, 0x00 };

const uint8_t dalvik::compact_code [ 16 ] = { 0x00, 0x00, 0x10, 0x00, 0x10, 0x22, 0x61, 0x00, 0x0E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

const uint8_t dalvik::compact_table [ 32 ] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x00, 0x0A, 0x05, 0x10, 0x00, 0x04, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00 };

void dalvik::case_tally::check ( bool ok, const wchar_t* what ) {

	if ( ok ) {

		passed++;

		return;

	}

	failures++;
	out->put ( L"dex fail: " );
	out->put ( what );
	out->put ( L"\n" );

}

void dalvik::put32 ( uint8_t* at, uint32_t value ) {

	for ( int32_t k = 0; k < 4; k++ )
		at [ k ] = static_cast < uint8_t > ( value >> ( k * 8 ) );

}

void dalvik::fake_dex ( uint8_t* at ) {

	const char* magic = "dex\n035";

	for ( int32_t k = 0; k < 0x70; k++ )
		at [ k ] = 0;

	for ( int32_t k = 0; k < 7; k++ )
		at [ k ] = static_cast < uint8_t > ( magic [ k ] );

	put32 ( at + 32, 0x70 );
	put32 ( at + 36, 0x70 );
	put32 ( at + 40, 0x12345678 );

}

void dalvik::dex_tests ( case_tally& tally ) {

	uint16_t units [ 16 ];
	int32_t count = loader::dex_mutf8_units ( mutf8_bytes, sizeof ( mutf8_bytes ), units, 16 );
	bool same = count == 9;

	for ( int32_t k = 0; same && k < 9; k++ )
		same = units [ k ] == mutf8_units [ k ];

	tally.check ( same, L"mutf8 units" );

	base::writer text;
	uint16_t lone [ 3 ] = { 0x61, 0xD800, 0x62 };

	loader::dex_put_units ( text, units, count, true );
	tally.check ( base::same_text ( text.text ( ), L"A\x00E9\x2713\xD83D\xDE00\\u0000\xD83D\xDE00\xFFFD" ), L"mutf8 quoted" );
	text.clear ( );
	loader::dex_put_units ( text, lone, 3, true );
	tally.check ( base::same_text ( text.text ( ), L"a\\ud800b" ), L"lone surrogate escaped" );

	loader::dex_part part;

	part.data = value_bytes;
	part.size = sizeof ( value_bytes );

	loader::dex_cursor r;

	r.data = value_bytes;
	r.size = sizeof ( value_bytes );

	for ( int32_t k = 0; k < 9; k++ ) {

		loader::dex_value value;

		text.clear ( );

		bool read = loader::dex_value_read ( part, r, value, 0 );

		if ( read )
			loader::dex_value_text ( part, value, text, 0 );

		tally.check ( read && base::same_text ( text.text ( ), value_texts [ k ] ), value_texts [ k ] );

	}

	tally.check ( r.at == sizeof ( value_bytes ) && !r.failed, L"values consumed" );

	loader::dex_part debug_part;
	loader::dex_debug info;

	debug_part.data = debug_bytes;
	debug_part.size = sizeof ( debug_bytes );

	bool decoded = loader::dex_debug_read ( debug_part, 0, 1, 2, 0, true, 8, info );

	tally.check ( decoded && info.line_start == 10 && info.positions.count ( ) == 2 && info.positions [ 0 ].address == 0 && info.positions [ 0 ].line == 10 && info.positions [ 1 ].address == 4 && info.positions [ 1 ].line == 12, L"debug positions" );
	tally.check ( info.locals.count ( ) == 2 && info.locals [ 0 ].reg == 1 && info.locals [ 0 ].start == 0 && info.locals [ 0 ].end == 3 && info.locals [ 1 ].start == 4 && info.locals [ 1 ].end == 8 && info.locals [ 1 ].kind == loader::dex_local_kind::RESTART, L"debug local ranges" );
	tally.check ( info.events.count ( ) == 7 && info.events [ 0 ].kind == loader::dex_event_kind::PROLOGUE && info.events [ 2 ].kind == loader::dex_event_kind::START && info.events [ 3 ].kind == loader::dex_event_kind::END && info.events [ 3 ].address == 3 && info.events [ 6 ].kind == loader::dex_event_kind::EPILOGUE, L"debug events" );
	tally.check ( loader::dex_debug_line ( info, 3 ) == 10 && loader::dex_debug_line ( info, 5 ) == 12 && loader::dex_debug_local ( info, 1, 2 ) && !loader::dex_debug_local ( info, 1, 3 ), L"debug lookups" );

	loader::dex_part compact;
	loader::dex_code shape;

	compact.data = compact_code;
	compact.size = sizeof ( compact_code );
	compact.compact = true;

	bool coded = loader::dex_code_read ( compact, 4, shape );

	tally.check ( coded && shape.item == 2 && shape.insns == 8 && shape.registers == 20 && shape.ins == 2 && shape.outs == 1 && shape.tries == 0 && shape.units == 3 && shape.try_items == 16, L"compact code item" );

	loader::dex_part table;

	table.data = compact_table;
	table.size = sizeof ( compact_table );
	table.compact = true;
	table.method_count = 20;
	table.debug_pos = 0x10;
	table.debug_table = 8;
	table.debug_base = 0x40;
	tally.check ( loader::dex_compact_debug ( table, 1 ) == 0x45 && loader::dex_compact_debug ( table, 3 ) == 0x55 && loader::dex_compact_debug ( table, 0 ) == 0 && loader::dex_compact_debug ( table, 18 ) == 0x60 && loader::dex_compact_debug ( table, 17 ) == 0, L"compact debug table" );

	uint8_t box [ 320 ];

	for ( int32_t k = 0; k < 320; k++ )
		box [ k ] = 0;

	const char* old_magic = "vdex021";
	const char* new_magic = "vdex027";

	for ( int32_t k = 0; k < 7; k++ )
		box [ k ] = static_cast < uint8_t > ( old_magic [ k ] );

	box [ 8 ] = '0';
	box [ 9 ] = '0';
	box [ 10 ] = '2';
	put32 ( box + 12, 2 );
	put32 ( box + 36, 232 );
	fake_dex ( box + 52 );
	fake_dex ( box + 168 );

	base::list < loader::dex_span > spans;
	base::writer kind;

	tally.check ( loader::dex_vdex_spans ( box, 280, spans, kind ) && spans.count ( ) == 2 && spans [ 0 ].offset == 52 && spans [ 1 ].offset == 168 && spans [ 1 ].size == 0x70, L"vdex 021 spans" );

	for ( int32_t k = 0; k < 320; k++ )
		box [ k ] = 0;

	for ( int32_t k = 0; k < 7; k++ )
		box [ k ] = static_cast < uint8_t > ( new_magic [ k ] );

	put32 ( box + 8, 4 );
	put32 ( box + 12, 0 );
	put32 ( box + 16, 60 );
	put32 ( box + 20, 8 );
	put32 ( box + 24, 1 );
	put32 ( box + 28, 68 );
	put32 ( box + 32, 224 );
	put32 ( box + 36, 2 );
	put32 ( box + 48, 3 );
	fake_dex ( box + 68 );
	fake_dex ( box + 180 );
	spans.clear ( );
	kind.clear ( );
	tally.check ( loader::dex_vdex_spans ( box, 292, spans, kind ) && spans.count ( ) == 2 && spans [ 0 ].offset == 68 && spans [ 1 ].offset == 180 && base::same_text ( kind.text ( ), L"vdex 027 container" ), L"vdex 027 spans" );

	for ( int32_t k = 0; k < 320; k++ )
		box [ k ] = 0;

	fake_dex ( box + 40 );
	spans.clear ( );
	loader::dex_carve ( box, 320, 0, 320, spans );
	tally.check ( spans.count ( ) == 1 && spans [ 0 ].offset == 40, L"carved dex" );

}