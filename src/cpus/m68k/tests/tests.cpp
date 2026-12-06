#include "cpus/m68k/tests/tests.h"
#include "cpus/m68k/table/table.h"

const isa::text_case cpus::m68k::base_cases [ ] = {
	{ "4E 75", L"rts" },
	{ "4E 71", L"nop" },
	{ "4E 56 FF F0", L"link.w a6, #-0x10" },
	{ "20 18", L"move.l (a0)+, d0" },
	{ "2F 00", L"move.l d0, -(sp)" },
	{ "41 FA 00 08", L"lea.l (0x100a,pc), a0" },
	{ "48 E7 F0 80", L"movem.l d0-d3/a0, -(sp)" },
	{ "4C DF 01 0F", L"movem.l (sp)+, d0-d3/a0" },
	{ "30 3C FF FF", L"move.w #0xffff, d0" },
	{ "0C 90 12 34 56 78", L"cmpi.l #0x12345678, (a0)" },
	{ "50 81", L"addq.l #8, d1" },
	{ "76 FE", L"moveq.l #-2, d3" },
	{ "E5 88", L"lsl.l #2, d0" },
	{ "61 00 00 62", L"bsr.w 0x1064" },
	{ "4E B9 00 00 12 34", L"jsr (0x1234).l" },
};

const int32_t cpus::m68k::base_case_count = sizeof ( base_cases ) / sizeof ( base_cases [ 0 ] );

const isa::text_case cpus::m68k::wide_cases [ ] = {
	{ "24 30 1C 04", L"move.l (0x4,a0,d1.l*4), d2" },
	{ "E9 D0 11 08", L"bfextu (a0){4:8}, d1" },
	{ "4C 01 24 03", L"mulu.l d1, d3:d2" },
	{ "4E 7A 08 01", L"movec vbr, d0" },
	{ "F2 00 00 80", L"fmove.x fp0, fp1" },
};

const int32_t cpus::m68k::wide_case_count = sizeof ( wide_cases ) / sizeof ( wide_cases [ 0 ] );

const isa::text_case cpus::m68k::coldfire_cases [ ] = {
	{ "4E 75", L"rts" },
	{ "A3 40", L"mov3q.l #1, d0" },
	{ "D2 80", L"add.l d0, d1" },
	{ "D2 40", nullptr },
};

const int32_t cpus::m68k::coldfire_case_count = sizeof ( coldfire_cases ) / sizeof ( coldfire_cases [ 0 ] );

const isa::text_case cpus::m68k::base_invalid [ ] = {
	{ "24 30 1D 04", nullptr },
	{ "E9 D0 11 08", nullptr },
	{ "4E 7A 08 01", nullptr },
};

const int32_t cpus::m68k::base_invalid_count = sizeof ( base_invalid ) / sizeof ( base_invalid [ 0 ] );

const isa::text_case cpus::m68k::llvm_cases [ ] = {
	{ "D2 7A 14 46", L"add.w (0x2448,pc), d1" },
	{ "DB FA 15 19", L"adda.l (0x251b,pc), a5" },
	{ "8C AB 98 37", L"or.l (-0x67c9,a3), d6" },
	{ "24 7A 80 00", L"movea.l (0xffff9002,pc), a2" },
	{ "2A 7B 88 80", L"movea.l (0xf82,pc,a0.l), a5" },
	{ "26 3B 28 81", L"move.l (0xf83,pc,d2.l), d3" },
	{ "61 00 0F 01", L"bsr.w 0x1f03" },
	{ "61 FF 00 0F 00 01", L"bsr.l 0xf1003" },
	{ "41 FB 01 30 00 01 00 04", L"lea.l (0x11006,pc,d0.w), a0" },
	{ "41 FB 09 70 00 01 11 70", L"lea.l (0x12172,pc), a0" },
	{ "0C B9 03 01 18 53 00 01 00 00", L"cmpi.l #0x3011853, (0x10000).l" },
	{ "2A 79 F0 00 00 00", L"movea.l (0xf0000000).l, a5" },
	{ "57 C0", L"seq.b d0" },
	{ "40 8A", nullptr },
	{ "C6 49", nullptr },
	{ "C4 89", nullptr },
	{ "84 48", nullptr },
	{ "80 88", nullptr },
	{ "07 08", nullptr },
};

const int32_t cpus::m68k::llvm_case_count = sizeof ( llvm_cases ) / sizeof ( llvm_cases [ 0 ] );

const isa::text_case cpus::m68k::llvm_base_invalid [ ] = {
	{ "61 FF 00 0F 00 01", nullptr },
	{ "41 FB 01 30 00 01 00 04", nullptr },
	{ "41 FB 09 70 00 01 11 70", nullptr },
	{ "40 8A", nullptr },
	{ "C6 49", nullptr },
	{ "07 08", nullptr },
};

const int32_t cpus::m68k::llvm_base_invalid_count = sizeof ( llvm_base_invalid ) / sizeof ( llvm_base_invalid [ 0 ] );

const isa::flow_case cpus::m68k::flow_cases [ ] = {
	{ "4E 75", isa::flow::RETURN, 0, false },
	{ "60 FE", isa::flow::JUMP, 0x1000, false },
	{ "66 FE", isa::flow::BRANCH, 0x1000, true },
	{ "61 00 00 62", isa::flow::CALL, 0x1064, false },
	{ "4E B9 00 00 12 34", isa::flow::CALL, 0x1234, false },
	{ "4E D0", isa::flow::JUMP, 0, false },
};

const int32_t cpus::m68k::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::m68k::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( m68000, result );
	isa::run_text_cases ( m68000, base_cases, base_case_count, 0x1000, result );
	isa::run_text_cases ( m68040, base_cases, base_case_count, 0x1000, result );
	isa::run_text_cases ( m68030, wide_cases, wide_case_count, 0x1000, result );
	isa::run_text_cases ( m68000, base_invalid, base_invalid_count, 0x1000, result );
	isa::run_text_cases ( m68020, llvm_cases, llvm_case_count, 0x1000, result );
	isa::run_text_cases ( m68040, llvm_cases, llvm_case_count, 0x1000, result );
	isa::run_text_cases ( m68000, llvm_base_invalid, llvm_base_invalid_count, 0x1000, result );
	isa::run_text_cases ( coldfire_c, coldfire_cases, coldfire_case_count, 0x1000, result );
	isa::run_flow_cases ( m68000, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( m68000, 0x68000, 200000, result );
	isa::run_sweep ( m68040, 0x68040, 200000, result );
	isa::run_sweep ( coldfire_c, 0xCF, 200000, result );
	isa::finish ( result, L"m68k" );

	return result.failed;

}