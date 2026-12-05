#include "cpus/arc/tests/tests.h"
#include "cpus/arc/table/table.h"

const isa::text_case cpus::arc::text_cases [ ] = {
	{ "00 20 00 00", L"add %r0, %r0, %r0" },
	{ "00 20 04 00", L"add %r4, %r0, %r0" },
	{ "00 20 04 80", L"add.f %r4, %r0, %r0" },
	{ "00 20 C2 00", L"add %r2, %r0, %r3" },
	{ "E0 7F", L"j_s.d [%blink]" },
	{ "E0 7E", L"j_s [%blink]" },
	{ "20 78", L"j_s.d [%r0]" },
	{ "E0 78", L"nop_s" },
};

const int32_t cpus::arc::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

int32_t cpus::arc::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0x4152, 200000, result );
	isa::finish ( result, L"arc" );

	return result.failed;

}