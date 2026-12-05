#include "cpus/pic/table/table.h"
#include "cpus/pic/hooks/hooks.h"

const isa::entry cpus::pic::entries [ ] = {
	{ "00 00 0000 0000 0000", "nop", "" },
	{ "00 00 0000 0000 0001", "reset", "", isa::flow::STOP },
	{ "00 00 0000 0000 1000", "return", "", isa::flow::RETURN },
	{ "00 00 0000 0000 1001", "retfie", "", isa::flow::RETURN },
	{ "00 00 0000 0000 1010", "callw", "", isa::flow::CALL },
	{ "00 00 0000 0000 1011", "brw", "", isa::flow::JUMP },
	{ "00 00 0000 0001 0n0m", "moviw", "%Cm%Bn" },
	{ "00 00 0000 0001 0n1m", "moviw", "%Bn%Cm" },
	{ "00 00 0000 0001 1n0m", "movwi", "%Cm%Bn", isa::flow::NONE, isa::WRITES },
	{ "00 00 0000 0001 1n1m", "movwi", "%Bn%Cm", isa::flow::NONE, isa::WRITES },
	{ "00 00 0000 001k kkkk", "movlb", "%xk" },
	{ "00 00 0000 0110 0010", "option", "" },
	{ "00 00 0000 0110 0011", "sleep", "" },
	{ "00 00 0000 0110 0100", "clrwdt", "" },
	{ "00 00 0000 0110 0fff", "tris", "%xf" },
	{ "00 00 0000 1fff ffff", "movwf", "%hf", isa::flow::NONE, isa::WRITES },
	{ "00 00 0001 0... ....", "clrw", "" },
	{ "00 00 0001 1fff ffff", "clrf", "%hf", isa::flow::NONE, isa::WRITES },
	{ "00 00 0010 dfff ffff", "subwf", "%hf, %Ad" },
	{ "00 00 0011 dfff ffff", "decf", "%hf, %Ad" },
	{ "00 00 0100 dfff ffff", "iorwf", "%hf, %Ad" },
	{ "00 00 0101 dfff ffff", "andwf", "%hf, %Ad" },
	{ "00 00 0110 dfff ffff", "xorwf", "%hf, %Ad" },
	{ "00 00 0111 dfff ffff", "addwf", "%hf, %Ad" },
	{ "00 00 1000 dfff ffff", "movf", "%hf, %Ad" },
	{ "00 00 1001 dfff ffff", "comf", "%hf, %Ad" },
	{ "00 00 1010 dfff ffff", "incf", "%hf, %Ad" },
	{ "00 00 1011 dfff ffff", "decfsz", "%hf, %Ad", isa::flow::BRANCH, isa::HOOKED },
	{ "00 00 1100 dfff ffff", "rrf", "%hf, %Ad" },
	{ "00 00 1101 dfff ffff", "rlf", "%hf, %Ad" },
	{ "00 00 1110 dfff ffff", "swapf", "%hf, %Ad" },
	{ "00 00 1111 dfff ffff", "incfsz", "%hf, %Ad", isa::flow::BRANCH, isa::HOOKED },
	{ "00 01 00bb bfff ffff", "bcf", "%hf, %ub" },
	{ "00 01 01bb bfff ffff", "bsf", "%hf, %ub" },
	{ "00 01 10bb bfff ffff", "btfsc", "%hf, %ub", isa::flow::BRANCH, isa::HOOKED },
	{ "00 01 11bb bfff ffff", "btfss", "%hf, %ub", isa::flow::BRANCH, isa::HOOKED },
	{ "00 10 0kkk kkkk kkkk", "call", "%kt", isa::flow::CALL, isa::HOOKED },
	{ "00 10 1kkk kkkk kkkk", "goto", "%kt", isa::flow::JUMP, isa::HOOKED },
	{ "00 11 0000 kkkk kkkk", "movlw", "%xk" },
	{ "00 11 0001 0nkk kkkk", "addfsr", "%Bn, %sk" },
	{ "00 11 0001 1kkk kkkk", "movlp", "%xk" },
	{ "00 11 001k kkkk kkkk", "bra", "%j2k", isa::flow::JUMP },
	{ "00 11 0100 kkkk kkkk", "retlw", "%xk", isa::flow::RETURN },
	{ "00 11 0101 dfff ffff", "lslf", "%hf, %Ad" },
	{ "00 11 0110 dfff ffff", "lsrf", "%hf, %Ad" },
	{ "00 11 0111 dfff ffff", "asrf", "%hf, %Ad" },
	{ "00 11 1000 kkkk kkkk", "iorlw", "%xk" },
	{ "00 11 1001 kkkk kkkk", "andlw", "%xk" },
	{ "00 11 1010 kkkk kkkk", "xorlw", "%xk" },
	{ "00 11 1011 dfff ffff", "subwfb", "%hf, %Ad" },
	{ "00 11 1100 kkkk kkkk", "sublw", "%xk" },
	{ "00 11 1101 dfff ffff", "addwfc", "%hf, %Ad" },
	{ "00 11 1110 kkkk kkkk", "addlw", "%xk" },
	{ "00 11 1111 0nkk kkkk", "moviw", "%sk[%Bn]" },
	{ "00 11 1111 1nkk kkkk", "movwi", "%sk[%Bn]", isa::flow::NONE, isa::WRITES },
};

const int32_t cpus::pic::entry_count = sizeof ( entries ) / sizeof ( entries [ 0 ] );

const char* const cpus::pic::destinations [ 2 ] = { "w", "f" };

const char* const cpus::pic::pointers [ 2 ] = { "fsr0", "fsr1" };

const char* const cpus::pic::modes [ 2 ] = { "++", "--" };

const char* const cpus::pic::registers [ 12 ] = { "indf0", "indf1", "pcl", "status", "fsr0l", "fsr0h", "fsr1l", "fsr1h", "bsr", "wreg", "pclath", "intcon" };

const isa::name_table cpus::pic::tables [ ] = {
	{ destinations, 2 },
	{ pointers, 2 },
	{ modes, 2 },
	{ registers, 12 },
};

isa::compiled cpus::pic::cache;

const isa::description cpus::pic::cpu = {
	.name = "pic16",
	.title = "PIC16",
	.entries = entries,
	.count = sizeof ( entries ) / sizeof ( entries [ 0 ] ),
	.tables = tables,
	.table_count = sizeof ( tables ) / sizeof ( tables [ 0 ] ),
	.cache = &cache,
	.hook = hook,
	.print = print,
	.unit_bits = 16,
	.index_shift = 8,
	.address_bits = 16,
	.align = 2,
	.big = false,
	.high_first = true,
	.track = track,
	.clobbered = 0,
};