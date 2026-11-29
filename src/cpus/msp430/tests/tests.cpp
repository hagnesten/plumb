#include "cpus/msp430/tests/tests.h"
#include "cpus/msp430/table/table.h"

const isa::text_case cpus::msp430::text_cases [ ] = {
	{ "06 45", L"mov r5, r6" },
	{ "46 45", L"mov.b r5, r6" },
	{ "3F 40 34 12", L"mov #0x1234, r15" },
	{ "14 53", L"add #1, r4" },
	{ "0F 93", L"cmp #0, r15" },
	{ "25 D3", L"bis #2, r5" },
	{ "22 C2", L"bic #4, sr" },
	{ "32 D2", L"bis #8, sr" },
	{ "35 E3", L"xor #-1, r5" },
	{ "16 45 04 00", L"mov 0x4(r5), r6" },
	{ "16 45 FE FF", L"mov -0x2(r5), r6" },
	{ "16 40 FE 00", L"mov 0x1100, r6" },
	{ "16 42 00 02", L"mov &0x200, r6" },
	{ "26 45", L"mov @r5, r6" },
	{ "36 45", L"mov @r5+, r6" },
	{ "86 45 06 00", L"mov r5, 0x6(r6)" },
	{ "82 45 00 02", L"mov r5, &0x200" },
	{ "80 45 FE 00", L"mov r5, 0x1100" },
	{ "92 44 02 00 10 02", L"mov 0x2(r4), &0x210" },
	{ "B2 40 80 5A 20 01", L"mov #0x5a80, &0x120" },
	{ "30 41", L"ret" },
	{ "03 43", L"nop" },
	{ "30 40 00 C0", L"br #0xc000" },
	{ "00 4F", L"br r15" },
	{ "3A 41", L"pop r10" },
	{ "06 55", L"add r5, r6" },
	{ "06 65", L"addc r5, r6" },
	{ "06 75", L"subc r5, r6" },
	{ "06 85", L"sub r5, r6" },
	{ "06 95", L"cmp r5, r6" },
	{ "06 A5", L"dadd r5, r6" },
	{ "06 B5", L"bit r5, r6" },
	{ "06 C5", L"bic r5, r6" },
	{ "06 D5", L"bis r5, r6" },
	{ "06 E5", L"xor r5, r6" },
	{ "06 F5", L"and r5, r6" },
	{ "75 F0 FF 00", L"and.b #0xff, r5" },
	{ "05 10", L"rrc r5" },
	{ "45 10", L"rrc.b r5" },
	{ "85 10", L"swpb r5" },
	{ "05 11", L"rra r5" },
	{ "45 11", L"rra.b r5" },
	{ "85 11", L"sxt r5" },
	{ "0A 12", L"push r10" },
	{ "4A 12", L"push.b r10" },
	{ "30 12 34 12", L"push #0x1234" },
	{ "12 12 00 02", L"push &0x200" },
	{ "B0 12 00 C0", L"call #0xc000" },
	{ "8F 12", L"call r15" },
	{ "9F 12 04 00", L"call 0x4(r15)" },
	{ "00 13", L"reti" },
	{ "C5 10", nullptr },
	{ "CF 12", nullptr },
	{ "FF 23", L"jne 0x1000" },
	{ "01 24", L"jeq 0x1004" },
	{ "00 28", L"jnc 0x1002" },
	{ "00 2C", L"jc 0x1002" },
	{ "00 30", L"jn 0x1002" },
	{ "00 34", L"jge 0x1002" },
	{ "00 38", L"jl 0x1002" },
	{ "00 3C", L"jmp 0x1002" },
	{ "00 3E", L"jmp 0xc02" },
	{ "06 05", L"mova @r5, r6" },
	{ "16 05", L"mova @r5+, r6" },
	{ "26 01 45 23", L"mova &0x12345, r6" },
	{ "36 05 04 00", L"mova 0x4(r5), r6" },
	{ "61 05 45 23", L"mova r5, &0x12345" },
	{ "76 05 08 00", L"mova r5, 0x8(r6)" },
	{ "86 01 45 23", L"mova #0x12345, r6" },
	{ "96 01 45 23", L"cmpa #0x12345, r6" },
	{ "A6 01 45 23", L"adda #0x12345, r6" },
	{ "B6 01 45 23", L"suba #0x12345, r6" },
	{ "C6 05", L"mova r5, r6" },
	{ "D6 05", L"cmpa r5, r6" },
	{ "E6 05", L"adda r5, r6" },
	{ "F6 05", L"suba r5, r6" },
	{ "45 00", L"rrcm.a #1, r5" },
	{ "55 0E", L"rlam.w #4, r5" },
	{ "45 05", L"rram.a #2, r5" },
	{ "55 0B", L"rrum.w #3, r5" },
	{ "10 01", L"reta" },
	{ "80 00 00 44", L"mova #0x4400, pc" },
	{ "45 13", L"calla r5" },
	{ "55 13 04 00", L"calla 0x4(r5)" },
	{ "65 13", L"calla @r5" },
	{ "75 13", L"calla @r5+" },
	{ "81 13 45 23", L"calla &0x12345" },
	{ "90 13 FE 00", L"calla 0x1100" },
	{ "B1 13 45 23", L"calla #0x12345" },
	{ "1A 15", L"pushm.w #2, r10" },
	{ "2B 14", L"pushm.a #3, r11" },
	{ "19 17", L"popm.w #2, r10" },
	{ "29 16", L"popm.a #3, r11" },
	{ "40 18 06 45", L"movx.w r5, r6" },
	{ "00 18 46 45", L"movx.a r5, r6" },
	{ "40 18 46 45", L"movx.b r5, r6" },
	{ "00 18 06 45", nullptr },
	{ "80 18 76 40 45 23", L"movx.a #0x12345, r6" },
	{ "C0 18 16 42 45 23", L"movx.w &0x12345, r6" },
	{ "00 18 45 12", L"pushx.a r5" },
	{ "40 19 05 10", L"rrux.w r5" },
	{ "40 18 05 11", L"rrax.w r5" },
	{ "40 18 00 3C", nullptr },
	{ "3F 40", nullptr },
};

const int32_t cpus::msp430::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const isa::flow_case cpus::msp430::flow_cases [ ] = {
	{ "30 40 00 C0", isa::flow::JUMP, 0xC000, false },
	{ "00 4F", isa::flow::JUMP, 0, false },
	{ "00 55", isa::flow::JUMP, 0, false },
	{ "30 41", isa::flow::RETURN, 0, false },
	{ "B0 12 00 C0", isa::flow::CALL, 0xC000, false },
	{ "8F 12", isa::flow::CALL, 0, false },
	{ "00 13", isa::flow::RETURN, 0, false },
	{ "FF 23", isa::flow::BRANCH, 0x1000, true },
	{ "00 3C", isa::flow::JUMP, 0x1002, false },
	{ "80 00 00 44", isa::flow::JUMP, 0x4400, false },
	{ "10 01", isa::flow::RETURN, 0, false },
	{ "B1 13 45 23", isa::flow::CALL, 0x12345, false },
	{ "45 13", isa::flow::CALL, 0, false },
	{ "06 45", isa::flow::NONE, 0, false },
	{ "95 00 06 00", isa::flow::NONE, 0, false },
};

const int32_t cpus::msp430::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

int32_t cpus::msp430::self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	isa::check_table ( cpu, result );
	isa::run_text_cases ( cpu, text_cases, text_case_count, 0x1000, result );
	isa::run_flow_cases ( cpu, flow_cases, flow_case_count, 0x1000, result );
	isa::run_sweep ( cpu, 0x430, 200000, result );
	isa::finish ( result, L"msp430" );

	return result.failed;

}
