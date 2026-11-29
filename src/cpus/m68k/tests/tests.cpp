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
	isa::run_text_cases ( coldfire_c, coldfire_cases, coldfire_case_count, 0x1000, result );
	isa::run_flow_cases ( m68000, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( m68000, 0x68000, 200000, result );
	isa::run_sweep ( m68040, 0x68040, 200000, result );
	isa::run_sweep ( coldfire_c, 0xCF, 200000, result );
	isa::finish ( result, L"m68k" );

	return result.failed;

}
