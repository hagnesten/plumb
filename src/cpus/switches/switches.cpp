#include "cpus/switches/switches.h"
#include "isa/testing/testing.h"
#include "loader/binary/binary.h"
#include "loader/firmware/options/options.h"
#include "analysis/database/database.h"

const cpus::switch_case cpus::switch_cases [ ] = {
	{ L"hexagon", L"0x10100", "60 C0 80 75 1A C0 00 5C 05 44 00 00 01 C0 00 78 00 E0 81 3A 00 C0 80 52 40 C1 00 78 00 C0 9F 52 60 C1 00 78 00 C0 9F 52 80 C1 00 78 00 C0 9F 52 A0 C1 00 78 00 C0 9F 52 00 C0 00 78 00 C0 9F 52 18 01 01 00 20 01 01 00 28 01 01 00 30 01 01 00", 4 },
	{ L"tricore", L"0x1000", "FF 44 11 80 91 00 00 F0 D9 FF 14 01 01 F4 01 F6 DC 0F 00 00 3C 04 3C 04 3C 04 3C 04 82 12 82 22 82 32 00 90", 4 },
	{ L"s390x", L"0x1000", "C0 10 00 00 00 10 EB 22 00 03 00 0D E3 12 10 00 00 04 07 F1 07 07 07 07 07 07 07 07 07 07 07 07 00 00 00 00 00 00 10 40 00 00 00 00 00 00 10 44 00 00 00 00 00 00 10 48 00 00 00 00 00 00 10 4C 07 FE 07 07 07 FE 07 07 07 FE 07 07 07 FE 07 07", 4 },
	{ L"arc", L"0x1000", "0A 22 80 0F 00 00 18 10 F0 22 00 00 20 20 00 00 05 D8 E0 7E 06 D8 E0 7E 10 10 00 00 14 10 00 00 10 10 00 00 14 10 00 00", 4 },
};

const int32_t cpus::switch_case_count = sizeof ( switch_cases ) / sizeof ( switch_cases [ 0 ] );

bool cpus::switch_found ( const switch_case& item, uint32_t& tables, uint32_t& cases ) {

	uint8_t bytes [ 256 ];
	int32_t size = isa::parse_bytes ( item.bytes, bytes, 256 );
	loader::binary file;
	base::writer problem;
	analysis::database db;

	tables = 0;
	cases = 0;

	if ( size <= 0 || !file.open_memory ( bytes, static_cast < uint64_t > ( size ), L"switch", problem ) || !loader::raw_arguments ( file, item.arch, item.base, problem ) || !db.build ( file, nullptr ) )
		return false;

	tables = static_cast < uint32_t > ( db.tables.count ( ) );

	for ( const analysis::jump_table& table : db.tables )
		cases += table.count;

	return true;

}

int32_t cpus::switches_self_test ( wchar_t* report, int32_t room ) {

	isa::test_report result = { { report, room, 0 } };

	if ( report && room > 0 )
		report [ 0 ] = 0;

	for ( int32_t i = 0; i < switch_case_count; i++ ) {

		const switch_case& item = switch_cases [ i ];
		uint32_t tables = 0;
		uint32_t cases = 0;

		if ( switch_found ( item, tables, cases ) && tables == 1 && cases == item.cases ) {

			result.passed++;

			continue;

		}

		result.failed++;
		result.line.put ( L"switch fail " );
		result.line.put ( item.arch );
		result.line.put ( L" tables " );
		isa::put_decimal ( result.line, tables );
		result.line.put ( L" cases " );
		isa::put_decimal ( result.line, cases );
		result.line.put ( L"\n" );

	}

	isa::finish ( result, L"switches" );

	return result.failed;

}