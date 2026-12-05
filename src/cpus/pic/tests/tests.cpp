#include "cpus/pic/tests/tests.h"
#include "cpus/pic/table/table.h"

const isa::text_case cpus::pic::text_cases [ ] = {
	{ "00 00", L"nop" },
	{ "55 30", L"movlw 0x55" },
	{ "A0 00", L"movwf 0x20" },
	{ "83 00", L"movwf status" },
	{ "A1 07", L"addwf 0x21, f" },
	{ "21 07", L"addwf 0x21, w" },
	{ "83 16", L"bsf status, 5" },
	{ "20 1D", L"btfss 0x20, 2" },
	{ "23 29", L"goto 0x1246" },
	{ "10 20", L"call 0x1020" },
	{ "08 00", L"return" },
	{ "41 34", L"retlw 0x41" },
	{ "FF 33", L"bra 0x1000" },
	{ "22 00", L"movlb 0x2" },
	{ "10 00", L"moviw ++fsr0" },
	{ "17 00", L"moviw fsr1--" },
	{ "05 3F", L"moviw 0x5[fsr0]" },
	{ "F0 01", L"clrf 0x70" },
	{ "A0 0B", L"decfsz 0x20, f" },
	{ "82 07", L"addwf pcl, f" },
	{ "00 C0", nullptr },
};

const int32_t cpus::pic::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::pic::flow_cases [ ] = {
	{ "23 29", isa::flow::JUMP, 0x1246, false },
	{ "10 20", isa::flow::CALL, 0x1020, false },
	{ "20 1D", isa::flow::BRANCH, 0x1004, true },
	{ "08 00", isa::flow::RETURN, 0, false },
	{ "FF 33", isa::flow::JUMP, 0x1000, false },
};

const int32_t cpus::pic::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::pic::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0x5049, 200000, result );
	isa::finish ( result, L"pic16" );

	return result.failed;

}