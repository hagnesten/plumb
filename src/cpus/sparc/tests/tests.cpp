#include "cpus/sparc/tests/tests.h"
#include "cpus/sparc/table/table.h"

const isa::text_case cpus::sparc::text_cases [ ] = {
	{ "01 00 00 00", L"nop" },
	{ "9D E3 BF A0", L"save %sp, -0x60, %sp" },
	{ "81 C7 E0 08", L"ret" },
	{ "81 C3 E0 08", L"retl" },
	{ "81 E8 00 00", L"restore" },
	{ "40 00 00 04", L"call 0x1010" },
	{ "10 80 00 04", L"ba 0x1010" },
	{ "30 80 00 04", L"ba,a 0x1010" },
	{ "12 80 00 04", L"bne 0x1010" },
	{ "03 04 8D 15", L"sethi %hi(0x12345400), %g1" },
	{ "21 00 00 0A", L"sethi %hi(0x2800), %l0" },
	{ "82 10 63 78", L"or %g1, 0x378, %g1" },
	{ "90 10 00 09", L"mov %o1, %o0" },
	{ "90 10 20 05", L"mov 0x5, %o0" },
	{ "80 A2 00 09", L"cmp %o0, %o1" },
	{ "D0 07 BF FC", L"ld [%fp-0x4], %o0" },
	{ "D0 27 BF FC", L"st %o0, [%fp-0x4]" },
	{ "91 2A 20 02", L"sll %o0, 0x2, %o0" },
	{ "81 C0 40 00", L"jmp %g1" },
	{ "9F C0 40 00", L"call %g1" },
	{ "83 40 00 00", L"rd %y, %g1" },
	{ "81 A0 00 21", L"fmovs %f1, %f0" },
	{ "C1 07 BF F8", L"ld [%fp-0x8], %f0" },
};

const int32_t cpus::sparc::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::text_case cpus::sparc::narrow_cases [ ] = {
	{ "D5 86 20 20", L"ld [%i0+0x20], %c10" },
	{ "D5 BE 00 16", L"std %c10, [%i0+%l6]" },
	{ "C1 AE 00 16", L"st %csr, [%i0+%l6]" },
	{ "C1 B0 60 00", L"std %cq, [%g1]" },
	{ "91 D0 00 1D", L"ta %i5" },
	{ "B1 48 00 00", L"rd %psr, %i0" },
	{ "81 CF E0 08", L"rett %i7+0x8" },
};

const int32_t cpus::sparc::narrow_case_count = sizeof ( narrow_cases ) / sizeof ( narrow_cases [ 0 ] );

const isa::text_case cpus::sparc::wide_cases [ ] = {
	{ "93 2A 30 20", L"sllx %o0, 0x20, %o1" },
	{ "D0 5A 20 08", L"ldx [%o0+0x8], %o0" },
	{ "02 C2 00 04", L"brz,pn %o0, 0x1010" },
	{ "10 68 00 04", L"ba,pt %xcc, 0x1010" },
	{ "81 CF E0 08", L"return %i7+0x8" },
	{ "91 D0 20 6D", L"ta %icc, 0x6d" },
	{ "91 D0 30 6D", L"ta %xcc, 0x6d" },
};

const int32_t cpus::sparc::wide_case_count = sizeof ( wide_cases ) / sizeof ( wide_cases [ 0 ] );

const isa::flow_case cpus::sparc::flow_cases [ ] = {
	{ "40 00 00 04", isa::flow::CALL, 0x1010, false },
	{ "10 80 00 04", isa::flow::JUMP, 0x1010, false },
	{ "12 80 00 04", isa::flow::BRANCH, 0x1010, true },
	{ "81 C7 E0 08", isa::flow::RETURN, 0, false },
	{ "9F C0 40 00", isa::flow::CALL, 0, false },
};

const int32_t cpus::sparc::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::sparc::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_text_cases ( cpu, narrow_cases, narrow_case_count, 0x1000, result );
	isa::run_text_cases ( wide, text_cases, text_case_count, 0x1000, result );
	isa::run_text_cases ( wide, wide_cases, wide_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0x5A4C, 200000, result );
	isa::run_sweep ( wide, 0x5A49, 200000, result );
	isa::finish ( result, L"sparc" );

	return result.failed;

}