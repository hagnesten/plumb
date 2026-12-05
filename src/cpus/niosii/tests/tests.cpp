#include "cpus/niosii/tests/tests.h"
#include "cpus/niosii/table/table.h"

const isa::text_case cpus::niosii::text_cases [ ] = {
	{ "3A 88 05 19", L"add r2, r3, r4" },
	{ "3A 88 01 00", L"nop" },
	{ "3A 88 05 18", L"mov r2, r3" },
	{ "04 FF BF 18", L"addi r2, r3, -0x4" },
	{ "44 01 80 00", L"movi r2, 0x5" },
	{ "17 02 80 D8", L"ldw r2, 0x8(sp)" },
	{ "15 03 C0 DF", L"stw ra, 0xc(sp)" },
	{ "3A 28 00 F8", L"ret" },
	{ "00 10 01 00", L"call 0x1100" },
	{ "06 03 00 00", L"br 0x1010" },
	{ "26 07 C0 10", L"beq r2, r3, 0x1020" },
	{ "3A 91 04 18", L"slli r2, r3, 0x4" },
	{ "34 8D 84 18", L"orhi r2, r3, 0x1234" },
	{ "3A 30 05 00", L"rdctl r2, status" },
	{ "3A E8 3E 10", L"callr r2" },
	{ "3A 68 00 18", L"jmp r3" },
	{ "3A 68 3B 00", L"trap 0x0" },
};

const int32_t cpus::niosii::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::niosii::flow_cases [ ] = {
	{ "00 10 01 00", isa::flow::CALL, 0x1100, false },
	{ "06 03 00 00", isa::flow::JUMP, 0x1010, false },
	{ "26 07 C0 10", isa::flow::BRANCH, 0x1020, true },
	{ "3A 28 00 F8", isa::flow::RETURN, 0, false },
	{ "3A E8 3E 10", isa::flow::CALL, 0, false },
};

const int32_t cpus::niosii::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::niosii::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0x4E49, 200000, result );
	isa::finish ( result, L"nios2" );

	return result.failed;

}