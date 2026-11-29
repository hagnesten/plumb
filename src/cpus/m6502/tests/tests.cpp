#include "cpus/m6502/tests/tests.h"
#include "cpus/m6502/table/table.h"
#include "cpus/m6502/hooks/hooks.h"
#include "isa/matcher/matcher.h"
#include "base/strings/strings.h"

const isa::text_case cpus::m6502::base_cases [ ] = {
	{ "01 12", L"ora (0x12,x)" },
	{ "05 12", L"ora 0x12" },
	{ "09 12", L"ora #0x12" },
	{ "0D 34 12", L"ora 0x1234" },
	{ "11 12", L"ora (0x12),y" },
	{ "15 12", L"ora 0x12,x" },
	{ "19 34 12", L"ora 0x1234,y" },
	{ "1D 34 12", L"ora 0x1234,x" },
	{ "21 12", L"and (0x12,x)" },
	{ "25 12", L"and 0x12" },
	{ "29 12", L"and #0x12" },
	{ "2D 34 12", L"and 0x1234" },
	{ "31 12", L"and (0x12),y" },
	{ "35 12", L"and 0x12,x" },
	{ "39 34 12", L"and 0x1234,y" },
	{ "3D 34 12", L"and 0x1234,x" },
	{ "41 12", L"eor (0x12,x)" },
	{ "45 12", L"eor 0x12" },
	{ "49 12", L"eor #0x12" },
	{ "4D 34 12", L"eor 0x1234" },
	{ "51 12", L"eor (0x12),y" },
	{ "55 12", L"eor 0x12,x" },
	{ "59 34 12", L"eor 0x1234,y" },
	{ "5D 34 12", L"eor 0x1234,x" },
	{ "61 12", L"adc (0x12,x)" },
	{ "65 12", L"adc 0x12" },
	{ "69 12", L"adc #0x12" },
	{ "6D 34 12", L"adc 0x1234" },
	{ "71 12", L"adc (0x12),y" },
	{ "75 12", L"adc 0x12,x" },
	{ "79 34 12", L"adc 0x1234,y" },
	{ "7D 34 12", L"adc 0x1234,x" },
	{ "81 12", L"sta (0x12,x)" },
	{ "85 12", L"sta 0x12" },
	{ "8D 34 12", L"sta 0x1234" },
	{ "91 12", L"sta (0x12),y" },
	{ "95 12", L"sta 0x12,x" },
	{ "99 34 12", L"sta 0x1234,y" },
	{ "9D 34 12", L"sta 0x1234,x" },
	{ "A1 12", L"lda (0x12,x)" },
	{ "A5 12", L"lda 0x12" },
	{ "A9 12", L"lda #0x12" },
	{ "AD 34 12", L"lda 0x1234" },
	{ "B1 12", L"lda (0x12),y" },
	{ "B5 12", L"lda 0x12,x" },
	{ "B9 34 12", L"lda 0x1234,y" },
	{ "BD 34 12", L"lda 0x1234,x" },
	{ "C1 12", L"cmp (0x12,x)" },
	{ "C5 12", L"cmp 0x12" },
	{ "C9 12", L"cmp #0x12" },
	{ "CD 34 12", L"cmp 0x1234" },
	{ "D1 12", L"cmp (0x12),y" },
	{ "D5 12", L"cmp 0x12,x" },
	{ "D9 34 12", L"cmp 0x1234,y" },
	{ "DD 34 12", L"cmp 0x1234,x" },
	{ "E1 12", L"sbc (0x12,x)" },
	{ "E5 12", L"sbc 0x12" },
	{ "E9 12", L"sbc #0x12" },
	{ "ED 34 12", L"sbc 0x1234" },
	{ "F1 12", L"sbc (0x12),y" },
	{ "F5 12", L"sbc 0x12,x" },
	{ "F9 34 12", L"sbc 0x1234,y" },
	{ "FD 34 12", L"sbc 0x1234,x" },
	{ "06 12", L"asl 0x12" },
	{ "0A", L"asl a" },
	{ "0E 34 12", L"asl 0x1234" },
	{ "16 12", L"asl 0x12,x" },
	{ "1E 34 12", L"asl 0x1234,x" },
	{ "26 12", L"rol 0x12" },
	{ "2A", L"rol a" },
	{ "2E 34 12", L"rol 0x1234" },
	{ "36 12", L"rol 0x12,x" },
	{ "3E 34 12", L"rol 0x1234,x" },
	{ "46 12", L"lsr 0x12" },
	{ "4A", L"lsr a" },
	{ "4E 34 12", L"lsr 0x1234" },
	{ "56 12", L"lsr 0x12,x" },
	{ "5E 34 12", L"lsr 0x1234,x" },
	{ "66 12", L"ror 0x12" },
	{ "6A", L"ror a" },
	{ "6E 34 12", L"ror 0x1234" },
	{ "76 12", L"ror 0x12,x" },
	{ "7E 34 12", L"ror 0x1234,x" },
	{ "10 FE", L"bpl 0x1000" },
	{ "30 10", L"bmi 0x1012" },
	{ "50 80", L"bvc 0xf82" },
	{ "70 7F", L"bvs 0x1081" },
	{ "90 00", L"bcc 0x1002" },
	{ "B0 FE", L"bcs 0x1000" },
	{ "D0 02", L"bne 0x1004" },
	{ "F0 F0", L"beq 0xff2" },
	{ "24 12", L"bit 0x12" },
	{ "2C 34 12", L"bit 0x1234" },
	{ "18", L"clc" },
	{ "D8", L"cld" },
	{ "58", L"cli" },
	{ "B8", L"clv" },
	{ "38", L"sec" },
	{ "F8", L"sed" },
	{ "78", L"sei" },
	{ "E0 12", L"cpx #0x12" },
	{ "E4 12", L"cpx 0x12" },
	{ "EC 34 12", L"cpx 0x1234" },
	{ "C0 12", L"cpy #0x12" },
	{ "C4 12", L"cpy 0x12" },
	{ "CC 34 12", L"cpy 0x1234" },
	{ "C6 12", L"dec 0x12" },
	{ "D6 12", L"dec 0x12,x" },
	{ "CE 34 12", L"dec 0x1234" },
	{ "DE 34 12", L"dec 0x1234,x" },
	{ "E6 12", L"inc 0x12" },
	{ "F6 12", L"inc 0x12,x" },
	{ "EE 34 12", L"inc 0x1234" },
	{ "FE 34 12", L"inc 0x1234,x" },
	{ "CA", L"dex" },
	{ "88", L"dey" },
	{ "E8", L"inx" },
	{ "C8", L"iny" },
	{ "4C 34 12", L"jmp 0x1234" },
	{ "6C 34 12", L"jmp (0x1234)" },
	{ "20 34 12", L"jsr 0x1234" },
	{ "A2 12", L"ldx #0x12" },
	{ "A6 12", L"ldx 0x12" },
	{ "B6 12", L"ldx 0x12,y" },
	{ "AE 34 12", L"ldx 0x1234" },
	{ "BE 34 12", L"ldx 0x1234,y" },
	{ "A0 12", L"ldy #0x12" },
	{ "A4 12", L"ldy 0x12" },
	{ "B4 12", L"ldy 0x12,x" },
	{ "AC 34 12", L"ldy 0x1234" },
	{ "BC 34 12", L"ldy 0x1234,x" },
	{ "EA", L"nop" },
	{ "48", L"pha" },
	{ "08", L"php" },
	{ "68", L"pla" },
	{ "28", L"plp" },
	{ "40", L"rti" },
	{ "60", L"rts" },
	{ "86 12", L"stx 0x12" },
	{ "96 12", L"stx 0x12,y" },
	{ "8E 34 12", L"stx 0x1234" },
	{ "84 12", L"sty 0x12" },
	{ "94 12", L"sty 0x12,x" },
	{ "8C 34 12", L"sty 0x1234" },
	{ "AA", L"tax" },
	{ "A8", L"tay" },
	{ "BA", L"tsx" },
	{ "8A", L"txa" },
	{ "9A", L"txs" },
	{ "98", L"tya" },
};

const int32_t cpus::m6502::base_case_count = sizeof ( base_cases ) / sizeof ( base_cases [ 0 ] );

const isa::text_case cpus::m6502::short_cases [ ] = {
	{ "00", L"brk" },
};

const int32_t cpus::m6502::short_case_count = sizeof ( short_cases ) / sizeof ( short_cases [ 0 ] );

const isa::text_case cpus::m6502::cmos_cases [ ] = {
	{ "12 12", L"ora (0x12)" },
	{ "32 12", L"and (0x12)" },
	{ "52 12", L"eor (0x12)" },
	{ "72 12", L"adc (0x12)" },
	{ "92 12", L"sta (0x12)" },
	{ "B2 12", L"lda (0x12)" },
	{ "D2 12", L"cmp (0x12)" },
	{ "F2 12", L"sbc (0x12)" },
	{ "89 12", L"bit #0x12" },
	{ "34 12", L"bit 0x12,x" },
	{ "3C 34 12", L"bit 0x1234,x" },
	{ "80 FE", L"bra 0x1000" },
	{ "1A", L"inc a" },
	{ "3A", L"dec a" },
	{ "7C 34 12", L"jmp (0x1234,x)" },
	{ "DA", L"phx" },
	{ "5A", L"phy" },
	{ "FA", L"plx" },
	{ "7A", L"ply" },
	{ "64 12", L"stz 0x12" },
	{ "74 12", L"stz 0x12,x" },
	{ "9C 34 12", L"stz 0x1234" },
	{ "9E 34 12", L"stz 0x1234,x" },
	{ "14 12", L"trb 0x12" },
	{ "1C 34 12", L"trb 0x1234" },
	{ "04 12", L"tsb 0x12" },
	{ "0C 34 12", L"tsb 0x1234" },
	{ "CB", L"wai" },
	{ "DB", L"stp" },
};

const int32_t cpus::m6502::cmos_case_count = sizeof ( cmos_cases ) / sizeof ( cmos_cases [ 0 ] );

const isa::text_case cpus::m6502::rockwell_cases [ ] = {
	{ "07 12", L"rmb0 0x12" },
	{ "17 12", L"rmb1 0x12" },
	{ "27 12", L"rmb2 0x12" },
	{ "37 12", L"rmb3 0x12" },
	{ "47 12", L"rmb4 0x12" },
	{ "57 12", L"rmb5 0x12" },
	{ "67 12", L"rmb6 0x12" },
	{ "77 12", L"rmb7 0x12" },
	{ "87 12", L"smb0 0x12" },
	{ "97 12", L"smb1 0x12" },
	{ "A7 12", L"smb2 0x12" },
	{ "B7 12", L"smb3 0x12" },
	{ "C7 12", L"smb4 0x12" },
	{ "D7 12", L"smb5 0x12" },
	{ "E7 12", L"smb6 0x12" },
	{ "F7 12", L"smb7 0x12" },
	{ "0F 12 FD", L"bbr0 0x12, 0x1000" },
	{ "1F 12 00", L"bbr1 0x12, 0x1003" },
	{ "2F 12 10", L"bbr2 0x12, 0x1013" },
	{ "3F 12 80", L"bbr3 0x12, 0xf83" },
	{ "4F 12 7F", L"bbr4 0x12, 0x1082" },
	{ "5F 12 01", L"bbr5 0x12, 0x1004" },
	{ "6F 12 02", L"bbr6 0x12, 0x1005" },
	{ "7F 12 FF", L"bbr7 0x12, 0x1002" },
	{ "8F 34 FD", L"bbs0 0x34, 0x1000" },
	{ "9F 34 00", L"bbs1 0x34, 0x1003" },
	{ "AF 34 10", L"bbs2 0x34, 0x1013" },
	{ "BF 34 80", L"bbs3 0x34, 0xf83" },
	{ "CF 34 7F", L"bbs4 0x34, 0x1082" },
	{ "DF 34 01", L"bbs5 0x34, 0x1004" },
	{ "EF 34 02", L"bbs6 0x34, 0x1005" },
	{ "FF 34 FF", L"bbs7 0x34, 0x1002" },
};

const int32_t cpus::m6502::rockwell_case_count = sizeof ( rockwell_cases ) / sizeof ( rockwell_cases [ 0 ] );

const isa::text_case cpus::m6502::native_cases [ ] = {
	{ "00 12", L"brk #0x12" },
	{ "02 12", L"cop #0x12" },
	{ "03 12", L"ora 0x12,s" },
	{ "13 12", L"ora (0x12,s),y" },
	{ "07 12", L"ora [0x12]" },
	{ "17 12", L"ora [0x12],y" },
	{ "0F 56 34 12", L"ora 0x123456" },
	{ "1F 56 34 12", L"ora 0x123456,x" },
	{ "23 12", L"and 0x12,s" },
	{ "33 12", L"and (0x12,s),y" },
	{ "27 12", L"and [0x12]" },
	{ "37 12", L"and [0x12],y" },
	{ "2F 56 34 12", L"and 0x123456" },
	{ "3F 56 34 12", L"and 0x123456,x" },
	{ "43 12", L"eor 0x12,s" },
	{ "53 12", L"eor (0x12,s),y" },
	{ "47 12", L"eor [0x12]" },
	{ "57 12", L"eor [0x12],y" },
	{ "4F 56 34 12", L"eor 0x123456" },
	{ "5F 56 34 12", L"eor 0x123456,x" },
	{ "63 12", L"adc 0x12,s" },
	{ "73 12", L"adc (0x12,s),y" },
	{ "67 12", L"adc [0x12]" },
	{ "77 12", L"adc [0x12],y" },
	{ "6F 56 34 12", L"adc 0x123456" },
	{ "7F 56 34 12", L"adc 0x123456,x" },
	{ "83 12", L"sta 0x12,s" },
	{ "93 12", L"sta (0x12,s),y" },
	{ "87 12", L"sta [0x12]" },
	{ "97 12", L"sta [0x12],y" },
	{ "8F 56 34 12", L"sta 0x123456" },
	{ "9F 56 34 12", L"sta 0x123456,x" },
	{ "A3 12", L"lda 0x12,s" },
	{ "B3 12", L"lda (0x12,s),y" },
	{ "A7 12", L"lda [0x12]" },
	{ "B7 12", L"lda [0x12],y" },
	{ "AF 56 34 12", L"lda 0x123456" },
	{ "BF 56 34 12", L"lda 0x123456,x" },
	{ "C3 12", L"cmp 0x12,s" },
	{ "D3 12", L"cmp (0x12,s),y" },
	{ "C7 12", L"cmp [0x12]" },
	{ "D7 12", L"cmp [0x12],y" },
	{ "CF 56 34 12", L"cmp 0x123456" },
	{ "DF 56 34 12", L"cmp 0x123456,x" },
	{ "E3 12", L"sbc 0x12,s" },
	{ "F3 12", L"sbc (0x12,s),y" },
	{ "E7 12", L"sbc [0x12]" },
	{ "F7 12", L"sbc [0x12],y" },
	{ "EF 56 34 12", L"sbc 0x123456" },
	{ "FF 56 34 12", L"sbc 0x123456,x" },
	{ "0B", L"phd" },
	{ "1B", L"tcs" },
	{ "2B", L"pld" },
	{ "3B", L"tsc" },
	{ "4B", L"phk" },
	{ "5B", L"tcd" },
	{ "6B", L"rtl" },
	{ "7B", L"tdc" },
	{ "8B", L"phb" },
	{ "9B", L"txy" },
	{ "AB", L"plb" },
	{ "BB", L"tyx" },
	{ "EB", L"xba" },
	{ "FB", L"xce" },
	{ "22 56 34 12", L"jsl 0x123456" },
	{ "42 12", L"wdm 0x12" },
	{ "44 01 02", L"mvp 0x2, 0x1" },
	{ "54 01 02", L"mvn 0x2, 0x1" },
	{ "5C 56 34 12", L"jml 0x123456" },
	{ "62 FD FF", L"per 0x1000" },
	{ "82 00 10", L"brl 0x2003" },
	{ "C2 30", L"rep #0x30" },
	{ "E2 30", L"sep #0x30" },
	{ "D4 12", L"pei (0x12)" },
	{ "DC 34 12", L"jml [0x1234]" },
	{ "F4 34 12", L"pea 0x1234" },
	{ "FC 34 12", L"jsr (0x1234,x)" },
};

const int32_t cpus::m6502::native_case_count = sizeof ( native_cases ) / sizeof ( native_cases [ 0 ] );

const isa::text_case cpus::m6502::wide_cases [ ] = {
	{ "09 34 12", L"ora #0x1234" },
	{ "29 34 12", L"and #0x1234" },
	{ "49 34 12", L"eor #0x1234" },
	{ "69 34 12", L"adc #0x1234" },
	{ "89 34 12", L"bit #0x1234" },
	{ "A9 34 12", L"lda #0x1234" },
	{ "C9 34 12", L"cmp #0x1234" },
	{ "E9 34 12", L"sbc #0x1234" },
	{ "A0 34 12", L"ldy #0x1234" },
	{ "A2 34 12", L"ldx #0x1234" },
	{ "C0 34 12", L"cpy #0x1234" },
	{ "E0 34 12", L"cpx #0x1234" },
	{ "C2 30", L"rep #0x30" },
	{ "AD 34 12", L"lda 0x1234" },
};

const int32_t cpus::m6502::wide_case_count = sizeof ( wide_cases ) / sizeof ( wide_cases [ 0 ] );

const isa::text_case cpus::m6502::nmos_invalid [ ] = {
	{ "80 00", nullptr },
	{ "1A", nullptr },
	{ "07 12", nullptr },
	{ "0F 12 00", nullptr },
	{ "89 12", nullptr },
	{ "DB", nullptr },
	{ "02", nullptr },
	{ "FF", nullptr },
	{ "AD 34", nullptr },
};

const int32_t cpus::m6502::nmos_invalid_count = sizeof ( nmos_invalid ) / sizeof ( nmos_invalid [ 0 ] );

const isa::flow_case cpus::m6502::flow_cases [ ] = {
	{ "4C 34 12", isa::flow::JUMP, 0x1234, false },
	{ "6C 34 12", isa::flow::JUMP, 0, false },
	{ "20 34 12", isa::flow::CALL, 0x1234, false },
	{ "60", isa::flow::RETURN, 0, false },
	{ "40", isa::flow::RETURN, 0, false },
	{ "00", isa::flow::STOP, 0, false },
	{ "D0 FE", isa::flow::BRANCH, 0x1000, true },
	{ "EA", isa::flow::NONE, 0, false },
	{ "8D 34 12", isa::flow::NONE, 0, false },
};

const int32_t cpus::m6502::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

const isa::flow_case cpus::m6502::cmos_flows [ ] = {
	{ "80 FE", isa::flow::JUMP, 0x1000, false },
	{ "7C 34 12", isa::flow::JUMP, 0, false },
	{ "0F 12 FD", isa::flow::BRANCH, 0x1000, true },
	{ "DB", isa::flow::STOP, 0, false },
	{ "CB", isa::flow::NONE, 0, false },
};

const int32_t cpus::m6502::cmos_flow_count = sizeof ( cmos_flows ) / sizeof ( cmos_flows [ 0 ] );

const isa::flow_case cpus::m6502::native_flows [ ] = {
	{ "22 56 34 12", isa::flow::CALL, 0x123456, false },
	{ "5C 56 34 12", isa::flow::JUMP, 0x123456, false },
	{ "6B", isa::flow::RETURN, 0, false },
	{ "82 00 10", isa::flow::JUMP, 0x2003, false },
	{ "DC 34 12", isa::flow::JUMP, 0, false },
	{ "FC 34 12", isa::flow::CALL, 0, false },
	{ "00 12", isa::flow::STOP, 0, false },
	{ "62 FD FF", isa::flow::NONE, 0, false },
};

const int32_t cpus::m6502::native_flow_count = sizeof ( native_flows ) / sizeof ( native_flows [ 0 ] );

void cpus::m6502::mode_stream ( isa::test_report& report ) {

	const uint8_t stream [ ] = { 0x18, 0xFB, 0xC2, 0x30, 0xA9, 0x34, 0x12, 0xA2, 0x78, 0x56, 0xE2, 0x20, 0xA9, 0x12, 0xA0, 0x34, 0x12, 0x08, 0xE2, 0x10, 0xA2, 0x05, 0x28, 0xA2, 0x34, 0x12, 0xC2, 0x20, 0x29, 0xFF, 0x00, 0x38, 0xFB, 0xA9, 0x01, 0xA2, 0x02 };
	const wchar_t* const want [ ] = { L"clc", L"xce", L"rep #0x30", L"lda #0x1234", L"ldx #0x5678", L"sep #0x20", L"lda #0x12", L"ldy #0x1234", L"php", L"sep #0x10", L"ldx #0x5", L"plp", L"ldx #0x1234", L"rep #0x20", L"and #0xff", L"sec", L"xce", L"lda #0x1", L"ldx #0x2" };
	int32_t count = static_cast < int32_t > ( sizeof ( want ) / sizeof ( want [ 0 ] ) );
	size_t at = 0;
	uint8_t state = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		const isa::description* chosen = variant ( wide, state );
		isa::instruction ins;
		wchar_t text [ 80 ];

		if ( !isa::decode ( *chosen, stream + at, sizeof ( stream ) - at, 0x8000 + at, ins ) ) {

			isa::report_failure ( report, "65816 stream", L"(bad)", want [ i ] );

			return;

		}

		isa::format_text ( ins, text, 80 );
		state = advance ( *chosen, ins, state );
		at += ins.length;

		if ( base::same_text ( text, want [ i ] ) )
			report.passed++;
		else
			isa::report_failure ( report, "65816 stream", text, want [ i ] );

	}

	if ( at == sizeof ( stream ) )
		report.passed++;
	else
		isa::report_failure ( report, "65816 stream length", L"short", L"whole" );

}

int32_t cpus::m6502::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );

	isa::run_text_cases ( cpu, base_cases, base_case_count, 0x1000, result );
	isa::run_text_cases ( cpu, short_cases, short_case_count, 0x1000, result );
	isa::run_text_cases ( cpu, nmos_invalid, nmos_invalid_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );

	isa::run_text_cases ( cmos, base_cases, base_case_count, 0x1000, result );
	isa::run_text_cases ( cmos, short_cases, short_case_count, 0x1000, result );
	isa::run_text_cases ( cmos, cmos_cases, cmos_case_count, 0x1000, result );
	isa::run_text_cases ( cmos, rockwell_cases, rockwell_case_count, 0x1000, result );
	isa::run_flow_cases ( cmos, flow_cases, flow_case_count, 0x1000, result );
	isa::run_flow_cases ( cmos, cmos_flows, cmos_flow_count, 0x1000, result );

	isa::run_text_cases ( wide, base_cases, base_case_count, 0x1000, result );
	isa::run_text_cases ( wide, cmos_cases, cmos_case_count, 0x1000, result );
	isa::run_text_cases ( wide, native_cases, native_case_count, 0x1000, result );
	isa::run_flow_cases ( wide, native_flows, native_flow_count, 0x1000, result );
	isa::run_text_cases ( native, wide_cases, wide_case_count, 0x1000, result );
	mode_stream ( result );

	isa::case_list nmos_lists [ ] = { { base_cases, base_case_count }, { short_cases, short_case_count } };
	isa::case_list cmos_lists [ ] = { { base_cases, base_case_count }, { short_cases, short_case_count }, { cmos_cases, cmos_case_count }, { rockwell_cases, rockwell_case_count } };
	isa::case_list wide_lists [ ] = { { base_cases, base_case_count }, { cmos_cases, cmos_case_count }, { native_cases, native_case_count } };

	isa::cover_opcodes ( cpu, nmos_lists, 2, "", 151, result );
	isa::cover_opcodes ( cmos, cmos_lists, 4, "", 212, result );
	isa::cover_opcodes ( wide, wide_lists, 3, "", 256, result );

	isa::run_sweep ( cpu, 0x6502, 100000, result );
	isa::run_sweep ( cmos, 0x65C02, 100000, result );
	isa::run_sweep ( wide, 0x65816, 100000, result );
	isa::finish ( result, L"6502" );

	return result.failed;

}
