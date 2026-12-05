#include "cpus/registry/registry.h"
#include "cpus/i8051/table/table.h"
#include "cpus/avr/table/table.h"
#include "cpus/m6502/table/table.h"
#include "cpus/z80/table/table.h"
#include "cpus/sm83/table/table.h"
#include "cpus/msp430/table/table.h"
#include "cpus/ebpf/table/table.h"
#include "cpus/m68k/table/table.h"
#include "cpus/superh/table/table.h"
#include "cpus/sparc/table/table.h"
#include "cpus/xtensa/table/table.h"
#include "cpus/loongarch/table/table.h"
#include "cpus/niosii/table/table.h"
#include "cpus/pic/table/table.h"
#include "cpus/v850/table/table.h"
#include "cpus/m32r/table/table.h"
#include "cpus/s390x/table/table.h"
#include "cpus/arc/table/table.h"
#include "cpus/hexagon/table/table.h"
#include "cpus/tricore/table/table.h"

const isa::description* cpus::described ( loader::machine arch ) {

	switch ( arch ) {

		case loader::machine::I8051:
			return &i8051::cpu;

		case loader::machine::AVR:
			return &avr::cpu;

		case loader::machine::M6502:
			return &m6502::cpu;

		case loader::machine::M65C02:
			return &m6502::cmos;

		case loader::machine::M65816:
			return &m6502::wide;

		case loader::machine::Z80:
			return &z80::cpu;

		case loader::machine::SM83:
			return &sm83::cpu;

		case loader::machine::MSP430:
			return &msp430::cpu;

		case loader::machine::EBPF:
			return &ebpf::cpu;

		case loader::machine::CBPF:
			return &ebpf::classic;

		case loader::machine::M68K:
			return &m68k::m68020;

		case loader::machine::SH:
			return &superh::little;

		case loader::machine::SPARC:
			return &sparc::cpu;

		case loader::machine::XTENSA:
			return &xtensa::cpu;

		case loader::machine::LOONGARCH:
			return &loongarch::cpu;

		case loader::machine::NIOS2:
			return &niosii::cpu;

		case loader::machine::PIC:
			return &pic::cpu;

		case loader::machine::V850:
			return &v850::cpu;

		case loader::machine::M32R:
			return &m32r::cpu;

		case loader::machine::S390X:
			return &s390x::cpu;

		case loader::machine::ARC:
			return &arc::cpu;

		case loader::machine::HEXAGON:
			return &hexagon::cpu;

		case loader::machine::TRICORE:
			return &tricore::cpu;

		default:
			return nullptr;

	}

}

const isa::description* cpus::m68k_model ( const loader::binary& file ) {

	uint32_t isa_bits = file.machine_flags & 0x0F;

	switch ( file.code_bits ) {

		case 1:
			return &m68k::m68000;

		case 2:
			return &m68k::m68010;

		case 3:
			return &m68k::m68020;

		case 4:
			return &m68k::m68030;

		case 5:
			return &m68k::m68040;

		case 6:
			return &m68k::coldfire_a;

		case 7:
			return &m68k::coldfire_b;

		case 8:
			return &m68k::coldfire_c;

		default:
			break;

	}

	if ( file.type == loader::format::ELF32 && isa_bits )
		return isa_bits <= 3 ? &m68k::coldfire_a : ( isa_bits <= 5 ? &m68k::coldfire_b : &m68k::coldfire_c );

	if ( file.type == loader::format::ELF32 && ( file.machine_flags & 0x01000000 ) )
		return &m68k::m68000;

	return &m68k::m68020;

}

const isa::description* cpus::described_for ( const loader::binary& file ) {

	switch ( file.arch ) {

		case loader::machine::EBPF:
			return file.big_endian ( ) ? &ebpf::big : &ebpf::cpu;

		case loader::machine::M68K:
			return m68k_model ( file );

		case loader::machine::SH: {

			uint32_t model = file.machine_flags & 0x1F;
			bool older = file.code_bits == 2 || ( file.type == loader::format::ELF32 && ( model == 1 || model == 2 || model == 11 || model == 13 || ( model >= 19 && model <= 22 ) ) );

			if ( older )
				return file.big_endian ( ) ? &superh::older : &superh::older_little;

			return file.big_endian ( ) ? &superh::big : &superh::little;

		}

		case loader::machine::SPARC:
			return file.wide ( ) || ( file.machine_flags & 0x100 ) ? &sparc::wide : &sparc::cpu;

		default:
			return described ( file.arch );

	}

}