#include "cpus/msp430/table/table.h"
#include "cpus/msp430/hooks/hooks.h"

const isa::entry cpus::msp430::entries [ ] = {
	{ "0001001100000000", "reti", "", isa::flow::RETURN },
	{ "000100110100rrrr", "calla", "%Ar", isa::flow::CALL },
	{ "000100110101rrrr xxxxxxxxxxxxxxxx", "calla", "%sx(%Ar)", isa::flow::CALL },
	{ "000100110110rrrr", "calla", "@%Ar", isa::flow::CALL },
	{ "000100110111rrrr", "calla", "@%Ar+", isa::flow::CALL },
	{ "000100111000aaaa aaaaaaaaaaaaaaaa", "calla", "&%ma", isa::flow::CALL },
	{ "000100111001xxxx xxxxxxxxxxxxxxxx", "calla", "%mt", isa::flow::CALL, isa::HOOKED },
	{ "000100111011iiii iiiiiiiiiiiiiiii", "calla", "#%ki", isa::flow::CALL },
	{ "0001010wnnnndddd", "pushm%Fw", "#%Gn, %Ad" },
	{ "0001011wnnnndddd", "popm%Fw", "#%Gn, %Ar", isa::flow::NONE, isa::HOOKED },
	{ "000100ooo.......", "%Do", "", isa::flow::NONE, isa::HOOKED },
	{ "00011...........", "x", "", isa::flow::NONE, isa::HOOKED },
	{ "001111oooooooooo", "jmp", "%j2o", isa::flow::JUMP },
	{ "001cccoooooooooo", "%Cc", "%j2o", isa::flow::BRANCH },
	{ "0000ssss0000dddd", "mova", "@%As, %Ad", isa::flow::NONE, isa::HOOKED },
	{ "0000ssss0001dddd", "mova", "@%As+, %Ad", isa::flow::NONE, isa::HOOKED },
	{ "0000aaaa0010dddd aaaaaaaaaaaaaaaa", "mova", "&%ma, %Ad", isa::flow::NONE, isa::HOOKED },
	{ "0000ssss0011dddd xxxxxxxxxxxxxxxx", "mova", "%sx(%As), %Ad", isa::flow::NONE, isa::HOOKED },
	{ "0000ssss0110aaaa aaaaaaaaaaaaaaaa", "mova", "%As, &%ma", isa::flow::NONE, isa::WRITES },
	{ "0000ssss0111dddd xxxxxxxxxxxxxxxx", "mova", "%As, %sx(%Ad)" },
	{ "0000iiii1000dddd iiiiiiiiiiiiiiii", "mova", "#%wi, %Ad", isa::flow::NONE, isa::HOOKED },
	{ "0000iiii1001dddd iiiiiiiiiiiiiiii", "cmpa", "#%wi, %Ad" },
	{ "0000iiii1010dddd iiiiiiiiiiiiiiii", "adda", "#%wi, %Ad", isa::flow::NONE, isa::HOOKED },
	{ "0000iiii1011dddd iiiiiiiiiiiiiiii", "suba", "#%wi, %Ad", isa::flow::NONE, isa::HOOKED },
	{ "0000ssss1100dddd", "mova", "%As, %Ad", isa::flow::NONE, isa::HOOKED },
	{ "0000ssss1101dddd", "cmpa", "%As, %Ad" },
	{ "0000ssss1110dddd", "adda", "%As, %Ad", isa::flow::NONE, isa::HOOKED },
	{ "0000ssss1111dddd", "suba", "%As, %Ad", isa::flow::NONE, isa::HOOKED },
	{ "0000nnoo010wdddd", "%Eo%Fw", "#%Gn, %Ad" },
	{ "oooossss....dddd", "%Bo", "", isa::flow::NONE, isa::HOOKED },
};

const int32_t cpus::msp430::entry_count = sizeof ( entries ) / sizeof ( entries [ 0 ] );

const char* const cpus::msp430::registers [ 16 ] = { "pc", "sp", "sr", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15" };

const char* const cpus::msp430::double_names [ 16 ] = { nullptr, nullptr, nullptr, nullptr, "mov", "add", "addc", "subc", "sub", "cmp", "dadd", "bit", "bic", "bis", "xor", "and" };

const char* const cpus::msp430::jump_names [ 8 ] = { "jne", "jeq", "jnc", "jc", "jn", "jge", "jl", "jmp" };

const char* const cpus::msp430::single_names [ 8 ] = { "rrc", "swpb", "rra", "sxt", "push", "call", nullptr, nullptr };

const char* const cpus::msp430::rotate_names [ 4 ] = { "rrcm", "rram", "rlam", "rrum" };

const char* const cpus::msp430::address_sizes [ 2 ] = { ".a", ".w" };

const char* const cpus::msp430::counts [ 16 ] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16" };

const isa::name_table cpus::msp430::tables [ ] = {
	{ registers, 16 },
	{ double_names, 16 },
	{ jump_names, 8 },
	{ single_names, 8 },
	{ rotate_names, 4 },
	{ address_sizes, 2 },
	{ counts, 16 },
};

isa::compiled cpus::msp430::cache;

const isa::description cpus::msp430::cpu = {
	.name = "msp430",
	.title = "MSP430",
	.entries = entries,
	.count = sizeof ( entries ) / sizeof ( entries [ 0 ] ),
	.tables = tables,
	.table_count = sizeof ( tables ) / sizeof ( tables [ 0 ] ),
	.cache = &cache,
	.hook = hook,
	.unit_bits = 16,
	.index_shift = 8,
	.address_bits = 20,
	.align = 2,
	.high_first = true,
	.track = track,
	.opens = opens,
	.clobbered = 0xF800,
};
