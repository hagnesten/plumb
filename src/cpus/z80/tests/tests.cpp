#include "cpus/z80/tests/tests.h"
#include "cpus/z80/table/table.h"
#include "isa/matcher/matcher.h"
#include "base/strings/strings.h"

const isa::text_case cpus::z80::text_cases [ ] = {
	{ "00", L"nop" },
	{ "08", L"ex af, af'" },
	{ "10 FE", L"djnz 0x1000" },
	{ "18 00", L"jr 0x1002" },
	{ "20 FE", L"jr nz, 0x1000" },
	{ "28 02", L"jr z, 0x1004" },
	{ "30 80", L"jr nc, 0xf82" },
	{ "38 7F", L"jr c, 0x1081" },
	{ "01 34 12", L"ld bc, 0x1234" },
	{ "11 34 12", L"ld de, 0x1234" },
	{ "21 34 12", L"ld hl, 0x1234" },
	{ "31 34 12", L"ld sp, 0x1234" },
	{ "09", L"add hl, bc" },
	{ "19", L"add hl, de" },
	{ "29", L"add hl, hl" },
	{ "39", L"add hl, sp" },
	{ "02", L"ld (bc), a" },
	{ "0A", L"ld a, (bc)" },
	{ "12", L"ld (de), a" },
	{ "1A", L"ld a, (de)" },
	{ "22 34 12", L"ld (0x1234), hl" },
	{ "2A 34 12", L"ld hl, (0x1234)" },
	{ "32 34 12", L"ld (0x1234), a" },
	{ "3A 34 12", L"ld a, (0x1234)" },
	{ "03", L"inc bc" },
	{ "33", L"inc sp" },
	{ "0B", L"dec bc" },
	{ "2B", L"dec hl" },
	{ "04", L"inc b" },
	{ "34", L"inc (hl)" },
	{ "3C", L"inc a" },
	{ "05", L"dec b" },
	{ "35", L"dec (hl)" },
	{ "2D", L"dec l" },
	{ "06 12", L"ld b, 0x12" },
	{ "36 12", L"ld (hl), 0x12" },
	{ "3E FF", L"ld a, 0xff" },
	{ "07", L"rlca" },
	{ "0F", L"rrca" },
	{ "17", L"rla" },
	{ "1F", L"rra" },
	{ "27", L"daa" },
	{ "2F", L"cpl" },
	{ "37", L"scf" },
	{ "3F", L"ccf" },
	{ "76", L"halt" },
	{ "40", L"ld b, b" },
	{ "41", L"ld b, c" },
	{ "77", L"ld (hl), a" },
	{ "7E", L"ld a, (hl)" },
	{ "6F", L"ld l, a" },
	{ "80", L"add a, b" },
	{ "86", L"add a, (hl)" },
	{ "8F", L"adc a, a" },
	{ "90", L"sub b" },
	{ "9E", L"sbc a, (hl)" },
	{ "A0", L"and b" },
	{ "A8", L"xor b" },
	{ "AF", L"xor a" },
	{ "B0", L"or b" },
	{ "BE", L"cp (hl)" },
	{ "B9", L"cp c" },
	{ "C0", L"ret nz" },
	{ "C8", L"ret z" },
	{ "D0", L"ret nc" },
	{ "D8", L"ret c" },
	{ "E0", L"ret po" },
	{ "E8", L"ret pe" },
	{ "F0", L"ret p" },
	{ "F8", L"ret m" },
	{ "C1", L"pop bc" },
	{ "F1", L"pop af" },
	{ "C5", L"push bc" },
	{ "F5", L"push af" },
	{ "C9", L"ret" },
	{ "D9", L"exx" },
	{ "E9", L"jp (hl)" },
	{ "F9", L"ld sp, hl" },
	{ "C2 34 12", L"jp nz, 0x1234" },
	{ "FA 34 12", L"jp m, 0x1234" },
	{ "C3 34 12", L"jp 0x1234" },
	{ "D3 12", L"out (0x12), a" },
	{ "DB 12", L"in a, (0x12)" },
	{ "E3", L"ex (sp), hl" },
	{ "EB", L"ex de, hl" },
	{ "F3", L"di" },
	{ "FB", L"ei" },
	{ "C4 34 12", L"call nz, 0x1234" },
	{ "EC 34 12", L"call pe, 0x1234" },
	{ "CD 34 12", L"call 0x1234" },
	{ "C6 12", L"add a, 0x12" },
	{ "CE 12", L"adc a, 0x12" },
	{ "D6 12", L"sub 0x12" },
	{ "DE 12", L"sbc a, 0x12" },
	{ "E6 12", L"and 0x12" },
	{ "EE 12", L"xor 0x12" },
	{ "F6 12", L"or 0x12" },
	{ "FE 12", L"cp 0x12" },
	{ "C7", L"rst 0x0" },
	{ "CF", L"rst 0x8" },
	{ "FF", L"rst 0x38" },
	{ "CB 00", L"rlc b" },
	{ "CB 0E", L"rrc (hl)" },
	{ "CB 17", L"rl a" },
	{ "CB 18", L"rr b" },
	{ "CB 21", L"sla c" },
	{ "CB 2A", L"sra d" },
	{ "CB 33", L"sll e" },
	{ "CB 3C", L"srl h" },
	{ "CB 47", L"bit 0, a" },
	{ "CB 7E", L"bit 7, (hl)" },
	{ "CB 80", L"res 0, b" },
	{ "CB BE", L"res 7, (hl)" },
	{ "CB C0", L"set 0, b" },
	{ "CB FF", L"set 7, a" },
	{ "ED 40", L"in b, (c)" },
	{ "ED 78", L"in a, (c)" },
	{ "ED 70", L"in (c)" },
	{ "ED 41", L"out (c), b" },
	{ "ED 79", L"out (c), a" },
	{ "ED 71", L"out (c), 0" },
	{ "ED 42", L"sbc hl, bc" },
	{ "ED 72", L"sbc hl, sp" },
	{ "ED 4A", L"adc hl, bc" },
	{ "ED 7A", L"adc hl, sp" },
	{ "ED 43 34 12", L"ld (0x1234), bc" },
	{ "ED 73 34 12", L"ld (0x1234), sp" },
	{ "ED 4B 34 12", L"ld bc, (0x1234)" },
	{ "ED 7B 34 12", L"ld sp, (0x1234)" },
	{ "ED 63 34 12", L"ld (0x1234), hl" },
	{ "ED 44", L"neg" },
	{ "ED 4C", L"neg" },
	{ "ED 7C", L"neg" },
	{ "ED 45", L"retn" },
	{ "ED 4D", L"reti" },
	{ "ED 55", L"retn" },
	{ "ED 46", L"im 0" },
	{ "ED 4E", L"im 0" },
	{ "ED 56", L"im 1" },
	{ "ED 5E", L"im 2" },
	{ "ED 66", L"im 0" },
	{ "ED 76", L"im 1" },
	{ "ED 7E", L"im 2" },
	{ "ED 47", L"ld i, a" },
	{ "ED 4F", L"ld r, a" },
	{ "ED 57", L"ld a, i" },
	{ "ED 5F", L"ld a, r" },
	{ "ED 67", L"rrd" },
	{ "ED 6F", L"rld" },
	{ "ED A0", L"ldi" },
	{ "ED A1", L"cpi" },
	{ "ED A2", L"ini" },
	{ "ED A3", L"outi" },
	{ "ED A8", L"ldd" },
	{ "ED A9", L"cpd" },
	{ "ED AA", L"ind" },
	{ "ED AB", L"outd" },
	{ "ED B0", L"ldir" },
	{ "ED B1", L"cpir" },
	{ "ED B2", L"inir" },
	{ "ED B3", L"otir" },
	{ "ED B8", L"lddr" },
	{ "ED B9", L"cpdr" },
	{ "ED BA", L"indr" },
	{ "ED BB", L"otdr" },
	{ "ED 77", L"nop" },
	{ "ED 7F", L"nop" },
	{ "ED 00", L"nop" },
	{ "ED 3F", L"nop" },
	{ "ED 80", L"nop" },
	{ "ED A4", L"nop" },
	{ "ED BF", L"nop" },
	{ "ED C0", L"nop" },
	{ "ED FF", L"nop" },
	{ "DD 09", L"add ix, bc" },
	{ "DD 29", L"add ix, ix" },
	{ "FD 39", L"add iy, sp" },
	{ "DD 21 34 12", L"ld ix, 0x1234" },
	{ "FD 21 34 12", L"ld iy, 0x1234" },
	{ "DD 22 34 12", L"ld (0x1234), ix" },
	{ "FD 2A 34 12", L"ld iy, (0x1234)" },
	{ "DD 23", L"inc ix" },
	{ "FD 2B", L"dec iy" },
	{ "DD 24", L"inc ixh" },
	{ "DD 25", L"dec ixh" },
	{ "DD 26 12", L"ld ixh, 0x12" },
	{ "DD 2C", L"inc ixl" },
	{ "DD 2D", L"dec ixl" },
	{ "DD 2E 12", L"ld ixl, 0x12" },
	{ "FD 24", L"inc iyh" },
	{ "FD 2E 12", L"ld iyl, 0x12" },
	{ "DD 34 05", L"inc (ix+0x5)" },
	{ "DD 35 FB", L"dec (ix-0x5)" },
	{ "DD 36 05 12", L"ld (ix+0x5), 0x12" },
	{ "FD 34 00", L"inc (iy+0x0)" },
	{ "DD 46 05", L"ld b, (ix+0x5)" },
	{ "DD 66 05", L"ld h, (ix+0x5)" },
	{ "DD 7E 80", L"ld a, (ix-0x80)" },
	{ "FD 6E 7F", L"ld l, (iy+0x7f)" },
	{ "DD 70 05", L"ld (ix+0x5), b" },
	{ "DD 75 05", L"ld (ix+0x5), l" },
	{ "FD 77 FF", L"ld (iy-0x1), a" },
	{ "DD 60", L"ld ixh, b" },
	{ "DD 64", L"ld ixh, ixh" },
	{ "DD 65", L"ld ixh, ixl" },
	{ "DD 67", L"ld ixh, a" },
	{ "DD 6C", L"ld ixl, ixh" },
	{ "DD 44", L"ld b, ixh" },
	{ "DD 7D", L"ld a, ixl" },
	{ "FD 54", L"ld d, iyh" },
	{ "FD 69", L"ld iyl, c" },
	{ "DD 86 05", L"add a, (ix+0x5)" },
	{ "DD 8E 05", L"adc a, (ix+0x5)" },
	{ "DD 96 05", L"sub (ix+0x5)" },
	{ "DD 9E 05", L"sbc a, (ix+0x5)" },
	{ "DD A6 05", L"and (ix+0x5)" },
	{ "DD AE 05", L"xor (ix+0x5)" },
	{ "DD B6 05", L"or (ix+0x5)" },
	{ "DD BE 05", L"cp (ix+0x5)" },
	{ "FD BE FE", L"cp (iy-0x2)" },
	{ "DD 84", L"add a, ixh" },
	{ "DD 85", L"add a, ixl" },
	{ "DD 8C", L"adc a, ixh" },
	{ "DD 95", L"sub ixl" },
	{ "DD 9C", L"sbc a, ixh" },
	{ "DD A5", L"and ixl" },
	{ "DD AC", L"xor ixh" },
	{ "DD B5", L"or ixl" },
	{ "DD BC", L"cp ixh" },
	{ "FD 85", L"add a, iyl" },
	{ "FD BD", L"cp iyl" },
	{ "DD E1", L"pop ix" },
	{ "DD E3", L"ex (sp), ix" },
	{ "DD E5", L"push ix" },
	{ "DD E9", L"jp (ix)" },
	{ "DD F9", L"ld sp, ix" },
	{ "FD E9", L"jp (iy)" },
	{ "DD CB 05 06", L"rlc (ix+0x5)" },
	{ "DD CB 05 3E", L"srl (ix+0x5)" },
	{ "DD CB 05 00", L"rlc (ix+0x5), b" },
	{ "DD CB FB 37", L"sll (ix-0x5), a" },
	{ "DD CB 05 46", L"bit 0, (ix+0x5)" },
	{ "DD CB 05 7E", L"bit 7, (ix+0x5)" },
	{ "DD CB 05 40", L"bit 0, (ix+0x5)" },
	{ "DD CB 05 86", L"res 0, (ix+0x5)" },
	{ "DD CB 05 87", L"res 0, (ix+0x5), a" },
	{ "DD CB 05 FE", L"set 7, (ix+0x5)" },
	{ "DD CB 05 C0", L"set 0, (ix+0x5), b" },
	{ "FD CB 10 16", L"rl (iy+0x10)" },
	{ "FD CB 10 5E", L"bit 3, (iy+0x10)" },
	{ "FD CB 10 AE", L"res 5, (iy+0x10)" },
	{ "FD CB 10 EE", L"set 5, (iy+0x10)" },
	{ "DD", L"nop" },
	{ "FD", L"nop" },
	{ "CB", nullptr },
	{ "C3 34", nullptr },
};

const int32_t cpus::z80::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::z80::flow_cases [ ] = {
	{ "C3 34 12", isa::flow::JUMP, 0x1234, false },
	{ "C2 34 12", isa::flow::BRANCH, 0x1234, true },
	{ "18 FE", isa::flow::JUMP, 0x1000, false },
	{ "20 FE", isa::flow::BRANCH, 0x1000, true },
	{ "10 FE", isa::flow::BRANCH, 0x1000, true },
	{ "CD 34 12", isa::flow::CALL, 0x1234, false },
	{ "C4 34 12", isa::flow::CALL, 0x1234, false },
	{ "C9", isa::flow::RETURN, 0, false },
	{ "C0", isa::flow::RETURN, 0, true },
	{ "E9", isa::flow::JUMP, 0, false },
	{ "DD E9", isa::flow::JUMP, 0, false },
	{ "FD E9", isa::flow::JUMP, 0, false },
	{ "FF", isa::flow::CALL, 0x38, false },
	{ "ED 4D", isa::flow::RETURN, 0, false },
	{ "ED 45", isa::flow::RETURN, 0, false },
	{ "76", isa::flow::NONE, 0, false },
};

const int32_t cpus::z80::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

bool cpus::z80::prefix_rows ( isa::test_report& report ) {

	const uint8_t stream [ ] = { 0xDD, 0x00, 0xFD, 0xDD, 0x21, 0x34, 0x12, 0xDD, 0x76, 0xED, 0x77, 0xFD, 0xED, 0x4D };
	const wchar_t* const want [ ] = { L"nop", L"nop", L"nop", L"ld ix, 0x1234", L"nop", L"halt", L"nop", L"nop", L"reti" };
	const uint8_t lengths [ ] = { 1, 1, 1, 4, 1, 1, 2, 1, 2 };
	size_t at = 0;
	bool good = true;

	for ( int32_t i = 0; i < 9; i++ ) {

		isa::instruction ins;
		wchar_t text [ 80 ];

		if ( !isa::decode ( cpu, stream + at, sizeof ( stream ) - at, 0x1000 + at, ins ) ) {

			report.line.put ( L"z80 prefix row failed to decode\n" );

			return false;

		}

		isa::format_text ( ins, text, 80 );

		if ( ins.length != lengths [ i ] || !base::same_text ( text, want [ i ] ) ) {

			report.line.put ( L"z80 prefix row got " );
			report.line.put ( text );
			report.line.put ( L"\n" );
			good = false;

		}

		at += ins.length;

	}

	return good;

}

int32_t cpus::z80::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );

	int32_t plain = isa::count_opcodes ( cpu, "" );
	int32_t bits = isa::count_opcodes ( cpu, "CB" );
	int32_t extended = isa::count_opcodes ( cpu, "ED" );

	if ( plain == 256 && bits == 256 && extended == 256 && prefix_rows ( result ) )
		result.passed++;
	else {

		result.failed++;
		result.line.put ( L"z80 opcode counts " );
		isa::put_decimal ( result.line, static_cast < uint64_t > ( plain ) );
		result.line.put ( L" " );
		isa::put_decimal ( result.line, static_cast < uint64_t > ( bits ) );
		result.line.put ( L" " );
		isa::put_decimal ( result.line, static_cast < uint64_t > ( extended ) );
		result.line.put ( L"\n" );

	}

	isa::run_sweep ( cpu, 0x280, 200000, result );
	isa::finish ( result, L"z80" );

	return result.failed;

}
