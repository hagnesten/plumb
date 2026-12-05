#include "cpus/arguments/arguments.h"
#include "cpus/conventions/conventions.h"
#include "isa/assembler/assembler.h"
#include "cpus/avr/table/table.h"
#include "cpus/msp430/table/table.h"
#include "cpus/superh/table/table.h"
#include "cpus/sparc/table/table.h"
#include "cpus/loongarch/table/table.h"
#include "cpus/xtensa/table/table.h"
#include "cpus/ebpf/table/table.h"
#include "cpus/z80/table/table.h"
#include "cpus/hexagon/table/table.h"

int32_t cpus::build_lines ( const isa::description& cpu, const char* const* lines, int32_t count, uint8_t* out, int32_t room ) {

	int32_t used = 0;

	for ( int32_t i = 0; i < count && lines [ i ]; i++ ) {

		isa::assembled made;

		if ( !isa::assemble ( cpu, lines [ i ], 0x1000 + static_cast < uint64_t > ( used ), made ) || used + made.length > room )
			return -1;

		for ( int32_t k = 0; k < made.length; k++ )
			out [ used++ ] = made.bytes [ k ];

	}

	return used;

}

int32_t cpus::arguments_self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result;

	result.line = { report, room, 0 };

	if ( room > 0 )
		report [ 0 ] = 0;

	const argument_case cases [ ] = {
		{ &avr::cpu, &avr_gcc, { "add r24, r22", "ret" }, 2 },
		{ &avr::cpu, &avr_gcc, { "ldi r24, 0x5", "ret" }, 0 },
		{ &avr::cpu, &avr_gcc, { "mov r18, r20", "ret" }, 3 },
		{ &msp430::cpu, &msp430_eabi, { "add r13, r12", "ret" }, 2 },
		{ &msp430::cpu, &msp430_eabi, { "mov #0x1, r12", "ret" }, 0 },
		{ &superh::little, &sh_gcc, { "mov r5, r0", "rts" }, 2 },
		{ &sparc::cpu, &sparc_abi, { "add %i0, %i1, %o0", "retl" }, 2 },
		{ &loongarch::cpu, &loongarch_abi, { "add.d $a0, $a0, $a1", "jirl $zero, $ra, 0" }, 2 },
		{ &loongarch::cpu, &loongarch_abi, { "ori $a0, $zero, 0x1", "jirl $zero, $ra, 0" }, 0 },
		{ &xtensa::cpu, &xtensa_abi, { "add a2, a3, a4", "ret" }, 3 },
		{ &ebpf::cpu, &bpf_abi, { "mov r0, r2", "exit" }, 2 },
		{ &z80::cpu, &sdcc_z80, { "add hl, de", "ret" }, 3 },
		{ &hexagon::cpu, &hexagon_abi, { "r0 = add(r1,r2)", "jumpr r31" }, 3 },
		{ &hexagon::cpu, &hexagon_abi, { "r0 = #1", "jumpr r31" }, 0 },
		{ &hexagon::cpu, &hexagon_abi, { "memw(r0+#0) = r1", "jumpr r31" }, 2 },
	};

	for ( const argument_case& item : cases ) {

		uint8_t bytes [ 64 ] = { };
		int32_t length = build_lines ( *item.cpu, item.lines, 4, bytes, 64 );
		isa::argument_scan scan;
		int32_t count = -1;

		if ( length > 0 ) {

			isa::infer_arguments ( *item.cpu, *item.convention, bytes, static_cast < size_t > ( length ), 0x1000, scan );
			count = isa::argument_count ( scan );

		}

		if ( count == item.expected ) {

			result.passed++;

			continue;

		}

		result.failed++;
		result.line.put ( L"arguments fail " );
		result.line.put ( item.cpu->name );
		result.line.put ( L" " );
		result.line.put ( item.lines [ 0 ] );
		result.line.put ( length > 0 ? L" got " : L" (no assembly) got " );
		isa::put_signed ( result.line, count, false, false );
		result.line.put ( L"\n" );

	}

	isa::finish ( result, L"arguments" );

	return result.failed;

}