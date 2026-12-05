#pragma once

#include "isa/convention/convention.h"
#include "loader/binary/binary.h"

namespace cpus {

	extern const isa::calling_convention avr_gcc;

	extern const isa::calling_convention sdcc_8051;

	extern const isa::calling_convention cc65;

	extern const isa::calling_convention sdcc_z80;

	extern const isa::calling_convention sdcc_sm83;

	extern const isa::calling_convention msp430_eabi;

	extern const isa::calling_convention bpf_abi;

	extern const isa::calling_convention m68k_sysv;

	extern const isa::calling_convention sh_gcc;

	extern const isa::calling_convention sparc_abi;

	extern const isa::calling_convention xtensa_abi;

	extern const isa::calling_convention loongarch_abi;

	extern const isa::calling_convention nios2_abi;

	extern const isa::calling_convention v850_abi;

	extern const isa::calling_convention m32r_abi;

	extern const isa::calling_convention s390x_abi;

	extern const isa::calling_convention arc_abi;

	extern const isa::calling_convention hexagon_abi;

	extern const isa::calling_convention tricore_eabi;

	const isa::calling_convention* convention_for ( loader::machine arch );

}