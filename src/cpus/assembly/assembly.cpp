#include "cpus/assembly/assembly.h"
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
#include "cpus/hexagon/table/table.h"
#include "cpus/tricore/table/table.h"
#include "cpus/arc/table/table.h"

int32_t cpus::assembly_targets ( assembly_target* out, int32_t room ) {

	const assembly_target all [ ] = {
		{ &i8051::cpu, L"8051" },
		{ &avr::cpu, L"avr" },
		{ &m6502::cpu, L"6502" },
		{ &m6502::cmos, L"65c02" },
		{ &m6502::wide, L"65816" },
		{ &z80::cpu, L"z80" },
		{ &sm83::cpu, L"sm83" },
		{ &msp430::cpu, L"msp430" },
		{ &ebpf::cpu, L"ebpf" },
		{ &ebpf::classic, L"cbpf" },
		{ &m68k::m68000, L"68000" },
		{ &m68k::m68020, L"68020" },
		{ &m68k::coldfire_c, L"coldfire" },
		{ &superh::little, L"sh4" },
		{ &superh::big, L"sh4eb" },
		{ &sparc::cpu, L"sparc" },
		{ &sparc::wide, L"sparcv9" },
		{ &xtensa::cpu, L"xtensa" },
		{ &loongarch::cpu, L"loongarch" },
		{ &niosii::cpu, L"nios2" },
		{ &pic::cpu, L"pic16" },
		{ &v850::cpu, L"v850" },
		{ &m32r::cpu, L"m32r" },
		{ &hexagon::cpu, L"hexagon" },
		{ &tricore::cpu, L"tricore" },
		{ &arc::cpu, L"arc" },
	};

	int32_t count = static_cast < int32_t > ( sizeof ( all ) / sizeof ( all [ 0 ] ) );

	for ( int32_t i = 0; i < count && i < room; i++ )
		out [ i ] = all [ i ];

	return count < room ? count : room;

}

int32_t cpus::assembly_self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result;
	assembly_target targets [ 32 ];
	int32_t count = assembly_targets ( targets, 32 );

	result.line = { report, room, 0 };

	if ( room > 0 )
		report [ 0 ] = 0;

	int32_t trips = 0;

	for ( int32_t t = 0; t < count; t++ ) {

		isa::roundtrip_result one;

		isa::run_roundtrip ( *targets [ t ].cpu, 0x5EED0000ull + static_cast < uint64_t > ( t ), 6000, result, one );
		result.line.put ( targets [ t ].label );
		result.line.put ( L" assembly: " );
		isa::put_decimal ( result.line, static_cast < uint64_t > ( one.assembled ) );
		result.line.put ( L" of " );
		isa::put_decimal ( result.line, static_cast < uint64_t > ( one.decoded ) );
		result.line.put ( L" round trips, " );
		isa::put_decimal ( result.line, static_cast < uint64_t > ( one.mismatched ) );
		result.line.put ( L" mismatched, " );
		isa::put_decimal ( result.line, static_cast < uint64_t > ( one.unassembled ) );
		result.line.put ( L" unassembled\n" );
		trips += one.assembled;

		if ( one.mismatched || one.unassembled * 20 > one.decoded )
			result.failed++;
		else
			result.passed++;

	}

	result.line.put ( L"assembly: " );
	isa::put_decimal ( result.line, static_cast < uint64_t > ( result.passed ) );
	result.line.put ( L" passed (" );
	isa::put_decimal ( result.line, static_cast < uint64_t > ( trips ) );
	result.line.put ( L" round trips), " );
	isa::put_decimal ( result.line, static_cast < uint64_t > ( result.failed ) );
	result.line.put ( L" failed" );

	return result.failed;

}