#include "loader/firmware/tests/tests.h"
#include "analysis/database/database.h"

const loader::raw_case loader::raw_cases [ ] = {
	{ L"arm64 0x80000", true, machine::ARM64, 0x80000, false, true, false },
	{ L"thumb 0x08000000 le", true, machine::ARM, 0x08000000, false, false, true },
	{ L"mips 0xBFC00000", true, machine::MIPS, 0xBFC00000ull, true, false, false },
	{ L"mips 0xBFC00000 le", true, machine::MIPS, 0xBFC00000ull, false, false, false },
	{ L"mipsel, 0x80000000", true, machine::MIPS, 0x80000000ull, false, false, false },
	{ L"PPC64LE base=0x10000000", true, machine::PPC, 0x10000000ull, false, true, false },
	{ L"x64 0x1000 0x1010", true, machine::X64, 0x1000, false, true, false },
	{ L"riscv32 0", true, machine::RISCV, 0, false, false, false },
	{ L"aarch64 be 0x40000000", true, machine::ARM64, 0x40000000ull, true, true, false },
	{ L"0x2000", true, machine::UNKNOWN, 0x2000, false, false, false },
	{ L"pdp99 0x0", false, machine::UNKNOWN, 0, false, false, false },
	{ L"arm64 x64", false, machine::UNKNOWN, 0, false, false, false },
	{ L"arm64 0x1 0x2 0x3", false, machine::UNKNOWN, 0, false, false, false },
	{ L"arm64 0xZZ", false, machine::UNKNOWN, 0, false, false, false },
	{ L"", false, machine::UNKNOWN, 0, false, false, false }
};

const int32_t loader::raw_case_count = static_cast < int32_t > ( sizeof ( raw_cases ) / sizeof ( raw_cases [ 0 ] ) );

void loader::raw_test_parse ( crash_report& report ) {

	for ( int32_t i = 0; i < raw_case_count; i++ ) {

		const raw_case& item = raw_cases [ i ];
		raw_options options;
		base::writer problem;
		bool parsed = raw_options_parse ( item.text, options, problem );
		bool good = parsed == item.valid;

		if ( good && parsed )
			good = options.arch == item.arch && options.base == item.base && options.big == item.big && options.wide == item.wide && options.thumb == item.thumb;

		if ( good && !parsed )
			good = problem.size ( ) > 0;

		base::writer what;

		what.add ( L"raw options \"" ).add ( item.text ).add ( L"\"" );
		report.check ( good, what.text ( ) );

	}

	raw_options entry;
	base::writer problem;

	report.check ( raw_options_parse ( L"x64 0x1000 0x1010", entry, problem ) && entry.has_entry && entry.entry == 0x1010, L"second number is the entry" );

}

void loader::raw_test_reload ( crash_report& report ) {

	const uint8_t x64_code [ ] = { 0x55, 0x48, 0x89, 0xE5, 0xE8, 0x03, 0x00, 0x00, 0x00, 0x5D, 0xC3, 0xCC, 0x31, 0xC0, 0xC3 };
	const uint8_t arm64_code [ ] = { 0x02, 0x00, 0x00, 0x94, 0xC0, 0x03, 0x5F, 0xD6, 0x20, 0x00, 0x80, 0xD2, 0xC0, 0x03, 0x5F, 0xD6 };
	const uint8_t mips_code [ ] = { 0x03, 0xE0, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00 };
	const uint8_t* images [ 3 ] = { x64_code, arm64_code, mips_code };
	const uint64_t sizes [ 3 ] = { sizeof ( x64_code ), sizeof ( arm64_code ), sizeof ( mips_code ) };
	const wchar_t* texts [ 3 ] = { L"x64 0x1000", L"arm64 0x80000", L"mips 0xBFC00000" };
	const uint64_t callee [ 3 ] = { 0x100C, 0x80008, 0 };

	for ( int32_t i = 0; i < 3; i++ ) {

		binary file;
		base::writer problem;
		raw_options options;

		bool opened = file.open_memory ( images [ i ], sizes [ i ], L"firmware.bin", problem );
		bool raw = opened && file.type == format::RAW && file.arch == machine::UNKNOWN;

		report.check ( raw, L"unknown bytes open as raw" );

		if ( !raw || !raw_options_parse ( texts [ i ], options, problem ) || !file.reload_raw ( options ) ) {

			report.check ( false, texts [ i ] );
			file.close ( );

			continue;

		}

		uint64_t offset = 0;

		report.check ( file.arch == options.arch && file.base == options.base && file.entry == options.base && file.sections.count ( ) == 2 && file.sections [ 1 ].type == kind::CODE, L"reloaded with processor, base and code section" );
		report.check ( file.offset_of ( options.base + 4, offset ) && offset == 4 && !file.offset_of ( options.base - 1, offset ), L"raw offsets follow the base" );
		report.check ( file.wide ( ) == options.wide && file.big_endian ( ) == options.big, L"raw width and byte order" );
		report.check ( crash_has_function ( file, L"start", options.base ), L"raw entry seeds a function" );
		report.check ( crash_note_has ( file, L"Loaded as raw" ), L"raw load note" );

		analysis::database* db = new analysis::database ( );

		db->build ( file, nullptr );
		report.check ( db->function_at ( options.base ) >= 0 && db->is_start ( options.base + 4 ), L"raw code is analyzed after reloading" );

		if ( callee [ i ] )
			report.check ( db->function_at ( callee [ i ] ) >= 0, L"raw call target becomes a function" );

		delete db;

		raw_options plain;

		plain.base = 0x2000;
		plain.has_base = true;
		report.check ( file.reload_raw ( plain ) && file.arch == machine::UNKNOWN && file.sections [ 1 ].type == kind::DATA && file.functions.empty ( ), L"reload without a processor shows data" );
		file.close ( );

	}

}

void loader::raw_test_cortex ( crash_report& report ) {

	crash_bytes image;

	image.u32 ( 0x20001000u );
	image.u32 ( 0x08000041u );
	image.u32 ( 0x08000045u );
	image.u32 ( 0x08000045u );
	image.zeros ( 48 );
	image.u16 ( 0xBF00 );
	image.u16 ( 0x4770 );
	image.u16 ( 0x4770 );
	image.zeros ( 26 );

	binary file;
	base::writer problem;
	raw_options options;

	bool ready = file.open_memory ( image.bytes.data ( ), image.bytes.size ( ), L"cortex.bin", problem ) && raw_options_parse ( L"thumb 0x08000000", options, problem ) && file.reload_raw ( options );

	report.check ( ready, L"Cortex-M image reloads as thumb" );

	if ( ready ) {

		report.check ( file.entry == 0x08000040u && crash_has_function ( file, L"reset_handler", 0x08000040u ) && crash_has_function ( file, L"nmi_handler", 0x08000044u ), L"vector table names the handlers" );
		report.check ( file.thumb_at ( 0x08000040u ), L"handlers decode as thumb" );

		analysis::database* db = new analysis::database ( );

		db->build ( file, nullptr );
		report.check ( db->function_at ( 0x08000040u ) >= 0 && db->is_start ( 0x08000042u ), L"thumb firmware is analyzed" );
		delete db;

	}

	file.close ( );

}

void loader::raw_test_hex ( crash_report& report ) {

	const char* text = ":020000040800F2\n:0400000001020304F2\n:0400040005060708DE\n:04000005080001A945\n:00000001FF\n";
	uint64_t length = 0;

	while ( text [ length ] )
		length++;

	binary file;
	base::writer problem;
	raw_options options;
	uint64_t offset = 0;

	bool ready = file.open_memory ( reinterpret_cast < const uint8_t* > ( text ), length, L"image.hex", problem ) && file.type == format::INTEL_HEX && raw_options_parse ( L"arm 0x20000000", options, problem ) && file.reload_raw ( options );

	report.check ( ready, L"Intel HEX reloads with a processor" );

	if ( ready ) {

		report.check ( file.type == format::INTEL_HEX && file.arch == machine::ARM && file.sections.count ( ) == 2 && file.sections [ 1 ].address == 0x20000000u && file.sections [ 1 ].type == kind::CODE, L"HEX segments move to the new base" );
		report.check ( file.offset_of ( 0x20000004u, offset ) && file.byte ( offset ) == 5, L"HEX bytes follow the new base" );
		report.check ( file.entry == 0x200001A9u, L"HEX start address moves with the base" );

	}

	file.close ( );

}

void loader::raw_hex_record ( crash_bytes& out, uint32_t address, uint8_t type, const uint8_t* bytes, int32_t count ) {

	const char* digits = "0123456789ABCDEF";
	uint8_t line [ 64 ];
	int32_t used = 0;
	uint32_t sum = 0;

	line [ used++ ] = static_cast < uint8_t > ( count );
	line [ used++ ] = static_cast < uint8_t > ( address >> 8 );
	line [ used++ ] = static_cast < uint8_t > ( address );
	line [ used++ ] = type;

	for ( int32_t i = 0; i < count && used < 63; i++ )
		line [ used++ ] = bytes [ i ];

	for ( int32_t i = 0; i < used; i++ )
		sum += line [ i ];

	line [ used++ ] = static_cast < uint8_t > ( 0x100 - ( sum & 0xFF ) );
	out.u8 ( ':' );

	for ( int32_t i = 0; i < used; i++ ) {

		out.u8 ( static_cast < uint8_t > ( digits [ line [ i ] >> 4 ] ) );
		out.u8 ( static_cast < uint8_t > ( digits [ line [ i ] & 15 ] ) );

	}

	out.u8 ( '\n' );

}

void loader::raw_test_hex_detect ( crash_report& report ) {

	crash_bytes cortex;
	const uint8_t upper [ 2 ] = { 0x08, 0x00 };
	const uint8_t table [ 16 ] = { 0x00, 0x10, 0x00, 0x20, 0x41, 0x00, 0x00, 0x08, 0x41, 0x00, 0x00, 0x08, 0x41, 0x00, 0x00, 0x08 };
	const uint8_t code [ 8 ] = { 0x01, 0x20, 0x00, 0xF0, 0x01, 0xF8, 0x70, 0x47 };

	raw_hex_record ( cortex, 0, 4, upper, 2 );
	raw_hex_record ( cortex, 0, 0, table, 16 );
	raw_hex_record ( cortex, 0x40, 0, code, 8 );
	raw_hex_record ( cortex, 0, 1, nullptr, 0 );

	binary file;
	base::writer problem;

	if ( file.open_memory ( cortex.bytes.data ( ), cortex.bytes.size ( ), L"cortex.hex", problem ) ) {

		report.check ( file.type == format::INTEL_HEX && file.arch == machine::ARM && file.sections.count ( ) >= 2 && file.sections [ 0 ].type == kind::HEADER && file.sections [ 1 ].type == kind::CODE, L"Cortex-M HEX gets a header section so its first segment is code" );

		analysis::database* db = new analysis::database ( );

		db->build ( file, nullptr );
		report.check ( db->function_starting ( 0x08000040u ) >= 0 && db->is_start ( 0x08000042u ), L"first HEX segment is analyzed without Load as raw" );
		delete db;

	} else
		report.check ( false, L"Cortex-M HEX opens" );

	file.close ( );

	crash_bytes avr;
	uint8_t vectors [ 32 ];
	const uint8_t loop [ 2 ] = { 0xFF, 0xCF };

	for ( int32_t i = 0; i < 8; i++ ) {

		vectors [ i * 4 ] = 0x0C;
		vectors [ i * 4 + 1 ] = 0x94;
		vectors [ i * 4 + 2 ] = 0x34;
		vectors [ i * 4 + 3 ] = 0x00;

	}

	raw_hex_record ( avr, 0, 0, vectors, 32 );
	raw_hex_record ( avr, 0x68, 0, loop, 2 );
	raw_hex_record ( avr, 0, 1, nullptr, 0 );

	if ( file.open_memory ( avr.bytes.data ( ), avr.bytes.size ( ), L"avr.hex", problem ) ) {

		report.check ( file.arch == machine::AVR && file.sections.count ( ) >= 2 && file.sections [ 1 ].type == kind::CODE && crash_note_has ( file, L"AVR interrupt vector table" ), L"AVR HEX is recognized from its jmp vector table" );

		analysis::database* db = new analysis::database ( );

		db->build ( file, nullptr );
		report.check ( db->function_starting ( 0 ) >= 0 && db->is_start ( 0x68 ), L"AVR HEX is analyzed from its reset vector" );
		delete db;

	} else
		report.check ( false, L"AVR HEX opens" );

	file.close ( );

	crash_bytes plain;
	const uint8_t data [ 8 ] = { 1, 2, 3, 4, 5, 6, 7, 8 };

	raw_hex_record ( plain, 0x100, 0, data, 8 );
	raw_hex_record ( plain, 0, 1, nullptr, 0 );

	if ( file.open_memory ( plain.bytes.data ( ), plain.bytes.size ( ), L"plain.hex", problem ) )
		report.check ( file.arch == machine::UNKNOWN && file.sections.count ( ) == 2 && crash_note_has ( file, L"Choose one with Load as raw" ), L"HEX without a recognizable processor says so instead of silently skipping" );
	else
		report.check ( false, L"plain HEX opens" );

	file.close ( );

}

int32_t loader::raw_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"raw";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	raw_test_parse ( out );
	raw_test_reload ( out );
	raw_test_cortex ( out );
	raw_test_hex ( out );
	raw_test_hex_detect ( out );
	out.finish ( );

	return out.failures;

}
