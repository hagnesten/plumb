#include "cpus/xtensa/tests/tests.h"
#include "cpus/xtensa/table/table.h"

const isa::text_case cpus::xtensa::text_cases [ ] = {
	{ "36 41 00", L"entry a1, 32" },
	{ "1D F0", L"retw.n" },
	{ "0D F0", L"ret.n" },
	{ "80 00 00", L"ret" },
	{ "90 00 00", L"retw" },
	{ "3D F0", L"nop.n" },
	{ "20 23 20", L"or a2, a3, a2" },
	{ "0C 02", L"movi.n a2, 0" },
	{ "27 B4 08", L"bgeu a4, a2, 0x100c" },
	{ "27 11 FC", L"beq a1, a2, 0x1000" },
};

const int32_t cpus::xtensa::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::xtensa::flow_cases [ ] = {
	{ "1D F0", isa::flow::RETURN, 0, false },
	{ "90 00 00", isa::flow::RETURN, 0, false },
	{ "27 11 FC", isa::flow::BRANCH, 0x1000, true },
};

const int32_t cpus::xtensa::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::xtensa::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0xE5B2, 200000, result );
	isa::finish ( result, L"xtensa" );

	return result.failed;

}