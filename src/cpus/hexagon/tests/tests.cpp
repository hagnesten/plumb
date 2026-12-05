#include "cpus/hexagon/tests/tests.h"
#include "cpus/hexagon/table/table.h"

const isa::text_case cpus::hexagon::text_cases [ ] = {
	{ "F1 C3 15 B0", L"r17 = add(r21,#31)" },
	{ "11 DF 15 F3", L"r17 = add(r21,r31)" },
	{ "11 DF 55 F6", L"r17 = add(r21,r31):sat" },
	{ "11 D5 9F F1", L"r17 = and(r21,~r31)" },
	{ "00 C0 9F 52", L"jumpr r31" },
	{ "22 C0 00 5A", L"call 0x1044" },
	{ "02 C0 9D A0", L"allocframe(#16)" },
	{ "02 C0 9C A0", L"allocframe(r28,#16):raw" },
	{ "1E C0 1E 96", L"dealloc_return" },
	{ "1F C0 9D A0", L"allocframe(#248)" },
	{ "C6 3F A0 59", L"p0 = cmp.eq(r18,#0); if (p0.new) jumpr:nt r31" },
	{ "01 28 00 20", L"r0 = add(r0,#0); r1 = #0" },
};

const int32_t cpus::hexagon::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::hexagon::flow_cases [ ] = {
	{ "22 C0 00 5A", isa::flow::CALL, 0x1044, false },
	{ "00 C0 9F 52", isa::flow::RETURN, 0, false },
	{ "1E C0 1E 96", isa::flow::RETURN, 0, false },
	{ "C6 3F A0 59", isa::flow::RETURN, 0, true },
};

const int32_t cpus::hexagon::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::hexagon::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0x4858, 200000, result );
	isa::finish ( result, L"hexagon" );

	return result.failed;

}