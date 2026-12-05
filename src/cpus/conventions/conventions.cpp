#include "cpus/conventions/conventions.h"

static const isa::argument_register avr_registers [ ] = { { "r24", 0 }, { "r25", 0 }, { "r22", 1 }, { "r23", 1 }, { "r20", 2 }, { "r21", 2 }, { "r18", 3 }, { "r19", 3 }, { "r16", 4 }, { "r17", 4 }, { "r14", 5 }, { "r15", 5 }, { "r12", 6 }, { "r13", 6 }, { "r10", 7 }, { "r11", 7 }, { "r8", 8 }, { "r9", 8 } };
static const char* const avr_slots [ ] = { "r24", "r22", "r20", "r18", "r16", "r14", "r12", "r10", "r8" };

static const isa::argument_register i8051_registers [ ] = { { "DPL", 0 }, { "dpl", 0 }, { "DPH", 1 }, { "dph", 1 }, { "B", 2 }, { "b", 2 }, { "a", 3 }, { "A", 3 }, { "acc", 3 }, { "ACC", 3 } };
static const char* const i8051_slots [ ] = { "dpl", "dph", "b", "a" };

static const isa::argument_register m6502_registers [ ] = { { "a", 0 }, { "x", 1 } };
static const char* const m6502_slots [ ] = { "a", "x" };

static const isa::argument_register z80_registers [ ] = { { "a", 0 }, { "hl", 1 }, { "h", 1 }, { "l", 1 }, { "de", 2 }, { "d", 2 }, { "e", 2 } };
static const char* const z80_slots [ ] = { "a", "hl", "de" };

static const isa::argument_register sm83_registers [ ] = { { "a", 0 }, { "de", 1 }, { "d", 1 }, { "e", 1 }, { "bc", 2 }, { "b", 2 }, { "c", 2 } };
static const char* const sm83_slots [ ] = { "a", "de", "bc" };

static const isa::argument_register msp430_registers [ ] = { { "r12", 0 }, { "r13", 1 }, { "r14", 2 }, { "r15", 3 } };
static const char* const msp430_slots [ ] = { "r12", "r13", "r14", "r15" };

static const isa::argument_register bpf_registers [ ] = { { "r1", 0 }, { "r2", 1 }, { "r3", 2 }, { "r4", 3 }, { "r5", 4 } };
static const char* const bpf_slots [ ] = { "r1", "r2", "r3", "r4", "r5" };

static const isa::argument_register sh_registers [ ] = { { "r4", 0 }, { "r5", 1 }, { "r6", 2 }, { "r7", 3 } };
static const char* const sh_slots [ ] = { "r4", "r5", "r6", "r7" };

static const isa::argument_register sparc_registers [ ] = { { "%i0", 0 }, { "%i1", 1 }, { "%i2", 2 }, { "%i3", 3 }, { "%i4", 4 }, { "%i5", 5 }, { "%o0", 0 }, { "%o1", 1 }, { "%o2", 2 }, { "%o3", 3 }, { "%o4", 4 }, { "%o5", 5 } };
static const char* const sparc_slots [ ] = { "%o0", "%o1", "%o2", "%o3", "%o4", "%o5" };

static const isa::argument_register xtensa_registers [ ] = { { "a2", 0 }, { "a3", 1 }, { "a4", 2 }, { "a5", 3 }, { "a6", 4 }, { "a7", 5 } };
static const char* const xtensa_slots [ ] = { "a2", "a3", "a4", "a5", "a6", "a7" };

static const isa::argument_register loongarch_registers [ ] = { { "$a0", 0 }, { "$a1", 1 }, { "$a2", 2 }, { "$a3", 3 }, { "$a4", 4 }, { "$a5", 5 }, { "$a6", 6 }, { "$a7", 7 } };
static const char* const loongarch_slots [ ] = { "$a0", "$a1", "$a2", "$a3", "$a4", "$a5", "$a6", "$a7" };

static const isa::argument_register nios2_registers [ ] = { { "r4", 0 }, { "r5", 1 }, { "r6", 2 }, { "r7", 3 } };
static const char* const nios2_slots [ ] = { "r4", "r5", "r6", "r7" };

const isa::calling_convention cpus::nios2_abi = { "Nios II", nios2_registers, 4, nios2_slots, 4, "r2", true };

static const isa::argument_register v850_registers [ ] = { { "r6", 0 }, { "r7", 1 }, { "r8", 2 }, { "r9", 3 } };
static const char* const v850_slots [ ] = { "r6", "r7", "r8", "r9" };

const isa::calling_convention cpus::v850_abi = { "V850", v850_registers, 4, v850_slots, 4, "r10", false };

static const isa::argument_register m32r_registers [ ] = { { "r0", 0 }, { "r1", 1 }, { "r2", 2 }, { "r3", 3 } };
static const char* const m32r_slots [ ] = { "r0", "r1", "r2", "r3" };

const isa::calling_convention cpus::m32r_abi = { "M32R", m32r_registers, 4, m32r_slots, 4, "r0", true };

static const isa::argument_register s390x_registers [ ] = { { "%r2", 0 }, { "%r3", 1 }, { "%r4", 2 }, { "%r5", 3 }, { "%r6", 4 } };
static const char* const s390x_slots [ ] = { "%r2", "%r3", "%r4", "%r5", "%r6" };

const isa::calling_convention cpus::s390x_abi = { "s390x ELF", s390x_registers, 5, s390x_slots, 5, "%r2", true };

static const isa::argument_register arc_registers [ ] = { { "%r0", 0 }, { "%r1", 1 }, { "%r2", 2 }, { "%r3", 3 }, { "%r4", 4 }, { "%r5", 5 }, { "%r6", 6 }, { "%r7", 7 } };
static const char* const arc_slots [ ] = { "%r0", "%r1", "%r2", "%r3", "%r4", "%r5", "%r6", "%r7" };

const isa::calling_convention cpus::arc_abi = { "ARC", arc_registers, 8, arc_slots, 8, "%r0", true };

static const isa::argument_register hexagon_registers [ ] = { { "r0", 0 }, { "r1", 1 }, { "r2", 2 }, { "r3", 3 }, { "r4", 4 }, { "r5", 5 } };
static const char* const hexagon_slots [ ] = { "r0", "r1", "r2", "r3", "r4", "r5" };

const isa::calling_convention cpus::hexagon_abi = { "Hexagon", hexagon_registers, 6, hexagon_slots, 6, "r0", true };

static const isa::argument_register tricore_registers [ ] = { { "%d4", 0 }, { "%d5", 1 }, { "%d6", 2 }, { "%d7", 3 }, { "%a4", 4 }, { "%a5", 5 }, { "%a6", 6 }, { "%a7", 7 } };
static const char* const tricore_slots [ ] = { "%d4", "%d5", "%d6", "%d7", "%a4", "%a5", "%a6", "%a7" };

const isa::calling_convention cpus::tricore_eabi = { "TriCore EABI", tricore_registers, 8, tricore_slots, 8, "%d2", true };

const isa::calling_convention cpus::avr_gcc = { "avr-gcc", avr_registers, 18, avr_slots, 9, "r24", true };

const isa::calling_convention cpus::sdcc_8051 = { "SDCC", i8051_registers, 10, i8051_slots, 4, "dpl", true };

const isa::calling_convention cpus::cc65 = { "cc65", m6502_registers, 2, m6502_slots, 2, "a", true };

const isa::calling_convention cpus::sdcc_z80 = { "SDCC", z80_registers, 7, z80_slots, 3, "a", true };

const isa::calling_convention cpus::sdcc_sm83 = { "SDCC", sm83_registers, 7, sm83_slots, 3, "a", true };

const isa::calling_convention cpus::msp430_eabi = { "MSP430 EABI", msp430_registers, 4, msp430_slots, 4, "r12", false };

const isa::calling_convention cpus::bpf_abi = { "BPF", bpf_registers, 5, bpf_slots, 5, "r0", true };

const isa::calling_convention cpus::m68k_sysv = { "SysV m68k", nullptr, 0, nullptr, 0, "d0", false };

const isa::calling_convention cpus::sh_gcc = { "SH gcc", sh_registers, 4, sh_slots, 4, "r0", false };

const isa::calling_convention cpus::sparc_abi = { "SPARC", sparc_registers, 12, sparc_slots, 6, "%o0", false };

const isa::calling_convention cpus::xtensa_abi = { "Xtensa", xtensa_registers, 6, xtensa_slots, 6, "a2", true };

const isa::calling_convention cpus::loongarch_abi = { "LoongArch", loongarch_registers, 8, loongarch_slots, 8, "$a0", true };

const isa::calling_convention* cpus::convention_for ( loader::machine arch ) {

	switch ( arch ) {

		case loader::machine::AVR: return &avr_gcc;
		case loader::machine::I8051: return &sdcc_8051;
		case loader::machine::M6502:
		case loader::machine::M65C02:
		case loader::machine::M65816: return &cc65;
		case loader::machine::Z80: return &sdcc_z80;
		case loader::machine::SM83: return &sdcc_sm83;
		case loader::machine::MSP430: return &msp430_eabi;
		case loader::machine::EBPF: return &bpf_abi;
		case loader::machine::M68K: return &m68k_sysv;
		case loader::machine::SH: return &sh_gcc;
		case loader::machine::SPARC: return &sparc_abi;
		case loader::machine::XTENSA: return &xtensa_abi;
		case loader::machine::LOONGARCH: return &loongarch_abi;
		case loader::machine::NIOS2: return &nios2_abi;
		case loader::machine::V850: return &v850_abi;
		case loader::machine::M32R: return &m32r_abi;
		case loader::machine::S390X: return &s390x_abi;
		case loader::machine::ARC: return &arc_abi;
		case loader::machine::HEXAGON: return &hexagon_abi;
		case loader::machine::TRICORE: return &tricore_eabi;
		default: return nullptr;

	}

}