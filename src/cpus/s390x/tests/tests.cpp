#include "cpus/s390x/tests/tests.h"
#include "cpus/s390x/table/table.h"

const isa::text_case cpus::s390x::text_cases [ ] = {
	{ "1A 12", L"ar %r1, %r2" },
	{ "E7 00 00 00 00 50", L"vpopctb %v0, %v0" },
	{ "E7 3E 00 00 08 50", L"vpopctb %v19, %v14" },
	{ "E7 FF 00 00 0C 50", L"vpopctb %v31, %v31" },
	{ "07 4A", L"blr %r10" },
	{ "42 00 0F FF", L"stc %r0, 0xfff" },
	{ "99 00 10 00", L"trace %r0, %r0, 0x0(%r1)" },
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
	{ "EB 70 88 FF 01 E0", L"locfh %r7, 0x18ff(%r8), 0" },
	{ "EB 78 88 FF 01 E0", L"locfhe %r7, 0x18ff(%r8)" },
	{ "B9 E0 00 B3", L"locfhr %r11, %r3, 0" },
	{ "B9 F0 3E 12", L"selrno %r1, %r2, %r3" },
	{ "E7 FF F0 B0 FF 8A", L"vstrczbs %v31, %v31, %v31, %v31, 8" },
	{ "E7 A3 73 E8 24 13", L"vgef %v10, 0x3e8(%v19,%r7), 2" },
	{ "44 00 0F FF", L"ex 0, 0xfff" },
	{ "A7 F5 00 08", L"bras %r15, 0x1010" },
	{ "EC 45 06 07 08 55", L"risbg %r4, %r5, 6, 7, 8" },
	{ "D9 02 10 00 F0 00", L"mvck 0x0(%r0,%r1), 0x0(%r15), %r2" },
	{ "47 00 00 00", L"nop" },
};

const int32_t cpus::s390x::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::s390x::flow_cases [ ] = {
	{ "07 FE", isa::flow::RETURN, 0, false },
	{ "A7 F4 00 08", isa::flow::JUMP, 0x1010, false },
	{ "C0 E5 00 00 00 10", isa::flow::CALL, 0x1020, false },
	{ "A7 F5 00 08", isa::flow::CALL, 0x1010, false },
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