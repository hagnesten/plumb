#include "cpus/s390x/tests/tests.h"
#include "cpus/s390x/table/table.h"

const isa::text_case cpus::s390x::text_cases [ ] = {
	{ "1A 12", L"ar %r1, %r2" },
	{ "5A 01 FF FF", L"a %r0, 0xfff(%r1,%r15)" },
	{ "5A 00 10 00", L"a %r0, 0x0(%r1)" },
	{ "E3 10 F0 A0 00 04", L"lg %r1, 0xa0(%r15)" },
	{ "EB 6F F0 30 00 24", L"stmg %r6, %r15, 0x30(%r15)" },
	{ "D2 07 10 00 20 00", L"mvc 0x0(8,%r1), 0x0(%r2)" },
	{ "07 FE", L"br %r14" },
	{ "A7 F4 00 08", L"j 0x1010" },
	{ "C0 E5 00 00 00 10", L"brasl %r14, 0x1020" },
	{ "C0 10 FF FF FF FF", L"larl %r1, 0xffe" },
	{ "0A 05", L"svc 5" },
	{ "E3 10 FF F8 FF 04", L"lg %r1, -0x8(%r15)" },
	{ "EB CF F1 00 00 04", L"lmg %r12, %r15, 0x100(%r15)" },
};

const int32_t cpus::s390x::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::s390x::flow_cases [ ] = {
	{ "07 FE", isa::flow::RETURN, 0, false },
	{ "A7 F4 00 08", isa::flow::JUMP, 0x1010, false },
	{ "C0 E5 00 00 00 10", isa::flow::CALL, 0x1020, false },
};

const int32_t cpus::s390x::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::s390x::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0x5339, 200000, result );
	isa::finish ( result, L"s390x" );

	return result.failed;

}