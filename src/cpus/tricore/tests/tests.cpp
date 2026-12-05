#include "cpus/tricore/tests/tests.h"
#include "cpus/tricore/table/table.h"

const isa::text_case cpus::tricore::text_cases [ ] = {
	{ "00 90", L"ret" },
	{ "0B 43 00 20", L"add %d2, %d3, %d4" },
	{ "6D 00 10 00", L"call 0x1020" },
	{ "1D 00 08 00", L"j 0x1010" },
	{ "4D 40 E0 0F", L"mfcr %d0, $psw" },
};

const int32_t cpus::tricore::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::tricore::flow_cases [ ] = {
	{ "00 90", isa::flow::RETURN, 0, false },
	{ "6D 00 10 00", isa::flow::CALL, 0x1020, false },
	{ "1D 00 08 00", isa::flow::JUMP, 0x1010, false },
};

const int32_t cpus::tricore::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::tricore::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0x5443, 200000, result );
	isa::finish ( result, L"tricore" );

	return result.failed;

}