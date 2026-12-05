#include "cpus/v850/table/table.h"
#include "cpus/v850/hooks/hooks.h"

const isa::entry cpus::v850::entries [ ] = {
	{ "00000 000000 00000", "nop", "" },
	{ "rrrrr 000000 sssss", "mov", "%As, %Ar" },
	{ "rrrrr 000001 sssss", "not", "%As, %Ar" },
	{ "00000 000011 11111", "jmp", "[lp]", isa::flow::RETURN },
	{ "00000 000011 sssss", "jmp", "[%As]", isa::flow::JUMP },
	{ "rrrrr 000010 sssss", "divh", "%As, %Ar" },
	{ "rrrrr 000100 sssss", "satsubr", "%As, %Ar" },
	{ "rrrrr 000101 sssss", "satsub", "%As, %Ar" },
	{ "rrrrr 000110 sssss", "satadd", "%As, %Ar" },
	{ "rrrrr 000111 sssss", "mulh", "%As, %Ar" },
	{ "rrrrr 001000 sssss", "or", "%As, %Ar" },
	{ "rrrrr 001001 sssss", "xor", "%As, %Ar" },
	{ "rrrrr 001010 sssss", "and", "%As, %Ar" },
	{ "rrrrr 001011 sssss", "tst", "%As, %Ar" },
	{ "rrrrr 001100 sssss", "subr", "%As, %Ar" },
	{ "rrrrr 001101 sssss", "sub", "%As, %Ar" },
	{ "rrrrr 001110 sssss", "add", "%As, %Ar" },
	{ "rrrrr 001111 sssss", "cmp", "%As, %Ar" },
	{ "rrrrr 010000 iiiii", "mov", "%si, %Ar" },
	{ "rrrrr 010001 iiiii", "satadd", "%si, %Ar" },
	{ "rrrrr 010010 iiiii", "add", "%si, %Ar" },
	{ "rrrrr 010011 iiiii", "cmp", "%si, %Ar" },
	{ "rrrrr 010100 iiiii", "shr", "%ui, %Ar" },
	{ "rrrrr 010101 iiiii", "sar", "%ui, %Ar" },
	{ "rrrrr 010110 iiiii", "shl", "%ui, %Ar" },
	{ "rrrrr 010111 iiiii", "mulh", "%si, %Ar" },
	{ "rrrrr 0110 ddddddd", "sld.b", "%xd[ep], %Ar" },
	{ "rrrrr 0111 ddddddd", "sst.b", "%Ar, %xd[ep]", isa::flow::NONE, isa::WRITES },
	{ "rrrrr 1000 ddddddd", "sld.h", "%x2d[ep], %Ar" },
	{ "rrrrr 1001 ddddddd", "sst.h", "%Ar, %x2d[ep]", isa::flow::NONE, isa::WRITES },
	{ "rrrrr 1010 dddddd0", "sld.w", "%x4d[ep], %Ar" },
	{ "rrrrr 1010 dddddd1", "sst.w", "%Ar, %x4d[ep]", isa::flow::NONE, isa::WRITES },
	{ "ddddd 1011 ddd 0101", "br", "%kt", isa::flow::JUMP, isa::HOOKED },
	{ "ddddd 1011 ddd cccc", "b%Cc", "%kt", isa::flow::BRANCH, isa::HOOKED },
	{ "rrrrr 110000 sssss iiiiiiiiiiiiiiii", "addi", "%si, %As, %Ar" },
	{ "rrrrr 110001 sssss iiiiiiiiiiiiiiii", "movea", "%si, %As, %Ar" },
	{ "rrrrr 110010 sssss iiiiiiiiiiiiiiii", "movhi", "%xi, %As, %Ar" },
	{ "rrrrr 110011 sssss iiiiiiiiiiiiiiii", "satsubi", "%si, %As, %Ar" },
	{ "rrrrr 110100 sssss iiiiiiiiiiiiiiii", "ori", "%xi, %As, %Ar" },
	{ "rrrrr 110101 sssss iiiiiiiiiiiiiiii", "xori", "%xi, %As, %Ar" },
	{ "rrrrr 110110 sssss iiiiiiiiiiiiiiii", "andi", "%xi, %As, %Ar" },
	{ "rrrrr 110111 sssss iiiiiiiiiiiiiiii", "mulhi", "%si, %As, %Ar" },
	{ "rrrrr 111000 sssss dddddddddddddddd", "ld.b", "%sd[%As], %Ar" },
	{ "rrrrr 111001 sssss ddddddddddddddd0", "ld.h", "%s2d[%As], %Ar" },
	{ "rrrrr 111001 sssss ddddddddddddddd1", "ld.w", "%s2d[%As], %Ar" },
	{ "rrrrr 111010 sssss dddddddddddddddd", "st.b", "%Ar, %sd[%As]", isa::flow::NONE, isa::WRITES },
	{ "rrrrr 111011 sssss ddddddddddddddd0", "st.h", "%Ar, %s2d[%As]", isa::flow::NONE, isa::WRITES },
	{ "rrrrr 111011 sssss ddddddddddddddd1", "st.w", "%Ar, %s2d[%As]", isa::flow::NONE, isa::WRITES },
	{ "00000 11110 dddddd ddddddddddddddd0", "jr", "%kt", isa::flow::JUMP, isa::HOOKED },
	{ "rrrrr 11110 dddddd ddddddddddddddd0", "jarl", "%kt, %Ar", isa::flow::CALL, isa::HOOKED },
	{ "oo bbb 111110 sssss dddddddddddddddd", "%Do", "%ub, %sd[%As]", isa::flow::NONE, isa::WRITES },
	{ "rrrrr 111111 0cccc 0000000000000000", "setf", "%Ec, %Ar" },
	{ "yyyyy 111111 sssss 0000000000100000", "ldsr", "%As, %By" },
	{ "rrrrr 111111 yyyyy 0000000001000000", "stsr", "%By, %Ar" },
	{ "rrrrr 111111 sssss 0000000010000000", "shr", "%As, %Ar" },
	{ "rrrrr 111111 sssss 0000000010100000", "sar", "%As, %Ar" },
	{ "rrrrr 111111 sssss 0000000011000000", "shl", "%As, %Ar" },
	{ "00000 111111 vvvvv 0000000100000000", "trap", "%xv", isa::flow::STOP },
	{ "00000 111111 00000 0000000100100000", "halt", "", isa::flow::STOP },
	{ "00000 111111 00000 0000000101000000", "reti", "", isa::flow::RETURN },
	{ "00000 111111 00000 0000000101100000", "di", "" },
	{ "10000 111111 00000 0000000101100000", "ei", "" },
};

const int32_t cpus::v850::entry_count = sizeof ( entries ) / sizeof ( entries [ 0 ] );

const char* const cpus::v850::registers [ 32 ] = { "r0", "r1", "r2", "sp", "gp", "tp", "r6", "r7", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15", "r16", "r17", "r18", "r19", "r20", "r21", "r22", "r23", "r24", "r25", "r26", "r27", "r28", "r29", "ep", "lp" };

const char* const cpus::v850::conditions [ 16 ] = { "v", "l", "e", "nh", "n", "r", "lt", "le", "nv", "nl", "ne", "h", "p", "sa", "ge", "gt" };

const char* const cpus::v850::system_registers [ 32 ] = { "eipc", "eipsw", "fepc", "fepsw", "ecr", "psw", "sr6", "sr7", "sr8", "sr9", "sr10", "sr11", "sr12", "sr13", "sr14", "sr15", "ctpc", "ctpsw", "dbpc", "dbpsw", "ctbp", "sr21", "sr22", "sr23", "sr24", "sr25", "sr26", "sr27", "sr28", "sr29", "sr30", "sr31" };

const char* const cpus::v850::bit_operations [ 4 ] = { "set1", "not1", "clr1", "tst1" };

const char* const cpus::v850::flag_conditions [ 16 ] = { "v", "l", "z", "nh", "n", "t", "lt", "le", "nv", "nl", "nz", "h", "p", "sa", "ge", "gt" };

const isa::name_table cpus::v850::tables [ ] = {
	{ registers, 32 },
	{ system_registers, 32 },
	{ conditions, 16 },
	{ bit_operations, 4 },
	{ flag_conditions, 16 },
};

isa::compiled cpus::v850::cache;

const isa::description cpus::v850::cpu = {
	.name = "v850",
	.title = "V850",
	.entries = entries,
	.count = sizeof ( entries ) / sizeof ( entries [ 0 ] ),
	.tables = tables,
	.table_count = sizeof ( tables ) / sizeof ( tables [ 0 ] ),
	.cache = &cache,
	.hook = hook,
	.unit_bits = 16,
	.index_shift = 5,
	.address_bits = 32,
	.align = 2,
	.big = false,
	.high_first = true,
	.track = track,
	.opens = opens,
	.clobbered = 0x8000FFFE,
};