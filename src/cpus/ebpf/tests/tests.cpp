#include "cpus/ebpf/tests/tests.h"
#include "cpus/ebpf/table/table.h"
#include "isa/matcher/matcher.h"

const isa::text_case cpus::ebpf::text_cases [ ] = {
	{ "07 01 00 00 05 00 00 00", L"add r1, 0x5" },
	{ "0F 21 00 00 00 00 00 00", L"add r1, r2" },
	{ "17 01 00 00 FF FF FF FF", L"sub r1, -0x1" },
	{ "27 01 00 00 03 00 00 00", L"mul r1, 0x3" },
	{ "3F 21 00 00 00 00 00 00", L"div r1, r2" },
	{ "47 01 00 00 01 00 00 00", L"or r1, 0x1" },
	{ "5F 21 00 00 00 00 00 00", L"and r1, r2" },
	{ "67 01 00 00 20 00 00 00", L"lsh r1, 0x20" },
	{ "7F 21 00 00 00 00 00 00", L"rsh r1, r2" },
	{ "97 01 00 00 07 00 00 00", L"mod r1, 0x7" },
	{ "AF 21 00 00 00 00 00 00", L"xor r1, r2" },
	{ "B7 00 00 00 01 00 00 00", L"mov r0, 0x1" },
	{ "BF A1 00 00 00 00 00 00", L"mov r1, r10" },
	{ "C7 01 00 00 3F 00 00 00", L"arsh r1, 0x3f" },
	{ "04 01 00 00 05 00 00 00", L"add32 r1, 0x5" },
	{ "BC 21 00 00 00 00 00 00", L"mov32 r1, r2" },
	{ "CC 21 00 00 00 00 00 00", L"arsh32 r1, r2" },
	{ "87 01 00 00 00 00 00 00", L"neg r1" },
	{ "84 01 00 00 00 00 00 00", L"neg32 r1" },
	{ "37 01 01 00 03 00 00 00", L"sdiv r1, 0x3" },
	{ "9F 21 01 00 00 00 00 00", L"smod r1, r2" },
	{ "3C 21 01 00 00 00 00 00", L"sdiv32 r1, r2" },
	{ "94 01 01 00 03 00 00 00", L"smod32 r1, 0x3" },
	{ "BF 21 08 00 00 00 00 00", L"movsx8 r1, r2" },
	{ "BF 21 20 00 00 00 00 00", L"movsx32 r1, r2" },
	{ "BC 21 10 00 00 00 00 00", L"movsx16_32 r1, r2" },
	{ "D4 01 00 00 10 00 00 00", L"le16 r1" },
	{ "DC 01 00 00 40 00 00 00", L"be64 r1" },
	{ "D7 01 00 00 20 00 00 00", L"bswap32 r1" },
	{ "05 00 02 00 00 00 00 00", L"ja 0x1018" },
	{ "05 00 FF FF 00 00 00 00", L"ja 0x1000" },
	{ "06 00 00 00 03 00 00 00", L"ja32 0x1020" },
	{ "15 01 03 00 05 00 00 00", L"jeq r1, 0x5, 0x1020" },
	{ "1D 21 01 00 00 00 00 00", L"jeq r1, r2, 0x1010" },
	{ "A5 01 00 00 0A 00 00 00", L"jlt r1, 0xa, 0x1008" },
	{ "6D 21 FE FF 00 00 00 00", L"jsgt r1, r2, 0xff8" },
	{ "45 01 01 00 01 00 00 00", L"jset r1, 0x1, 0x1010" },
	{ "16 01 01 00 05 00 00 00", L"jeq32 r1, 0x5, 0x1010" },
	{ "DE 21 01 00 00 00 00 00", L"jsle32 r1, r2, 0x1010" },
	{ "85 00 00 00 01 00 00 00", L"call 1" },
	{ "85 10 00 00 02 00 00 00", L"call 0x1018" },
	{ "85 20 00 00 07 00 00 00", L"call kfunc 7" },
	{ "95 00 00 00 00 00 00 00", L"exit" },
	{ "18 01 00 00 78 56 34 12 00 00 00 00 00 00 00 00", L"lddw r1, 0x12345678" },
	{ "18 01 00 00 78 56 34 12 00 00 00 00 EF CD AB 89", L"lddw r1, 0x89abcdef12345678" },
	{ "18 11 00 00 05 00 00 00 00 00 00 00 00 00 00 00", L"lddw r1, map 5" },
	{ "18 21 00 00 05 00 00 00 00 00 00 00 10 00 00 00", L"lddw r1, map 5+0x10" },
	{ "18 31 00 00 09 00 00 00 00 00 00 00 00 00 00 00", L"lddw r1, btf 9" },
	{ "18 41 00 00 02 00 00 00 00 00 00 00 00 00 00 00", L"lddw r1, 0x1018" },
	{ "18 51 00 00 01 00 00 00 00 00 00 00 00 00 00 00", L"lddw r1, map_index 1" },
	{ "20 00 00 00 0C 00 00 00", L"ldabsw 0xc" },
	{ "30 00 00 00 17 00 00 00", L"ldabsb 0x17" },
	{ "40 10 00 00 04 00 00 00", L"ldindw r1, 0x4" },
	{ "61 21 04 00 00 00 00 00", L"ldxw r1, [r2+0x4]" },
	{ "69 21 02 00 00 00 00 00", L"ldxh r1, [r2+0x2]" },
	{ "71 21 00 00 00 00 00 00", L"ldxb r1, [r2+0x0]" },
	{ "79 A1 F8 FF 00 00 00 00", L"ldxdw r1, [r10-0x8]" },
	{ "81 21 00 00 00 00 00 00", L"ldxsw r1, [r2+0x0]" },
	{ "91 21 00 00 00 00 00 00", L"ldxsb r1, [r2+0x0]" },
	{ "62 0A F8 FF 05 00 00 00", L"stw [r10-0x8], 0x5" },
	{ "72 0A FF FF FF 00 00 00", L"stb [r10-0x1], 0xff" },
	{ "7B 1A F8 FF 00 00 00 00", L"stxdw [r10-0x8], r1" },
	{ "63 1A FC FF 00 00 00 00", L"stxw [r10-0x4], r1" },
	{ "C3 21 00 00 00 00 00 00", L"atomic_add32 [r1+0x0], r2" },
	{ "DB 21 08 00 01 00 00 00", L"atomic_fetch_add64 [r1+0x8], r2" },
	{ "DB 21 00 00 E1 00 00 00", L"atomic_xchg64 [r1+0x0], r2" },
	{ "C3 21 00 00 F1 00 00 00", L"atomic_cmpxchg32 [r1+0x0], r2" },
	{ "DB 21 00 00 A0 00 00 00", L"atomic_xor64 [r1+0x0], r2" },
	{ "C3 21 00 00 51 00 00 00", L"atomic_fetch_and32 [r1+0x0], r2" },
	{ "D3 21 00 00 00 01 00 00", L"load_acquire8 r1, [r2+0x0]" },
	{ "DB 21 00 00 10 01 00 00", L"store_release64 [r1+0x0], r2" },
	{ "07 B1 00 00 05 00 00 00", nullptr },
	{ "B7 0B 00 00 01 00 00 00", nullptr },
	{ "E7 01 00 00 00 00 00 00", nullptr },
	{ "18 01 00 00 01 00 00 00", nullptr },
	{ "DB 21 00 00 02 00 00 00", nullptr },
	{ "07 01 00 00", nullptr },
};

const int32_t cpus::ebpf::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::ebpf::flow_cases [ ] = {
	{ "05 00 02 00 00 00 00 00", isa::flow::JUMP, 0x1018, false },
	{ "06 00 00 00 03 00 00 00", isa::flow::JUMP, 0x1020, false },
	{ "95 00 00 00 00 00 00 00", isa::flow::RETURN, 0, false },
	{ "15 01 03 00 05 00 00 00", isa::flow::BRANCH, 0x1020, true },
	{ "85 00 00 00 01 00 00 00", isa::flow::CALL, 0, false },
	{ "85 10 00 00 02 00 00 00", isa::flow::CALL, 0x1018, false },
	{ "B7 00 00 00 01 00 00 00", isa::flow::NONE, 0, false },
};

const int32_t cpus::ebpf::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

const isa::text_case cpus::ebpf::classic_cases [ ] = {
	{ "20 00 00 00 0C 00 00 00", L"ld [0xc]" },
	{ "28 00 00 00 0C 00 00 00", L"ldh [0xc]" },
	{ "30 00 00 00 17 00 00 00", L"ldb [0x17]" },
	{ "40 00 00 00 0E 00 00 00", L"ld [x+0xe]" },
	{ "48 00 00 00 0E 00 00 00", L"ldh [x+0xe]" },
	{ "50 00 00 00 0E 00 00 00", L"ldb [x+0xe]" },
	{ "00 00 00 00 05 00 00 00", L"ld #0x5" },
	{ "80 00 00 00 00 00 00 00", L"ld len" },
	{ "60 00 00 00 03 00 00 00", L"ld M[3]" },
	{ "01 00 00 00 05 00 00 00", L"ldx #0x5" },
	{ "61 00 00 00 04 00 00 00", L"ldx M[4]" },
	{ "81 00 00 00 00 00 00 00", L"ldx len" },
	{ "B1 00 00 00 0E 00 00 00", L"ldxb 4*([0xe]&0xf)" },
	{ "02 00 00 00 01 00 00 00", L"st M[1]" },
	{ "03 00 00 00 02 00 00 00", L"stx M[2]" },
	{ "04 00 00 00 01 00 00 00", L"add #0x1" },
	{ "0C 00 00 00 00 00 00 00", L"add x" },
	{ "54 00 00 00 FF 00 00 00", L"and #0xff" },
	{ "74 00 00 00 02 00 00 00", L"rsh #0x2" },
	{ "AC 00 00 00 00 00 00 00", L"xor x" },
	{ "84 00 00 00 00 00 00 00", L"neg" },
	{ "05 00 00 00 02 00 00 00", L"ja 0x1018" },
	{ "15 00 00 01 00 08 00 00", L"jeq #0x800, 0x1008, 0x1010" },
	{ "15 00 02 03 06 00 00 00", L"jeq #0x6, 0x1018, 0x1020" },
	{ "1D 00 01 00 00 00 00 00", L"jeq x, 0x1010, 0x1008" },
	{ "25 00 01 00 10 00 00 00", L"jgt #0x10, 0x1010, 0x1008" },
	{ "35 00 01 00 10 00 00 00", L"jge #0x10, 0x1010, 0x1008" },
	{ "45 00 00 01 FF 1F 00 00", L"jset #0x1fff, 0x1008, 0x1010" },
	{ "06 00 00 00 FF FF 00 00", L"ret #0xffff" },
	{ "16 00 00 00 00 00 00 00", L"ret a" },
	{ "0E 00 00 00 00 00 00 00", L"ret x" },
	{ "07 00 00 00 00 00 00 00", L"tax" },
	{ "87 00 00 00 00 00 00 00", L"txa" },
	{ "55 00 00 00 00 00 00 00", nullptr },
	{ "20 00 01 00 0C 00 00 00", nullptr },
};

const int32_t cpus::ebpf::classic_case_count = sizeof ( classic_cases ) / sizeof ( classic_cases [ 0 ] );

const isa::flow_case cpus::ebpf::classic_flows [ ] = {
	{ "05 00 00 00 02 00 00 00", isa::flow::JUMP, 0x1018, false },
	{ "15 00 00 01 00 08 00 00", isa::flow::BRANCH, 0x1010, true },
	{ "15 00 02 03 06 00 00 00", isa::flow::BRANCH, 0x1018, true },
	{ "06 00 00 00 FF FF 00 00", isa::flow::RETURN, 0, false },
	{ "16 00 00 00 00 00 00 00", isa::flow::RETURN, 0, false },
	{ "07 00 00 00 00 00 00 00", isa::flow::NONE, 0, false },
};

const int32_t cpus::ebpf::classic_flow_count = sizeof ( classic_flows ) / sizeof ( classic_flows [ 0 ] );

const isa::text_case cpus::ebpf::big_cases [ ] = {
	{ "07 10 00 00 00 00 00 05", L"add r1, 0x5" },
	{ "0F 12 00 00 00 00 00 00", L"add r1, r2" },
	{ "61 12 00 04 00 00 00 00", L"ldxw r1, [r2+0x4]" },
	{ "79 1A FF F8 00 00 00 00", L"ldxdw r1, [r10-0x8]" },
	{ "15 10 00 03 00 00 00 05", L"jeq r1, 0x5, 0x1020" },
	{ "05 00 00 02 00 00 00 00", L"ja 0x1018" },
	{ "85 01 00 00 00 00 00 02", L"call 0x1018" },
	{ "18 10 00 00 12 34 56 78 00 00 00 00 89 AB CD EF", L"lddw r1, 0x89abcdef12345678" },
	{ "DC 10 00 00 00 00 00 40", L"be64 r1" },
	{ "95 00 00 00 00 00 00 00", L"exit" },
};

const int32_t cpus::ebpf::big_case_count = sizeof ( big_cases ) / sizeof ( big_cases [ 0 ] );

void cpus::ebpf::fork_cases ( isa::test_report& report ) {

	const char* const hex [ ] = { "15 00 02 03 06 00 00 00", "15 00 00 01 00 08 00 00", "15 00 02 00 06 00 00 00" };
	const bool forks [ ] = { true, false, false };
	const uint64_t targets [ ] = { 0x1018, 0x1010, 0x1018 };
	const uint64_t others [ ] = { 0x1020, 0, 0 };

	for ( int32_t i = 0; i < 3; i++ ) {

		uint8_t bytes [ 16 ];
		int32_t size = isa::parse_bytes ( hex [ i ], bytes, 16 );
		isa::instruction ins;
		bool ok = isa::decode ( classic, bytes, static_cast < size_t > ( size ), 0x1000, ins );

		if ( ok && ins.forked == forks [ i ] && ins.target == targets [ i ] && ( !forks [ i ] || ins.fallback == others [ i ] ) )
			report.passed++;
		else
			isa::report_failure ( report, hex [ i ], L"fork mismatch", L"both targets" );

	}

}

int32_t cpus::ebpf::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::check_table ( classic, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_text_cases ( classic, classic_cases, classic_case_count, 0x1000, result );
	isa::run_flow_cases ( classic, classic_flows, classic_flow_count, 0x1000, result );
	isa::run_text_cases ( big, big_cases, big_case_count, 0x1000, result );
	fork_cases ( result );
	isa::run_sweep ( cpu, 0xEBF, 200000, result );
	isa::run_sweep ( classic, 0xCBF, 200000, result );
	isa::finish ( result, L"bpf" );

	return result.failed;

}
