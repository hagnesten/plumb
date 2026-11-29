#include "cpus/loongarch/tests/tests.h"
#include "cpus/loongarch/table/table.h"

const isa::text_case cpus::loongarch::text_cases [ ] = {
	{ "00 00 40 03", L"nop" },
	{ "63 C0 FF 02", L"addi.d $sp, $sp, -0x10" },
	{ "20 00 00 4C", L"ret" },
	{ "85 00 15 00", L"move $a1, $a0" },
	{ "A4 14 15 00", L"or $a0, $a1, $a1" },
	{ "61 20 C0 29", L"st.d $ra, $sp, 0x8" },
};

const int32_t cpus::loongarch::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::loongarch::flow_cases [ ] = {
	{ "20 00 00 4C", isa::flow::RETURN, 0, false },
	{ "00 04 00 54", isa::flow::CALL, 0x1004, false },
	{ "00 04 00 50", isa::flow::JUMP, 0x1004, false },
};

const int32_t cpus::loongarch::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::loongarch::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0x1A64, 200000, result );
	isa::finish ( result, L"loongarch" );

	return result.failed;

}
