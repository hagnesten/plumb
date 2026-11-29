#include "cpus/registry/registry.h"
#include "cpus/i8051/table/table.h"
#include "cpus/avr/table/table.h"
#include "cpus/m6502/table/table.h"
#include "cpus/z80/table/table.h"
#include "cpus/sm83/table/table.h"
#include "cpus/msp430/table/table.h"
#include "cpus/ebpf/table/table.h"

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

		default:
			return nullptr;

	}

}
