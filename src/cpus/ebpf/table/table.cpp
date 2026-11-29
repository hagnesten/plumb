#include "cpus/ebpf/table/table.h"
#include "cpus/ebpf/hooks/hooks.h"

const isa::entry cpus::ebpf::entries [ ] = {
	{ "0000000000000001 0000 dddd 00110111 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "sdiv", "%Ad, %si" },
	{ "0000000000000001 ssss dddd 00111111 00000000000000000000000000000000", "sdiv", "%Ad, %As" },
	{ "0000000000000001 0000 dddd 10010111 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "smod", "%Ad, %si" },
	{ "0000000000000001 ssss dddd 10011111 00000000000000000000000000000000", "smod", "%Ad, %As" },
	{ "0000000000000001 0000 dddd 00110100 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "sdiv32", "%Ad, %si" },
	{ "0000000000000001 ssss dddd 00111100 00000000000000000000000000000000", "sdiv32", "%Ad, %As" },
	{ "0000000000000001 0000 dddd 10010100 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "smod32", "%Ad, %si" },
	{ "0000000000000001 ssss dddd 10011100 00000000000000000000000000000000", "smod32", "%Ad, %As" },
	{ "0000000000001000 ssss dddd 10111111 00000000000000000000000000000000", "movsx8", "%Ad, %As" },
	{ "0000000000010000 ssss dddd 10111111 00000000000000000000000000000000", "movsx16", "%Ad, %As" },
	{ "0000000000100000 ssss dddd 10111111 00000000000000000000000000000000", "movsx32", "%Ad, %As" },
	{ "0000000000001000 ssss dddd 10111100 00000000000000000000000000000000", "movsx8_32", "%Ad, %As" },
	{ "0000000000010000 ssss dddd 10111100 00000000000000000000000000000000", "movsx16_32", "%Ad, %As" },
	{ "0000000000000000 0000 dddd 10000111 00000000000000000000000000000000", "neg", "%Ad" },
	{ "0000000000000000 0000 dddd 10000100 00000000000000000000000000000000", "neg32", "%Ad" },
	{ "0000000000000000 0000 dddd 11010100 00000000000000000000000000010000", "le16", "%Ad" },
	{ "0000000000000000 0000 dddd 11010100 00000000000000000000000000100000", "le32", "%Ad" },
	{ "0000000000000000 0000 dddd 11010100 00000000000000000000000001000000", "le64", "%Ad" },
	{ "0000000000000000 0000 dddd 11011100 00000000000000000000000000010000", "be16", "%Ad" },
	{ "0000000000000000 0000 dddd 11011100 00000000000000000000000000100000", "be32", "%Ad" },
	{ "0000000000000000 0000 dddd 11011100 00000000000000000000000001000000", "be64", "%Ad" },
	{ "0000000000000000 0000 dddd 11010111 00000000000000000000000000010000", "bswap16", "%Ad" },
	{ "0000000000000000 0000 dddd 11010111 00000000000000000000000000100000", "bswap32", "%Ad" },
	{ "0000000000000000 0000 dddd 11010111 00000000000000000000000001000000", "bswap64", "%Ad" },
	{ "0000000000000000 0000 dddd nnnn0111 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "%Bn", "%Ad, %si" },
	{ "0000000000000000 ssss dddd nnnn1111 00000000000000000000000000000000", "%Bn", "%Ad, %As" },
	{ "0000000000000000 0000 dddd nnnn0100 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "%Cn", "%Ad, %si" },
	{ "0000000000000000 ssss dddd nnnn1100 00000000000000000000000000000000", "%Cn", "%Ad, %As" },
	{ "oooooooooooooooo 0000 0000 00000101 00000000000000000000000000000000", "ja", "%j8o", isa::flow::JUMP },
	{ "0000000000000000 0000 0000 00000110 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "ja32", "%j8i", isa::flow::JUMP },
	{ "0000000000000000 0000 0000 10000101 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "call", "%ui", isa::flow::CALL },
	{ "0000000000000000 0001 0000 10000101 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "call", "%j8i", isa::flow::CALL },
	{ "0000000000000000 0010 0000 10000101 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "call", "kfunc %ui", isa::flow::CALL },
	{ "0000000000000000 0000 0000 10010101 00000000000000000000000000000000", "exit", "", isa::flow::RETURN },
	{ "oooooooooooooooo 0000 dddd nnnn0101 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "%Dn", "%Ad, %si, %j8o", isa::flow::BRANCH },
	{ "oooooooooooooooo ssss dddd nnnn1101 00000000000000000000000000000000", "%Dn", "%Ad, %As, %j8o", isa::flow::BRANCH },
	{ "oooooooooooooooo 0000 dddd nnnn0110 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "%En", "%Ad, %si, %j8o", isa::flow::BRANCH },
	{ "oooooooooooooooo ssss dddd nnnn1110 00000000000000000000000000000000", "%En", "%Ad, %As, %j8o", isa::flow::BRANCH },
	{ "0000000000000000 0000 dddd 00011000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii 00000000000000000000000000000000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "lddw", "%Ad, %wi" },
	{ "0000000000000000 0001 dddd 00011000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii 00000000000000000000000000000000 00000000000000000000000000000000", "lddw", "%Ad, map %ui" },
	{ "0000000000000000 0010 dddd 00011000 ffffffffffffffffffffffffffffffff 00000000000000000000000000000000 vvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvv", "lddw", "%Ad, map %uf+%xv" },
	{ "0000000000000000 0011 dddd 00011000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii 00000000000000000000000000000000 00000000000000000000000000000000", "lddw", "%Ad, btf %ui" },
	{ "0000000000000000 0100 dddd 00011000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii 00000000000000000000000000000000 00000000000000000000000000000000", "lddw", "%Ad, %kt", isa::flow::NONE, isa::HOOKED },
	{ "0000000000000000 0101 dddd 00011000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii 00000000000000000000000000000000 00000000000000000000000000000000", "lddw", "%Ad, map_index %ui" },
	{ "0000000000000000 0110 dddd 00011000 ffffffffffffffffffffffffffffffff 00000000000000000000000000000000 vvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvv", "lddw", "%Ad, map_index %uf+%xv" },
	{ "0000000000000000 0000 0000 00100000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "ldabsw", "%xi" },
	{ "0000000000000000 0000 0000 00101000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "ldabsh", "%xi" },
	{ "0000000000000000 0000 0000 00110000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "ldabsb", "%xi" },
	{ "0000000000000000 0000 0000 00111000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "ldabsdw", "%xi" },
	{ "0000000000000000 ssss 0000 01000000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "ldindw", "%As, %xi" },
	{ "0000000000000000 ssss 0000 01001000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "ldindh", "%As, %xi" },
	{ "0000000000000000 ssss 0000 01010000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "ldindb", "%As, %xi" },
	{ "0000000000000000 ssss 0000 01011000 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "ldinddw", "%As, %xi" },
	{ "oooooooooooooooo ssss dddd 01100001 00000000000000000000000000000000", "ldxw", "%Ad, [%As%oo]" },
	{ "oooooooooooooooo ssss dddd 01101001 00000000000000000000000000000000", "ldxh", "%Ad, [%As%oo]" },
	{ "oooooooooooooooo ssss dddd 01110001 00000000000000000000000000000000", "ldxb", "%Ad, [%As%oo]" },
	{ "oooooooooooooooo ssss dddd 01111001 00000000000000000000000000000000", "ldxdw", "%Ad, [%As%oo]" },
	{ "oooooooooooooooo ssss dddd 10000001 00000000000000000000000000000000", "ldxsw", "%Ad, [%As%oo]" },
	{ "oooooooooooooooo ssss dddd 10001001 00000000000000000000000000000000", "ldxsh", "%Ad, [%As%oo]" },
	{ "oooooooooooooooo ssss dddd 10010001 00000000000000000000000000000000", "ldxsb", "%Ad, [%As%oo]" },
	{ "oooooooooooooooo 0000 dddd 01100010 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "stw", "[%Ad%oo], %si" },
	{ "oooooooooooooooo 0000 dddd 01101010 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "sth", "[%Ad%oo], %si" },
	{ "oooooooooooooooo 0000 dddd 01110010 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "stb", "[%Ad%oo], %si" },
	{ "oooooooooooooooo 0000 dddd 01111010 iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii", "stdw", "[%Ad%oo], %si" },
	{ "oooooooooooooooo ssss dddd 01100011 00000000000000000000000000000000", "stxw", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 01101011 00000000000000000000000000000000", "stxh", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 01110011 00000000000000000000000000000000", "stxb", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 01111011 00000000000000000000000000000000", "stxdw", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000000000000", "atomic_add32", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000000000001", "atomic_fetch_add32", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000001000000", "atomic_or32", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000001000001", "atomic_fetch_or32", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000001010000", "atomic_and32", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000001010001", "atomic_fetch_and32", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000010100000", "atomic_xor32", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000010100001", "atomic_fetch_xor32", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000011100001", "atomic_xchg32", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000011110001", "atomic_cmpxchg32", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000000000000", "atomic_add64", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000000000001", "atomic_fetch_add64", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000001000000", "atomic_or64", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000001000001", "atomic_fetch_or64", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000001010000", "atomic_and64", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000001010001", "atomic_fetch_and64", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000010100000", "atomic_xor64", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000010100001", "atomic_fetch_xor64", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000011100001", "atomic_xchg64", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000011110001", "atomic_cmpxchg64", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11010011 00000000000000000000000100000000", "load_acquire8", "%Ad, [%As%oo]" },
	{ "oooooooooooooooo ssss dddd 11001011 00000000000000000000000100000000", "load_acquire16", "%Ad, [%As%oo]" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000100000000", "load_acquire32", "%Ad, [%As%oo]" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000100000000", "load_acquire64", "%Ad, [%As%oo]" },
	{ "oooooooooooooooo ssss dddd 11010011 00000000000000000000000100010000", "store_release8", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11001011 00000000000000000000000100010000", "store_release16", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11000011 00000000000000000000000100010000", "store_release32", "[%Ad%oo], %As" },
	{ "oooooooooooooooo ssss dddd 11011011 00000000000000000000000100010000", "store_release64", "[%Ad%oo], %As" },
};

const int32_t cpus::ebpf::entry_count = sizeof ( entries ) / sizeof ( entries [ 0 ] );

const char* const cpus::ebpf::registers [ 11 ] = { "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10" };

const char* const cpus::ebpf::wide_operations [ 16 ] = { "add", "sub", "mul", "div", "or", "and", "lsh", "rsh", nullptr, "mod", "xor", "mov", "arsh", nullptr, nullptr, nullptr };

const char* const cpus::ebpf::narrow_operations [ 16 ] = { "add32", "sub32", "mul32", "div32", "or32", "and32", "lsh32", "rsh32", nullptr, "mod32", "xor32", "mov32", "arsh32", nullptr, nullptr, nullptr };

const char* const cpus::ebpf::wide_jumps [ 16 ] = { nullptr, "jeq", "jgt", "jge", "jset", "jne", "jsgt", "jsge", nullptr, nullptr, "jlt", "jle", "jslt", "jsle", nullptr, nullptr };

const char* const cpus::ebpf::narrow_jumps [ 16 ] = { nullptr, "jeq32", "jgt32", "jge32", "jset32", "jne32", "jsgt32", "jsge32", nullptr, nullptr, "jlt32", "jle32", "jslt32", "jsle32", nullptr, nullptr };

const isa::name_table cpus::ebpf::tables [ ] = {
	{ registers, 11 },
	{ wide_operations, 16 },
	{ narrow_operations, 16 },
	{ wide_jumps, 16 },
	{ narrow_jumps, 16 },
};

isa::compiled cpus::ebpf::cache;

const isa::description cpus::ebpf::cpu = {
	.name = "ebpf",
	.title = "eBPF",
	.entries = entries,
	.count = sizeof ( entries ) / sizeof ( entries [ 0 ] ),
	.tables = tables,
	.table_count = sizeof ( tables ) / sizeof ( tables [ 0 ] ),
	.cache = &cache,
	.hook = function_hook,
	.unit_bits = 32,
	.index_shift = 0,
	.address_bits = 64,
	.align = 8,
};

const isa::description cpus::ebpf::big = {
	.name = "ebpf-be",
	.title = "eBPF",
	.entries = entries,
	.count = sizeof ( entries ) / sizeof ( entries [ 0 ] ),
	.tables = tables,
	.table_count = sizeof ( tables ) / sizeof ( tables [ 0 ] ),
	.cache = &cache,
	.hook = function_hook,
	.unit_bits = 32,
	.index_shift = 0,
	.address_bits = 64,
	.align = 8,
	.normalize = big_normalize,
};

const isa::entry cpus::ebpf::classic_entries [ ] = {
	{ "00000000 00000000 0000000000100000 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ld", "[%xk]" },
	{ "00000000 00000000 0000000000101000 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ldh", "[%xk]" },
	{ "00000000 00000000 0000000000110000 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ldb", "[%xk]" },
	{ "00000000 00000000 0000000001000000 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ld", "[x+%xk]" },
	{ "00000000 00000000 0000000001001000 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ldh", "[x+%xk]" },
	{ "00000000 00000000 0000000001010000 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ldb", "[x+%xk]" },
	{ "00000000 00000000 0000000000000000 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ld", "#%xk" },
	{ "00000000 00000000 0000000010000000 ................................", "ld", "len" },
	{ "00000000 00000000 0000000001100000 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ld", "M[%uk]" },
	{ "00000000 00000000 0000000000000001 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ldx", "#%xk" },
	{ "00000000 00000000 0000000001100001 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ldx", "M[%uk]" },
	{ "00000000 00000000 0000000010000001 ................................", "ldx", "len" },
	{ "00000000 00000000 0000000010110001 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ldxb", "4*([%xk]&0xf)" },
	{ "00000000 00000000 0000000000000010 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "st", "M[%uk]" },
	{ "00000000 00000000 0000000000000011 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "stx", "M[%uk]" },
	{ "00000000 00000000 0000000010000100 ................................", "neg", "" },
	{ "00000000 00000000 00000000nnnn0100 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "%Bn", "#%xk" },
	{ "00000000 00000000 00000000nnnn1100 ................................", "%Bn", "x" },
	{ "00000000 00000000 0000000000000101 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ja", "%j8k", isa::flow::JUMP },
	{ "ffffffff tttttttt 000000000nnn0101 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "%Cn", "#%xk, %ka, %kb", isa::flow::BRANCH, isa::HOOKED },
	{ "ffffffff tttttttt 000000000nnn1101 ................................", "%Cn", "x, %ka, %kb", isa::flow::BRANCH, isa::HOOKED },
	{ "00000000 00000000 0000000000000110 kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk", "ret", "#%xk", isa::flow::RETURN },
	{ "00000000 00000000 0000000000010110 ................................", "ret", "a", isa::flow::RETURN },
	{ "00000000 00000000 0000000000001110 ................................", "ret", "x", isa::flow::RETURN },
	{ "00000000 00000000 0000000000000111 ................................", "tax", "" },
	{ "00000000 00000000 0000000010000111 ................................", "txa", "" },
};

const int32_t cpus::ebpf::classic_entry_count = sizeof ( classic_entries ) / sizeof ( classic_entries [ 0 ] );

const char* const cpus::ebpf::classic_operations [ 16 ] = { "add", "sub", "mul", "div", "or", "and", "lsh", "rsh", nullptr, "mod", "xor", nullptr, nullptr, nullptr, nullptr, nullptr };

const char* const cpus::ebpf::classic_jumps [ 8 ] = { nullptr, "jeq", "jgt", "jge", "jset", nullptr, nullptr, nullptr };

const isa::name_table cpus::ebpf::classic_tables [ ] = {
	{ registers, 11 },
	{ classic_operations, 16 },
	{ classic_jumps, 8 },
};

isa::compiled cpus::ebpf::classic_cache;

const isa::description cpus::ebpf::classic = {
	.name = "cbpf",
	.title = "classic BPF",
	.entries = classic_entries,
	.count = sizeof ( classic_entries ) / sizeof ( classic_entries [ 0 ] ),
	.tables = classic_tables,
	.table_count = sizeof ( classic_tables ) / sizeof ( classic_tables [ 0 ] ),
	.cache = &classic_cache,
	.hook = classic_hook,
	.unit_bits = 32,
	.index_shift = 0,
	.address_bits = 64,
	.align = 8,
};
