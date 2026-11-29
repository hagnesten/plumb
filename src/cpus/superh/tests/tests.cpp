#include "cpus/superh/tests/tests.h"
#include "cpus/superh/table/table.h"

const isa::text_case cpus::superh::text_cases [ ] = {
	{ "09 00", L"nop" },
	{ "0B 00", L"rts" },
	{ "22 4F", L"sts.l pr, @-r15" },
	{ "E6 2F", L"mov.l r14, @-r15" },
	{ "05 E0", L"mov #5, r0" },
	{ "FC 7F", L"add #-4, r15" },
	{ "02 D1", L"mov.l 0x100c, r1" },
	{ "0B 41", L"jsr @r1" },
	{ "FE AF", L"bra 0x1000" },
	{ "FE 8B", L"bf 0x1000" },
	{ "F3 6E", L"mov r15, r14" },
	{ "E1 51", L"mov.l @(0x4,r14), r1" },
	{ "00 F0", L"fadd fr0, fr0" },
};

const int32_t cpus::superh::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::text_case cpus::superh::big_cases [ ] = {
	{ "00 09", L"nop" },
	{ "4F 22", L"sts.l pr, @-r15" },
	{ "D1 02", L"mov.l 0x100c, r1" },
};

const int32_t cpus::superh::big_case_count = sizeof ( big_cases ) / sizeof ( big_cases [ 0 ] );

const isa::text_case cpus::superh::older_invalid [ ] = {
	{ "00 F0", nullptr },
	{ "38 00", nullptr },
	{ "4C 41", nullptr },
};

const int32_t cpus::superh::older_invalid_count = sizeof ( older_invalid ) / sizeof ( older_invalid [ 0 ] );

const isa::flow_case cpus::superh::flow_cases [ ] = {
	{ "0B 00", isa::flow::RETURN, 0, false },
	{ "FE AF", isa::flow::JUMP, 0x1000, false },
	{ "FE BF", isa::flow::CALL, 0x1000, false },
	{ "FE 89", isa::flow::BRANCH, 0x1000, true },
	{ "0B 41", isa::flow::CALL, 0, false },
};

const int32_t cpus::superh::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::superh::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( little, result );
	isa::run_text_cases ( little, text_cases, text_case_count, 0x1000, result );
	isa::run_text_cases ( big, big_cases, big_case_count, 0x1000, result );
	isa::run_text_cases ( older_little, older_invalid, older_invalid_count, 0x1000, result );
	isa::run_flow_cases ( little, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( little, 0x5404, 200000, result );
	isa::run_sweep ( older, 0x5402, 200000, result );
	isa::finish ( result, L"superh" );

	return result.failed;

}
