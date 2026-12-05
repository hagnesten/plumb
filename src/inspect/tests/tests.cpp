#include "inspect/tests/tests.h"
#include "inspect/entropy/entropy.h"
#include "inspect/der/der.h"
#include "inspect/pe/pe.h"
#include "inspect/elf/elf.h"
#include "inspect/detect/detect.h"
#include "inspect/rules/rules.h"
#include "base/bytes/bytes.h"
#include "base/strings/strings.h"

void inspect::verify ( gauge::test_tally& tally, bool ok, const wchar_t* what ) {

	if ( ok ) {

		tally.passed++;

		return;

	}

	tally.failed++;
	tally.notes.add ( L"inspect fail " ).add ( what ).add ( L"\n" );

}

bool inspect::report_has ( const info_report& report, const wchar_t* name, row_kind kind ) {

	for ( const info_row& row : report.rows ) {

		if ( row.kind == kind && base::same_text ( row.name.get ( ), name ) )
			return true;

	}

	return false;

}

void inspect::build_test_pe ( base::list < uint8_t >& out, bool rich ) {

	out.fill ( 0x600, 0 );

	uint8_t* d = out.data ( );

	auto put16 = [ & ] ( uint32_t at, uint32_t value ) {

		d [ at ] = static_cast < uint8_t > ( value );
		d [ at + 1 ] = static_cast < uint8_t > ( value >> 8 );

	};

	auto put32 = [ & ] ( uint32_t at, uint32_t value ) {

		put16 ( at, value & 0xFFFF );
		put16 ( at + 2, value >> 16 );

	};

	auto text = [ & ] ( uint32_t at, const char* value ) {

		for ( int32_t i = 0; value [ i ]; i++ )
			d [ at + static_cast < uint32_t > ( i ) ] = static_cast < uint8_t > ( value [ i ] );

	};

	uint32_t pe = 0x100;

	put16 ( 0, 0x5A4D );
	put32 ( 0x3C, pe );
	text ( 0x40, "This program cannot be run in DOS mode." );

	if ( rich ) {

		uint32_t id = ( 0x0105u << 16 ) | 30159u;
		uint32_t count = 5;
		uint32_t sum = 0x80;

		for ( uint32_t i = 0; i < 0x80; i++ ) {

			if ( i >= 0x3C && i < 0x40 )
				continue;

			uint32_t b = d [ i ];
			uint32_t shift = i & 31;

			sum += shift ? ( b << shift ) | ( b >> ( 32 - shift ) ) : b;

		}

		sum += ( id << 5 ) | ( id >> 27 );
		put32 ( 0x80, 0x536E6144 ^ sum );
		put32 ( 0x84, sum );
		put32 ( 0x88, sum );
		put32 ( 0x8C, sum );
		put32 ( 0x90, id ^ sum );
		put32 ( 0x94, count ^ sum );
		put32 ( 0x98, 0x68636952 );
		put32 ( 0x9C, sum );

	}

	put32 ( pe, 0x00004550 );
	put16 ( pe + 4, 0x8664 );
	put16 ( pe + 6, 2 );
	put16 ( pe + 20, 0xF0 );
	put16 ( pe + 22, 0x22 );

	uint32_t oh = pe + 24;

	put16 ( oh, 0x20B );
	d [ oh + 2 ] = 14;
	d [ oh + 3 ] = 38;
	put32 ( oh + 16, 0x1000 );
	put32 ( oh + 24, 0x40000000 );
	put32 ( oh + 28, 0x1 );
	put32 ( oh + 32, 0x1000 );
	put32 ( oh + 36, 0x200 );
	put32 ( oh + 56, 0x3000 );
	put32 ( oh + 60, 0x200 );
	put16 ( oh + 68, 3 );
	put16 ( oh + 70, 0x8160 );
	put32 ( oh + 108, 16 );
	put32 ( oh + 112 + 8, 0x2000 );
	put32 ( oh + 112 + 12, 40 );

	uint32_t sections = oh + 0xF0;

	text ( sections, ".text" );
	put32 ( sections + 8, 0x100 );
	put32 ( sections + 12, 0x1000 );
	put32 ( sections + 16, 0x200 );
	put32 ( sections + 20, 0x200 );
	put32 ( sections + 36, 0x60000020 );
	text ( sections + 40, "UPX0" );
	put32 ( sections + 48, 0x200 );
	put32 ( sections + 52, 0x2000 );
	put32 ( sections + 56, 0x200 );
	put32 ( sections + 60, 0x400 );
	put32 ( sections + 76, 0xC0000040 );

	d [ 0x200 ] = 0xC3;

	put32 ( 0x400, 0x2040 );
	put32 ( 0x40C, 0x2080 );
	put32 ( 0x410, 0x2060 );
	put32 ( 0x440, 0x2090 );
	put32 ( 0x460, 0x2090 );
	text ( 0x480, "KERNEL32.dll" );
	text ( 0x492, "ExitProcess" );

}

void inspect::test_basics ( gauge::test_tally& tally ) {

	base::list < uint8_t > flat;
	base::list < uint8_t > mixed;

	flat.fill ( 4096, 7 );
	mixed.resize ( 4096 );

	for ( int32_t i = 0; i < 4096; i++ )
		mixed [ static_cast < size_t > ( i ) ] = static_cast < uint8_t > ( i );

	verify ( tally, shannon ( flat.data ( ), 4096 ) < 0.0001, L"entropy of constant data" );
	verify ( tally, shannon ( mixed.data ( ), 4096 ) > 7.999 && shannon ( mixed.data ( ), 4096 ) < 8.001, L"entropy of uniform data" );

	base::list < float > blocks;

	verify ( tally, entropy_blocks ( mixed.data ( ), 4096, 16, blocks ) == 16 && blocks [ 0 ] > 7.9f, L"entropy blocks" );

	base::writer time;

	unix_time ( 0, time );
	verify ( tally, base::same_text ( time.text ( ), L"1970-01-01 00:00:00 UTC" ), L"epoch time" );
	time.clear ( );
	unix_time ( 1700000000, time );
	verify ( tally, base::same_text ( time.text ( ), L"2023-11-14 22:13:20 UTC" ), L"unix time" );

	const uint8_t hay [ ] = { 'a', 'b', 'c', 'a', 'b', 'd' };
	const uint8_t needle [ ] = { 'a', 'b', 'd' };

	verify ( tally, base::find_bytes ( hay, 6, needle, 3 ) == 3, L"find bytes" );
	verify ( tally, base::find_text ( hay, 6, "abc" ) == 0 && base::find_text ( hay, 6, "zz" ) == -1, L"find text" );

	byte_view view { hay, 6 };

	verify ( tally, u16 ( view, 0 ) == 0x6261 && u16 ( view, 0, true ) == 0x6162 && u32 ( view, 4 ) == 0, L"bounded reads" );

}

void inspect::test_der ( gauge::test_tally& tally ) {

	const uint8_t name [ ] = { 0x30, 0x0F, 0x31, 0x0D, 0x30, 0x0B, 0x06, 0x03, 0x55, 0x04, 0x03, 0x13, 0x04, 'T', 'e', 's', 't', 0x00, 0x00 };
	byte_view view { name, 17 };
	der_item item;
	base::writer text;

	verify ( tally, der_read ( view, 0, 17, item ) && item.tag == 0x30 && item.length == 15, L"der sequence" );
	der_name ( view, item, text );
	verify ( tally, base::same_text ( text.text ( ), L"CN=Test" ), L"der name" );

	const uint8_t stamp [ ] = { 0x17, 0x0D, '2', '5', '0', '1', '0', '2', '0', '3', '0', '4', '0', '5', 'Z' };
	byte_view time_view { stamp, sizeof ( stamp ) };

	text.clear ( );

	verify ( tally, der_read ( time_view, 0, time_view.size, item ), L"der time item" );
	der_time ( time_view, item, text );
	verify ( tally, base::same_text ( text.text ( ), L"2025-01-02 03:04:05 UTC" ), L"der utc time" );

	const uint8_t broken [ ] = { 0x30, 0x84, 0xFF, 0xFF, 0xFF, 0xFF };
	byte_view broken_view { broken, sizeof ( broken ) };

	verify ( tally, !der_read ( broken_view, 0, broken_view.size, item ), L"der length past the end" );

	signature_info signature;

	verify ( tally, !read_signature ( broken_view, 0, broken_view.size, signature ), L"bad signature rejected" );

}

void inspect::test_pe ( gauge::test_tally& tally ) {

	base::list < uint8_t > bytes;

	build_test_pe ( bytes, true );

	byte_view view { bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) };
	pe_image image;

	verify ( tally, open_image ( view, image ) && image.plus && image.sections == 2 && image.image_base == 0x140000000ull, L"open pe" );

	uint64_t offset = 0;

	verify ( tally, image_offset ( image, 0x2090, offset ) && offset == 0x490, L"rva to offset" );
	verify ( tally, !image_offset ( image, 0x9000, offset ), L"rva outside sections" );

	rich_header rich;

	verify ( tally, read_rich ( image, rich ) && rich.entries.count ( ) == 1 && rich.entries [ 0 ].product == 0x0105 && rich.entries [ 0 ].build == 30159 && rich.entries [ 0 ].count == 5, L"rich entries" );
	verify ( tally, rich.key == rich.computed, L"rich checksum" );
	verify ( tally, base::same_text ( rich_studio ( 0x0105, 30159 ), L"Visual Studio 2022" ) && base::same_text ( rich_studio ( 0x0093, 30729 ), L"Visual Studio 2008" ) && base::same_text ( rich_product ( 0x0102 ), L"Linker 14" ), L"rich names" );

	info_report headers;
	info_report imports;
	info_report sections;
	info_report exports;
	info_report certificates;

	pe_headers ( image, headers );
	pe_imports ( image, imports );
	pe_sections ( image, sections );
	pe_exports ( image, exports );
	pe_certificates ( image, certificates );

	verify ( tally, report_has ( headers, L"Rich header", row_kind::HEADING ) && report_has ( headers, L"AddressOfEntryPoint", row_kind::FIELD ), L"pe headers" );
	verify ( tally, report_has ( imports, L"KERNEL32.dll", row_kind::HEADING ) && report_has ( imports, L"ExitProcess", row_kind::FIELD ), L"pe imports" );
	verify ( tally, report_has ( sections, L".text", row_kind::FIELD ) && report_has ( sections, L"UPX0", row_kind::FIELD ), L"pe sections" );
	verify ( tally, report_has ( exports, L"No exports.", row_kind::TEXT ) && report_has ( certificates, L"The file is not signed.", row_kind::TEXT ), L"pe empty tabs" );

	base::list < finding > found;

	detect ( view, found );
	verify ( tally, has_finding ( found, L"UPX" ), L"detect upx section" );
	verify ( tally, has_finding ( found, L"Microsoft Visual C++ (Visual Studio 2022)" ), L"detect msvc from rich" );
	verify ( tally, has_finding ( found, L"Tiny import table" ), L"detect tiny imports" );
	verify ( tally, has_finding ( found, L"PE32+ x86-64 executable, console" ), L"detect format" );

	bytes [ 0x40 ] ^= 1;
	view.data = bytes.data ( );

	rich_header edited;

	verify ( tally, read_rich ( image, edited ) && edited.key != edited.computed, L"rich edit detected" );

	bytes.resize ( 0x120 );
	view.size = 0x120;

	pe_image truncated;

	verify ( tally, !open_image ( view, truncated ), L"truncated pe rejected" );

}

void inspect::test_elf ( gauge::test_tally& tally ) {

	base::list < uint8_t > bytes;

	bytes.fill ( 64, 0 );

	uint8_t* d = bytes.data ( );

	d [ 0 ] = 0x7F;
	d [ 1 ] = 'E';
	d [ 2 ] = 'L';
	d [ 3 ] = 'F';
	d [ 4 ] = 2;
	d [ 5 ] = 1;
	d [ 6 ] = 1;
	d [ 16 ] = 2;
	d [ 18 ] = 62;
	d [ 24 ] = 0x10;
	d [ 25 ] = 0x10;

	byte_view view { d, 64 };
	elf_image image;

	verify ( tally, open_elf ( view, image ) && image.wide && !image.big && image.machine == 62 && image.entry == 0x1010, L"open elf" );

	info_report headers;

	elf_headers ( image, headers );
	verify ( tally, report_has ( headers, L"e_entry", row_kind::FIELD ) && report_has ( headers, L"EI_CLASS", row_kind::FIELD ), L"elf headers" );

	base::list < finding > found;

	detect ( view, found );
	verify ( tally, has_finding ( found, L"ELF64 x86-64 executable" ) && has_finding ( found, L"Statically linked" ), L"detect elf" );

	base::list < uint8_t > padded;

	padded.fill ( 8192, 0 );

	for ( int32_t i = 0; i < 64; i++ )
		padded [ static_cast < size_t > ( i ) ] = d [ i ];

	const char* late = "\x0F\x0A\x02\x7B";
	const char* go = "\x1D\x35\x7A\x38\x2F\x33\x36\x3E\x7A\x13\x1E\x60\x7A\x78";

	for ( int32_t i = 0; late [ i ]; i++ )
		padded [ static_cast < size_t > ( 6000 + i ) ] = static_cast < uint8_t > ( late [ i ] ) ^ mark_key;

	for ( int32_t i = 0; go [ i ]; i++ )
		padded [ static_cast < size_t > ( 7000 + i ) ] = static_cast < uint8_t > ( go [ i ] ) ^ mark_key;

	byte_view padded_view { padded.data ( ), 8192 };

	detect ( padded_view, found );
	verify ( tally, !has_finding ( found, L"UPX" ) && has_finding ( found, L"Go" ), L"marks respect their search window" );

	for ( int32_t i = 0; late [ i ]; i++ )
		padded [ static_cast < size_t > ( 100 + i ) ] = static_cast < uint8_t > ( late [ i ] ) ^ mark_key;

	detect ( padded_view, found );
	verify ( tally, has_finding ( found, L"UPX" ), L"upx magic near the headers" );

}

void inspect::test_rules ( gauge::test_tally& tally ) {

	rule_set set;
	const char* source =
		"rule text_match : demo { meta: author = \"x\" strings: $a = \"hello\" nocase $b = \"wd\" wide condition: $a and #b == 1 and @a == 2 }\n"
		"rule hex_jump { strings: $h = { 4D 5A [2-4] 9? ?F } condition: $h at 10 }\n"
		"rule reads { condition: uint16(0) == 0x6968 and uint16be(0) == 0x6869 and filesize < 1KB and int8(30) == -1 }\n"
		"rule counting { strings: $a = \"hello\" nocase $c = \"zzz\" $d = \"MZ\" condition: 2 of ($a, $c, $d) and not all of them and any of ($c*, $d) }\n"
		"rule missing { strings: $c = \"zzz\" condition: $c or $c in (0..4) }\n";

	verify ( tally, compile_rules ( source, base::text_length ( source ), set ) && set.rules.count ( ) == 5, L"compile rules" );

	uint8_t data [ 32 ] = { 'h', 'i', 'H', 'E', 'L', 'L', 'O', 0, 'w', 0, 'M', 'Z', 1, 2, 3, 0x95, 0x3F, 'w', 0, 'd', 0 };

	data [ 31 ] = 0;
	data [ 30 ] = 0xFF;

	byte_view view { data, 32 };

	verify ( tally, match_rules ( set, view, 0 ) == 4, L"match count" );
	verify ( tally, set.rules.count ( ) == 5 && set.rules [ 0 ].matched, L"text, nocase, wide, count and offset" );
	verify ( tally, set.rules.count ( ) == 5 && set.rules [ 1 ].matched, L"hex with jump and nibbles" );
	verify ( tally, set.rules.count ( ) == 5 && set.rules [ 2 ].matched, L"integer reads and filesize" );
	verify ( tally, set.rules.count ( ) == 5 && set.rules [ 3 ].matched, L"of expressions" );
	verify ( tally, set.rules.count ( ) == 5 && !set.rules [ 4 ].matched, L"missing string" );

	rule_set bad;
	const char* broken = "rule ok { condition: true }\nrule broken {\n strings: $a = \"x\"\n condition: $b }";

	verify ( tally, !compile_rules ( broken, base::text_length ( broken ), bad ) && bad.problem_line == 4, L"error line" );

	rule_set builtin;

	verify ( tally, compile_rules ( default_rules, base::text_length ( default_rules ), builtin ) && builtin.rules.count ( ) == 6, L"built in rules compile" );

	info_report report;

	rules_report ( set, report );
	verify ( tally, report.rows.count ( ) > 5 && report.rows [ 0 ].kind == row_kind::TEXT, L"rules report" );

}

int32_t inspect::self_test ( wchar_t* report, int32_t room ) {

	gauge::test_tally tally;

	test_basics ( tally );
	test_der ( tally );
	test_pe ( tally );
	test_elf ( tally );
	test_rules ( tally );

	base::writer line;

	line.add ( tally.notes.text ( ) ).add ( L"inspect: " ).number ( tally.passed ).add ( L" passed, " ).number ( tally.failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return tally.failed;

}
