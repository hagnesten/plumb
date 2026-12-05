#include "cpus/m32r/tests/tests.h"
#include "cpus/m32r/table/table.h"

const isa::text_case cpus::m32r::text_cases [ ] = {
	{ "01 A2", L"add r1, r2" },
	{ "10 81", L"mv r0, r1" },
	{ "41 FF", L"addi r1, #-0x1" },
	{ "60 05", L"ldi r0, #0x5" },
	{ "21 C2", L"ld r1, @r2" },
	{ "21 7F", L"st r1, @-sp" },
	{ "21 EF", L"ld r1, @sp+" },
	{ "1F CE", L"jmp lr" },
	{ "1E C2", L"jl r2" },
	{ "70 00", L"nop" },
	{ "7F 02", L"bra 0x1008" },
	{ "FE 00 00 40", L"bl 0x1100" },
	{ "B1 02 00 08", L"beq r1, r2, 0x1020" },
	{ "D0 C0 12 34", L"seth r0, #0x1234" },
	{ "80 E0 56 78", L"or3 r0, r0, #0x5678" },
	{ "E1 12 34 56", L"ld24 r1, #0x123456" },
	{ "A1 CF 00 08", L"ld r1, @(0x8, sp)" },
	{ "51 42", L"slli r1, #2" },
	{ "10 F0", L"trap #0x0" },
};

const int32_t cpus::m32r::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::m32r::flow_cases [ ] = {
	{ "7F 02", isa::flow::JUMP, 0x1008, false },
	{ "FE 00 00 40", isa::flow::CALL, 0x1100, false },
	{ "B1 02 00 08", isa::flow::BRANCH, 0x1020, true },
	{ "1F CE", isa::flow::RETURN, 0, false },
	{ "1E C2", isa::flow::CALL, 0, false },
};

const int32_t cpus::m32r::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::m32r::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0x4D33, 200000, result );
	isa::finish ( result, L"m32r" );

	return result.failed;

}