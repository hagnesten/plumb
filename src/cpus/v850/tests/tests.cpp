#include "cpus/v850/tests/tests.h"
#include "cpus/v850/table/table.h"

const isa::text_case cpus::v850::text_cases [ ] = {
	{ "00 00", L"nop" },
	{ "06 38", L"mov r6, r7" },
	{ "45 32", L"add 0x5, r6" },
	{ "5C 1A", L"add -0x4, sp" },
	{ "7F 00", L"jmp [lp]" },
	{ "23 37 09 00", L"ld.w 0x8[sp], r6" },
	{ "63 37 0D 00", L"st.w r6, 0xc[sp]" },
	{ "40 56 34 12", L"movhi 0x1234, r0, r10" },
	{ "2A 56 FF FF", L"movea -0x1, r10, r10" },
	{ "82 0D", L"be 0x1010" },
	{ "E5 FD", L"br 0xffc" },
	{ "80 FF 00 01", L"jarl 0x1100, lp" },
	{ "E6 2F 20 00", L"ldsr r6, psw" },
	{ "E0 07 40 01", L"reti" },
	{ "C6 1F 04 00", L"set1 3, 0x4[r6]" },
	{ "04 3D", L"sld.w 0x8[ep], r7" },
};

const int32_t cpus::v850::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::v850::flow_cases [ ] = {
	{ "82 0D", isa::flow::BRANCH, 0x1010, true },
	{ "E5 FD", isa::flow::JUMP, 0xFFC, false },
	{ "80 FF 00 01", isa::flow::CALL, 0x1100, false },
	{ "7F 00", isa::flow::RETURN, 0, false },
	{ "66 00", isa::flow::JUMP, 0, false },
	{ "E0 07 40 01", isa::flow::RETURN, 0, false },
};

const int32_t cpus::v850::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::v850::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0x5638, 200000, result );
	isa::finish ( result, L"v850" );

	return result.failed;

}