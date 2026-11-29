#include "cpus/sm83/table/table.h"
#include "cpus/z80/hooks/hooks.h"

const isa::entry cpus::sm83::entries [ ] = {
	{ "00000000", "nop", "" },
	{ "00pp0001 nnnnnnnn nnnnnnnn", "ld", "%Bp, %wn" },
	{ "00000010", "ld", "[bc], a" },
	{ "00010010", "ld", "[de], a" },
	{ "00100010", "ld", "[hl+], a" },
	{ "00110010", "ld", "[hl-], a" },
	{ "00001010", "ld", "a, [bc]" },
	{ "00011010", "ld", "a, [de]" },
	{ "00101010", "ld", "a, [hl+]" },
	{ "00111010", "ld", "a, [hl-]" },
	{ "00pp0011", "inc", "%Bp" },
	{ "00pp1011", "dec", "%Bp" },
	{ "00rrr100", "inc", "%Ar" },
	{ "00rrr101", "dec", "%Ar" },
	{ "00rrr110 nnnnnnnn", "ld", "%Ar, %xn" },
	{ "00000111", "rlca", "" },
	{ "00001111", "rrca", "" },
	{ "00010111", "rla", "" },
	{ "00011111", "rra", "" },
	{ "00100111", "daa", "" },
	{ "00101111", "cpl", "" },
	{ "00110111", "scf", "" },
	{ "00111111", "ccf", "" },
	{ "00001000 nnnnnnnn nnnnnnnn", "ld", "[%mn], sp", isa::flow::NONE, isa::WRITES },
	{ "00pp1001", "add", "hl, %Bp" },
	{ "00010000 ........", "stop", "" },
	{ "00011000 dddddddd", "jr", "%jd", isa::flow::JUMP },
	{ "001cc000 dddddddd", "jr", "%Dc, %jd", isa::flow::BRANCH },
	{ "01110110", "halt", "" },
	{ "01dddsss", "ld", "%Ad, %As" },
	{ "10000sss", "add", "a, %As" },
	{ "10001sss", "adc", "a, %As" },
	{ "10010sss", "sub", "a, %As" },
	{ "10011sss", "sbc", "a, %As" },
	{ "10100sss", "and", "a, %As" },
	{ "10101sss", "xor", "a, %As" },
	{ "10110sss", "or", "a, %As" },
	{ "10111sss", "cp", "a, %As" },
	{ "110cc000", "ret", "%Dc", isa::flow::RETURN, isa::CONDITIONAL },
	{ "11100000 nnnnnnnn", "ldh", "[%m^FF00n], a", isa::flow::NONE, isa::WRITES },
	{ "11101000 eeeeeeee", "add", "sp, %se" },
	{ "11110000 nnnnnnnn", "ldh", "a, [%m^FF00n]" },
	{ "11111000 eeeeeeee", "ld", "hl, sp%oe" },
	{ "11pp0001", "pop", "%Cp" },
	{ "11001001", "ret", "", isa::flow::RETURN },
	{ "11011001", "reti", "", isa::flow::RETURN },
	{ "11101001", "jp", "hl", isa::flow::JUMP },
	{ "11111001", "ld", "sp, hl" },
	{ "110cc010 nnnnnnnn nnnnnnnn", "jp", "%Dc, %kn", isa::flow::BRANCH },
	{ "11100010", "ld", "[c], a" },
	{ "11110010", "ld", "a, [c]" },
	{ "11101010 nnnnnnnn nnnnnnnn", "ld", "[%mn], a", isa::flow::NONE, isa::WRITES },
	{ "11111010 nnnnnnnn nnnnnnnn", "ld", "a, [%mn]" },
	{ "11000011 nnnnnnnn nnnnnnnn", "jp", "%kn", isa::flow::JUMP },
	{ "11110011", "di", "" },
	{ "11111011", "ei", "" },
	{ "110cc100 nnnnnnnn nnnnnnnn", "call", "%Dc, %kn", isa::flow::CALL },
	{ "11pp0101", "push", "%Cp" },
	{ "11001101 nnnnnnnn nnnnnnnn", "call", "%kn", isa::flow::CALL },
	{ "11000110 nnnnnnnn", "add", "a, %xn" },
	{ "11001110 nnnnnnnn", "adc", "a, %xn" },
	{ "11010110 nnnnnnnn", "sub", "a, %xn" },
	{ "11011110 nnnnnnnn", "sbc", "a, %xn" },
	{ "11100110 nnnnnnnn", "and", "a, %xn" },
	{ "11101110 nnnnnnnn", "xor", "a, %xn" },
	{ "11110110 nnnnnnnn", "or", "a, %xn" },
	{ "11111110 nnnnnnnn", "cp", "a, %xn" },
	{ "11ttt111", "rst", "%k8t", isa::flow::CALL },
	{ "11001011 00ooorrr", "%Eo", "%Ar" },
	{ "11001011 01bbbrrr", "bit", "%ub, %Ar" },
	{ "11001011 10bbbrrr", "res", "%ub, %Ar" },
	{ "11001011 11bbbrrr", "set", "%ub, %Ar" },
};

const int32_t cpus::sm83::entry_count = sizeof ( entries ) / sizeof ( entries [ 0 ] );

const char* const cpus::sm83::byte_registers [ 8 ] = { "b", "c", "d", "e", "h", "l", "[hl]", "a" };

const char* const cpus::sm83::pair_registers [ 4 ] = { "bc", "de", "hl", "sp" };

const char* const cpus::sm83::stack_registers [ 4 ] = { "bc", "de", "hl", "af" };

const char* const cpus::sm83::conditions [ 4 ] = { "nz", "z", "nc", "c" };

const char* const cpus::sm83::rotations [ 8 ] = { "rlc", "rrc", "rl", "rr", "sla", "sra", "swap", "srl" };

const isa::name_table cpus::sm83::tables [ ] = {
	{ byte_registers, 8 },
	{ pair_registers, 4 },
	{ stack_registers, 4 },
	{ conditions, 4 },
	{ rotations, 8 },
};

isa::compiled cpus::sm83::cache;

const isa::description cpus::sm83::cpu = {
	.name = "sm83",
	.title = "Sharp SM83",
	.entries = entries,
	.count = sizeof ( entries ) / sizeof ( entries [ 0 ] ),
	.tables = tables,
	.table_count = sizeof ( tables ) / sizeof ( tables [ 0 ] ),
	.cache = &cache,
	.address_bits = 16,
	.track = z80::track,
	.opens = z80::opens,
	.clobbered = 0xE01,
};
