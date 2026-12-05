#include "cpus/arc/table/table.h"
#include "cpus/arc/hooks/hooks.h"

const isa::entry cpus::arc::entries [ ] = {
	{ "00100 000 00 100000 0 000 011111 000000", "j", "[%%blink]", isa::flow::RETURN },
	{ "00100 000 00 100000 0 000 cccccc 000000", "j", "[%Ac]", isa::flow::JUMP },
	{ "00100 000 00 100001 0 000 cccccc 000000", "j.d", "[%Ac]", isa::flow::JUMP, isa::DELAY_ONE },
	{ "00100 000 00 100010 0 000 cccccc 000000", "jl", "[%Ac]", isa::flow::CALL },
	{ "00100 000 00 100011 0 000 cccccc 000000", "jl.d", "[%Ac]", isa::flow::CALL, isa::DELAY_ONE },
	{ "00100 bbb 00 001010 f eee 111110 ...... kkkkkkkkkkkkkkkk kkkkkkkkkkkkkkkk", "mov%Cf", "%h0b, %uk" },
	{ "00100 bbb mm 110 zz l 0 eee 111110 aaaaaa kkkkkkkkkkkkkkkk kkkkkkkkkkkkkkkk", "ld%Gz%Ll%Mm", "%Aa, [%h0b, %uk]" },
	{ "00100 bbb mm 110 zz l 0 eee cccccc aaaaaa", "ld%Gz%Ll%Mm", "%Aa, [%h0b, %Ac]" },
	{ "00100 bbb 00 001010 f eee cccccc ......", "mov%Cf", "%h0b, %Ac" },
	{ "00100 bbb 01 001010 f eee uuuuuu ......", "mov%Cf", "%h0b, %uu" },
	{ "00100 bbb 10 001010 f eee kkkkkk jjjjjj", "mov%Cf", "%h0b, %h2k" },
	{ "00100 bbb 00 001011 1 eee cccccc ......", "tst", "%h0b, %Ac" },
	{ "00100 bbb 01 001011 1 eee uuuuuu ......", "tst", "%h0b, %uu" },
	{ "00100 bbb 00 001100 1 eee cccccc ......", "cmp", "%h0b, %Ac" },
	{ "00100 bbb 01 001100 1 eee uuuuuu ......", "cmp", "%h0b, %uu" },
	{ "00100 bbb 10 001100 1 eee kkkkkk jjjjjj", "cmp", "%h0b, %h2k" },
	{ "00100 bbb 00 001101 1 eee cccccc ......", "rcmp", "%h0b, %Ac" },
	{ "00100 bbb 00 010001 1 eee cccccc ......", "btst", "%h0b, %Ac" },
	{ "00100 bbb 01 010001 1 eee uuuuuu ......", "btst", "%h0b, %uu" },
	{ "00100 bbb 11 001010 f eee cccccc 0 qqqqq", "mov.%Hq%Cf", "%h0b, %Ac" },
	{ "00100 bbb 11 001010 f eee uuuuuu 1 qqqqq", "mov.%Hq%Cf", "%h0b, %uu" },
	{ "00100 bbb 11 iiiiii f eee cccccc 0 qqqqq", "%Bi.%Hq%Cf", "%h0b, %h0b, %Ac" },
	{ "00100 bbb 11 iiiiii f eee uuuuuu 1 qqqqq", "%Bi.%Hq%Cf", "%h0b, %h0b, %uu" },
	{ "00100 bbb 00 iiiiii f eee 111110 aaaaaa kkkkkkkkkkkkkkkk kkkkkkkkkkkkkkkk", "%Bi%Cf", "%Aa, %h0b, %uk" },
	{ "00100 bbb 00 iiiiii f eee cccccc aaaaaa", "%Bi%Cf", "%Aa, %h0b, %Ac" },
	{ "00101 bbb 00 iiiiii f eee cccccc aaaaaa", "%Ji%Cf", "%Aa, %h0b, %Ac" },
	{ "00101 bbb 01 iiiiii f eee uuuuuu aaaaaa", "%Ji%Cf", "%Aa, %h0b, %uu" },
	{ "00101 bbb 10 iiiiii f eee kkkkkk jjjjjj", "%Ji%Cf", "%h0b, %h0b, %h2k" },
	{ "00101 bbb 11 iiiiii f eee cccccc 0 qqqqq", "%Ji.%Hq%Cf", "%h0b, %h0b, %Ac" },
	{ "00101 bbb 11 iiiiii f eee uuuuuu 1 qqqqq", "%Ji.%Hq%Cf", "%h0b, %h0b, %uu" },
	{ "00100 bbb 01 iiiiii f eee uuuuuu aaaaaa", "%Bi%Cf", "%Aa, %h0b, %uu" },
	{ "00100 bbb 10 iiiiii f eee kkkkkk jjjjjj", "%Bi%Cf", "%h0b, %h0b, %h2k" },
	{ "00010 bbb ssssssss s eee 0 00 zz 0 aaaaaa", "ld%Gz", "%Aa, [%h0b, %h3s]" },
	{ "00010 bbb ssssssss s eee 0 00 zz 1 aaaaaa", "ld%Gz.x", "%Aa, [%h0b, %h3s]" },
	{ "00011 bbb ssssssss s eee cccccc 0 00 zz 0", "st%Gz", "%Ac, [%h0b, %h3s]", isa::flow::NONE, isa::WRITES },
	{ "00000 tttttttttt 0 tttttttttt 0 00000", "b", "%kw", isa::flow::JUMP, isa::HOOKED },
	{ "00000 tttttttttt 0 tttttttttt 0 qqqqq", "b%Hq", "%kw", isa::flow::BRANCH, isa::HOOKED },
	{ "00000 tttttttttt 1 tttttttttt 0 0 tttt", "b", "%kw", isa::flow::JUMP, isa::HOOKED },
	{ "00001 ttttttttt 00 tttttttttt 0 00000", "bl", "%kw", isa::flow::CALL, isa::HOOKED },
	{ "00001 ttttttttt 10 tttttttttt 0 0 tttt", "bl", "%kw", isa::flow::CALL, isa::HOOKED },
	{ "00001 bbb ttttttt 1 t eee cccccc 0 0 oooo", "br%Io", "%h0b, %Ac, %kw", isa::flow::BRANCH, isa::HOOKED },
	{ "00001 bbb ttttttt 1 t eee uuuuuu 0 1 oooo", "br%Io", "%h0b, %uu, %kw", isa::flow::BRANCH, isa::HOOKED },
	{ "11110 11 ccc tttttt", "b%Kc_s", "%kw", isa::flow::BRANCH, isa::HOOKED },
	{ "01111 000 111 00000", "nop_s", "" },
	{ "01111 110 111 00000", "j_s", "[%%blink]", isa::flow::RETURN },
	{ "01111 111 111 00000", "j_s.d", "[%%blink]", isa::flow::RETURN, isa::DELAY_ONE },
	{ "01111 100 111 00000", "jeq_s", "[%%blink]", isa::flow::RETURN, isa::CONDITIONAL },
	{ "01111 101 111 00000", "jne_s", "[%%blink]", isa::flow::RETURN, isa::CONDITIONAL },
	{ "01111 ccc 000 00000", "j_s", "[%Dc]", isa::flow::JUMP },
	{ "01111 ccc 001 00000", "j_s.d", "[%Dc]", isa::flow::JUMP, isa::DELAY_ONE },
	{ "01111 ccc 010 00000", "jl_s", "[%Dc]", isa::flow::CALL },
	{ "01111 ccc 011 00000", "jl_s.d", "[%Dc]", isa::flow::CALL, isa::DELAY_ONE },
	{ "01100 bbb ccc 00 aaa", "ld_s", "%Da, [%Db, %Dc]" },
	{ "01100 bbb ccc 01 aaa", "ldb_s", "%Da, [%Db, %Dc]" },
	{ "01100 bbb ccc 10 aaa", "ldh_s", "%Da, [%Db, %Dc]" },
	{ "01100 bbb ccc 11 aaa", "add_s", "%Da, %Db, %Dc" },
	{ "01101 bbb ccc 00 uuu", "add_s", "%Dc, %Db, %uu" },
	{ "01101 bbb ccc 01 uuu", "sub_s", "%Dc, %Db, %uu" },
	{ "01101 bbb ccc 10 uuu", "asl_s", "%Dc, %Db, %uu" },
	{ "01101 bbb ccc 11 uuu", "asr_s", "%Dc, %Db, %uu" },
	{ "01110 bbb hhh 00 hhh", "add_s", "%Db, %Db, %h4h" },
	{ "01110 bbb hhh 01 hhh", "mov_s", "%Db, %h4h" },
	{ "01110 bbb hhh 10 hhh", "cmp_s", "%Db, %h4h" },
	{ "01110 bbb hhh 11 hhh", "mov_s", "%h4h, %Db" },
	{ "01111 bbb ccc 00010", "sub_s", "%Db, %Db, %Dc" },
	{ "01111 bbb ccc 00100", "and_s", "%Db, %Db, %Dc" },
	{ "01111 bbb ccc 00101", "or_s", "%Db, %Db, %Dc" },
	{ "01111 bbb ccc 00110", "bic_s", "%Db, %Db, %Dc" },
	{ "01111 bbb ccc 00111", "xor_s", "%Db, %Db, %Dc" },
	{ "01111 bbb ccc 01011", "tst_s", "%Db, %Dc" },
	{ "01111 bbb ccc 01100", "mul64_s", "%Db, %Dc" },
	{ "01111 bbb ccc 01101", "sexb_s", "%Db, %Dc" },
	{ "01111 bbb ccc 01110", "sexh_s", "%Db, %Dc" },
	{ "01111 bbb ccc 01111", "extb_s", "%Db, %Dc" },
	{ "01111 bbb ccc 10000", "exth_s", "%Db, %Dc" },
	{ "01111 bbb ccc 10001", "abs_s", "%Db, %Dc" },
	{ "01111 bbb ccc 10010", "not_s", "%Db, %Dc" },
	{ "01111 bbb ccc 10011", "neg_s", "%Db, %Dc" },
	{ "01111 bbb ccc 10100", "add1_s", "%Db, %Db, %Dc" },
	{ "01111 bbb ccc 10101", "add2_s", "%Db, %Db, %Dc" },
	{ "01111 bbb ccc 10110", "add3_s", "%Db, %Db, %Dc" },
	{ "01111 bbb ccc 11000", "asl_s", "%Db, %Db, %Dc" },
	{ "01111 bbb ccc 11001", "lsr_s", "%Db, %Db, %Dc" },
	{ "01111 bbb ccc 11010", "asr_s", "%Db, %Db, %Dc" },
	{ "01111 bbb ccc 11011", "asl_s", "%Db, %Dc" },
	{ "01111 bbb ccc 11100", "asr_s", "%Db, %Dc" },
	{ "01111 bbb ccc 11101", "lsr_s", "%Db, %Dc" },
	{ "01111 uuuuuu 11110", "trap_s", "%uu", isa::flow::STOP },
	{ "01111 uuuuuu 11111", "brk_s", "", isa::flow::STOP },
	{ "10000 bbb ccc uuuuu", "ld_s", "%Dc, [%Db, %u4u]" },
	{ "10001 bbb ccc uuuuu", "ldb_s", "%Dc, [%Db, %uu]" },
	{ "10010 bbb ccc uuuuu", "ldh_s", "%Dc, [%Db, %u2u]" },
	{ "10011 bbb ccc uuuuu", "ldh_s.x", "%Dc, [%Db, %u2u]" },
	{ "10100 bbb ccc uuuuu", "st_s", "%Dc, [%Db, %u4u]", isa::flow::NONE, isa::WRITES },
	{ "10101 bbb ccc uuuuu", "stb_s", "%Dc, [%Db, %uu]", isa::flow::NONE, isa::WRITES },
	{ "10110 bbb ccc uuuuu", "sth_s", "%Dc, [%Db, %u2u]", isa::flow::NONE, isa::WRITES },
	{ "10111 bbb 000 uuuuu", "asl_s", "%Db, %Db, %uu" },
	{ "10111 bbb 001 uuuuu", "lsr_s", "%Db, %Db, %uu" },
	{ "10111 bbb 010 uuuuu", "asr_s", "%Db, %Db, %uu" },
	{ "10111 bbb 011 uuuuu", "sub_s", "%Db, %Db, %uu" },
	{ "10111 bbb 100 uuuuu", "bset_s", "%Db, %Db, %uu" },
	{ "10111 bbb 101 uuuuu", "bclr_s", "%Db, %Db, %uu" },
	{ "10111 bbb 110 uuuuu", "bmsk_s", "%Db, %Db, %uu" },
	{ "10111 bbb 111 uuuuu", "btst_s", "%Db, %uu" },
	{ "11000 bbb 000 uuuuu", "ld_s", "%Db, [%%sp, %u4u]" },
	{ "11000 bbb 001 uuuuu", "ldb_s", "%Db, [%%sp, %uu]" },
	{ "11000 bbb 010 uuuuu", "st_s", "%Db, [%%sp, %u4u]", isa::flow::NONE, isa::WRITES },
	{ "11000 bbb 011 uuuuu", "stb_s", "%Db, [%%sp, %uu]", isa::flow::NONE, isa::WRITES },
	{ "11000 bbb 100 uuuuu", "add_s", "%Db, %%sp, %u4u" },
	{ "11000 000 101 uuuuu", "add_s", "%%sp, %%sp, %u4u" },
	{ "11000 001 101 uuuuu", "sub_s", "%%sp, %%sp, %u4u" },
	{ "11000 bbb 110 00001", "pop_s", "%Db" },
	{ "11000 000 110 10001", "pop_s", "%%blink" },
	{ "11000 bbb 111 00001", "push_s", "%Db", isa::flow::NONE, isa::WRITES },
	{ "11000 000 111 10001", "push_s", "%%blink", isa::flow::NONE, isa::WRITES },
	{ "11001 00 sssssssss", "ld_s", "%%r0, [%%gp, %s4s]" },
	{ "11001 01 sssssssss", "ldb_s", "%%r0, [%%gp, %ss]" },
	{ "11001 10 sssssssss", "ldh_s", "%%r0, [%%gp, %s2s]" },
	{ "11001 11 sssssssss", "add_s", "%%r0, %%gp, %s4s" },
	{ "11010 bbb uuuuuuuu", "ld_s", "%Db, [%%pcl, %u4u]" },
	{ "11011 bbb uuuuuuuu", "mov_s", "%Db, %uu" },
	{ "11100 bbb 0 uuuuuuu", "add_s", "%Db, %Db, %uu" },
	{ "11100 bbb 1 uuuuuuu", "cmp_s", "%Db, %uu" },
	{ "11101 bbb 0 ttttttt", "breq_s", "%Db, 0, %kw", isa::flow::BRANCH, isa::HOOKED },
	{ "11101 bbb 1 ttttttt", "brne_s", "%Db, 0, %kw", isa::flow::BRANCH, isa::HOOKED },
	{ "11111 ttttttttttt", "bl_s", "%kw", isa::flow::CALL, isa::HOOKED },
	{ "1111000 ttttttttt", "b_s", "%kw", isa::flow::JUMP, isa::HOOKED },
	{ "1111001 ttttttttt", "beq_s", "%kw", isa::flow::BRANCH, isa::HOOKED },
	{ "1111010 ttttttttt", "bne_s", "%kw", isa::flow::BRANCH, isa::HOOKED },
};

const int32_t cpus::arc::entry_count = sizeof ( entries ) / sizeof ( entries [ 0 ] );

const char* const cpus::arc::registers [ 64 ] = {
	"%r0", "%r1", "%r2", "%r3", "%r4", "%r5", "%r6", "%r7", "%r8", "%r9", "%r10", "%r11", "%r12", "%r13", "%r14", "%r15",
	"%r16", "%r17", "%r18", "%r19", "%r20", "%r21", "%r22", "%r23", "%r24", "%r25", "%gp", "%fp", "%sp", "%ilink", "%r30", "%blink",
	"%r32", "%r33", "%r34", "%r35", "%r36", "%r37", "%r38", "%r39", "%r40", "%r41", "%r42", "%r43", "%r44", "%r45", "%r46", "%r47",
	"%r48", "%r49", "%r50", "%r51", "%r52", "%r53", "%r54", "%r55", "%r56", "%r57", "%r58", "%r59", "%lp_count", "%r61", "%limm", "%pcl"
};

const char* const cpus::arc::alu_names [ 64 ] = {
	"add", "adc", "sub", "sbc", "and", "or", "bic", "xor", "max", "min", nullptr, nullptr, nullptr, nullptr, "rsub", "bset",
	"bclr", nullptr, "bxor", "bmsk", "add1", "add2", "add3", "sub1", "sub2", "sub3", "mpy", "mpyh", "mpyhu", "mpyu", nullptr, nullptr,
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

const char* const cpus::arc::flag_suffix [ 2 ] = { "", ".f" };

const char* const cpus::arc::compact_registers [ 8 ] = { "%r0", "%r1", "%r2", "%r3", "%r12", "%r13", "%r14", "%r15" };

const char* const cpus::arc::conditions [ 32 ] = { nullptr, "eq", "ne", "p", "n", "cs", "cc", "vs", "vc", "gt", "ge", "lt", "le", "hi", "ls", "pnz", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr };

const char* const cpus::arc::extension_names [ 64 ] = {
	"asl", "lsr", "asr", "ror", "div", "divu", "adds", "subs", "rem", "remu", "asls", "asrs", nullptr, nullptr, nullptr, nullptr,
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

const char* const cpus::arc::short_conditions [ 8 ] = { "gt", "ge", "lt", "le", "hi", "hs", "lo", "ls" };

const char* const cpus::arc::sizes [ 4 ] = { "", "b", "h", nullptr };

const char* const cpus::arc::branch_conditions [ 16 ] = { "eq", "ne", "lt", "ge", "lo", "hs", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr };

const char* const cpus::arc::delay_suffix [ 2 ] = { "", ".d" };

const char* const cpus::arc::extend_suffix [ 2 ] = { "", ".x" };

const char* const cpus::arc::address_modes [ 4 ] = { "", ".aw", ".ab", ".as" };

const isa::name_table cpus::arc::tables [ ] = {
	{ registers, 64 },
	{ alu_names, 64 },
	{ flag_suffix, 2 },
	{ compact_registers, 8 },
	{ nullptr, 0 },
	{ nullptr, 0 },
	{ sizes, 4 },
	{ conditions, 32 },
	{ branch_conditions, 16 },
	{ extension_names, 64 },
	{ short_conditions, 8 },
	{ extend_suffix, 2 },
	{ address_modes, 4 },
};

isa::compiled cpus::arc::cache;

const isa::description cpus::arc::cpu = {
	.name = "arc",
	.title = "ARCv2",
	.entries = entries,
	.count = sizeof ( entries ) / sizeof ( entries [ 0 ] ),
	.tables = tables,
	.table_count = sizeof ( tables ) / sizeof ( tables [ 0 ] ),
	.cache = &cache,
	.hook = hook,
	.print = print,
	.unit_bits = 16,
	.index_shift = 8,
	.address_bits = 32,
	.align = 2,
	.big = false,
	.high_first = true,
	.track = track,
	.clobbered = 0x80001FFF,
};