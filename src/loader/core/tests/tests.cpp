#include "loader/core/tests/tests.h"
#include "loader/core/notes/notes.h"
#include "analysis/database/database.h"
#include "base/strings/strings.h"

void loader::core_test_note ( crash_bytes& out, uint32_t type, const crash_bytes& data ) {

	out.u32 ( 5 );
	out.u32 ( data.bytes.size ( ) );
	out.u32 ( type );
	out.ascii ( "CORE", true );
	out.align ( 4 );
	out.raw ( data.bytes.data ( ), data.bytes.size ( ) );
	out.align ( 4 );

}

void loader::core_build ( crash_bytes& result, uint16_t machine_code, const crash_bytes& notes, const core_segment* segments, int32_t count ) {

	crash_bytes& out = result;
	uint64_t headers = 64 + static_cast < uint64_t > ( count + 1 ) * 56;
	uint64_t cursor = ( headers + notes.bytes.size ( ) + 0xFFF ) & ~0xFFFull;

	out.ascii ( "\x7F" "ELF", false );
	out.u8 ( 2 );
	out.u8 ( 1 );
	out.u8 ( 1 );
	out.zeros ( 9 );
	out.u16 ( 4 );
	out.u16 ( machine_code );
	out.u32 ( 1 );
	out.u64 ( 0 );
	out.u64 ( 64 );
	out.u64 ( 0 );
	out.u32 ( 0 );
	out.u16 ( 64 );
	out.u16 ( 56 );
	out.u16 ( static_cast < uint64_t > ( count + 1 ) );
	out.u16 ( 0 );
	out.u16 ( 0 );
	out.u16 ( 0 );

	out.u32 ( 4 );
	out.u32 ( 0 );
	out.u64 ( headers );
	out.u64 ( 0 );
	out.u64 ( 0 );
	out.u64 ( notes.bytes.size ( ) );
	out.u64 ( 0 );
	out.u64 ( 4 );

	for ( int32_t i = 0; i < count; i++ ) {

		out.u32 ( 1 );
		out.u32 ( segments [ i ].flags );
		out.u64 ( cursor );
		out.u64 ( segments [ i ].address );
		out.u64 ( 0 );
		out.u64 ( segments [ i ].size );
		out.u64 ( segments [ i ].size );
		out.u64 ( 0x1000 );
		cursor += segments [ i ].size;

	}

	out.raw ( notes.bytes.data ( ), notes.bytes.size ( ) );
	out.align ( 0x1000 );

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t start = out.at ( );

		out.zeros ( segments [ i ].size );

		for ( uint64_t k = 0; k < segments [ i ].count; k++ )
			out.bytes [ static_cast < size_t > ( start + k ) ] = segments [ i ].bytes [ k ];

	}

}

void loader::core_build_x64 ( crash_bytes& result ) {

	const uint8_t code [ ] = { 0xE8, 0x0B, 0x00, 0x00, 0x00, 0xF4, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xC7, 0x04, 0x25, 0x10, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0xC3 };
	const uint8_t library [ ] = { 0xC3 };
	crash_bytes notes;

	for ( int32_t t = 0; t < 2; t++ ) {

		crash_bytes status;

		status.zeros ( 336 );
		status.put32 ( 0, t ? 0 : 11 );
		status.bytes [ 12 ] = t ? 0 : 11;
		status.put32 ( 32, 100 + t );
		status.put64 ( 112 + 80, t ? 0 : 0x77 );
		status.put64 ( 112 + 128, t ? 0x7F0000000000ull : 0x400010ull );
		status.put64 ( 112 + 152, t ? 0x7FFD0400ull : 0x7FFD0800ull );
		core_test_note ( notes, core_prstatus, status );

	}

	crash_bytes info;

	info.zeros ( 136 );
	info.put32 ( 24, 100 );
	info.put32 ( 28, 1 );

	const char* name = "crash";
	const char* line = "./crash alpha ";

	for ( int32_t i = 0; name [ i ]; i++ )
		info.bytes [ static_cast < size_t > ( 40 + i ) ] = static_cast < uint8_t > ( name [ i ] );

	for ( int32_t i = 0; line [ i ]; i++ )
		info.bytes [ static_cast < size_t > ( 56 + i ) ] = static_cast < uint8_t > ( line [ i ] );

	core_test_note ( notes, core_prpsinfo, info );

	crash_bytes auxv;

	auxv.u64 ( 6 );
	auxv.u64 ( 0x1000 );
	auxv.u64 ( 9 );
	auxv.u64 ( 0x400000 );
	auxv.u64 ( 7 );
	auxv.u64 ( 0x7F0000000000ull );
	auxv.u64 ( 0 );
	auxv.u64 ( 0 );
	core_test_note ( notes, core_auxv, auxv );

	crash_bytes files;

	files.u64 ( 2 );
	files.u64 ( 0x1000 );
	files.u64 ( 0x400000 );
	files.u64 ( 0x401000 );
	files.u64 ( 0 );
	files.u64 ( 0x7F0000000000ull );
	files.u64 ( 0x7F0000001000ull );
	files.u64 ( 0 );
	files.ascii ( "/tmp/crash", true );
	files.ascii ( "/lib/libc.so.6", true );
	core_test_note ( notes, core_file, files );

	crash_bytes signal;

	signal.zeros ( 128 );
	signal.put32 ( 0, 11 );
	signal.put32 ( 8, 1 );
	signal.put64 ( 16, 0x10 );
	core_test_note ( notes, core_siginfo, signal );

	crash_bytes stopped;

	stopped.zeros ( 128 );
	stopped.put32 ( 0, 19 );
	core_test_note ( notes, core_siginfo, stopped );

	core_segment segments [ 3 ];

	segments [ 0 ].flags = 5;
	segments [ 0 ].address = 0x400000;
	segments [ 0 ].size = 0x1000;
	segments [ 0 ].bytes = code;
	segments [ 0 ].count = sizeof ( code );
	segments [ 1 ].flags = 6;
	segments [ 1 ].address = 0x7FFD0000ull;
	segments [ 1 ].size = 0x1000;
	segments [ 2 ].flags = 5;
	segments [ 2 ].address = 0x7F0000000000ull;
	segments [ 2 ].size = 0x1000;
	segments [ 2 ].bytes = library;
	segments [ 2 ].count = sizeof ( library );
	core_build ( result, 62, notes, segments, 3 );

}

void loader::core_build_arm64 ( crash_bytes& result ) {

	const uint8_t code [ ] = { 0x00, 0x00, 0x80, 0xD2, 0xC0, 0x03, 0x5F, 0xD6 };
	crash_bytes notes;
	crash_bytes status;

	status.zeros ( 392 );
	status.put32 ( 0, 6 );
	status.bytes [ 12 ] = 6;
	status.put32 ( 32, 300 );
	status.put64 ( 112, 0x55 );
	status.put64 ( 112 + 240, 0x400100 );
	status.put64 ( 112 + 248, 0x7FFFF000ull );
	status.put64 ( 112 + 256, 0x400004 );
	core_test_note ( notes, core_prstatus, status );

	core_segment segments [ 1 ];

	segments [ 0 ].flags = 5;
	segments [ 0 ].address = 0x400000;
	segments [ 0 ].size = 0x1000;
	segments [ 0 ].bytes = code;
	segments [ 0 ].count = sizeof ( code );
	core_build ( result, 183, notes, segments, 1 );

}

void loader::core_test_x64 ( crash_report& report ) {

	crash_bytes source;
	binary file;
	base::writer problem;

	core_build_x64 ( source );

	bool opened = file.open_memory ( source.bytes.data ( ), source.bytes.size ( ), L"test.core", problem );

	report.check ( opened && file.type == format::ELF64 && file.arch == machine::X64, L"x86-64 core opens as ELF64" );

	if ( !opened || !file.crash ) {

		report.check ( false, L"x86-64 core has crash data" );
		file.close ( );

		return;

	}

	const crash_image& image = *file.crash;
	const crash_register* rax = crash_register_named ( image, 0, L"rax" );
	int32_t code = crash_section_named ( file, L"crash" );
	uint64_t offset = 0;

	report.check ( image.threads.count ( ) == 2 && image.faulting == 0, L"two threads from NT_PRSTATUS" );
	report.check ( image.threads.count ( ) == 2 && image.threads [ 0 ].id == 100 && image.threads [ 0 ].signal == 11 && image.threads [ 1 ].id == 101, L"thread ids and signal" );
	report.check ( image.threads.count ( ) == 2 && image.threads [ 0 ].pc == 0x400010 && image.threads [ 0 ].sp == 0x7FFD0800ull, L"x86-64 pc and sp" );
	report.check ( rax && rax->value == 0x77, L"x86-64 rax" );
	report.check ( file.entry == 0x400010, L"current address is the faulting pc" );
	report.check ( base::same_text ( image.process.get ( ), L"crash" ) && base::same_text ( image.arguments.get ( ), L"./crash alpha" ) && image.process_id == 100, L"NT_PRPSINFO name, arguments and pid" );
	report.check ( image.entry_point == 0x400000 && image.interpreter == 0x7F0000000000ull && image.page_size == 0x1000, L"NT_AUXV entry, base and page size" );
	report.check ( image.modules.count ( ) == 2 && base::same_text ( image.modules [ 1 ].name.get ( ), L"libc.so.6" ), L"NT_FILE mapped files" );
	report.check ( image.has_signal && image.code == 11 && image.code_detail == 1 && image.fault_data == 0x10, L"NT_SIGINFO signal, code and address" );
	report.check ( crash_has_label ( file, L"crash", 0x400000 ) && crash_has_label ( file, L"libc_so_6", 0x7F0000000000ull ), L"mapped files label their bases" );
	report.check ( code > 0 && file.sections [ static_cast < size_t > ( code ) ].type == kind::CODE, L"program segment named and executable" );
	report.check ( crash_section_named ( file, L"libc.so.6" ) > 0 && crash_section_named ( file, L"stack 100" ) > 0, L"library and stack segments named" );
	report.check ( file.offset_of ( 0x400010, offset ) && file.byte ( offset ) == 0xC7, L"PT_LOAD bytes mapped" );
	report.check ( crash_has_function ( file, L"start", 0x400000 ), L"program entry from the aux vector" );
	report.check ( crash_note_has ( file, L"SIGSEGV" ) && crash_note_has ( file, L"SEGV_MAPERR" ) && crash_note_has ( file, L"touching 0x10" ), L"signal note" );
	report.check ( crash_note_has ( file, L"at crash+0x10" ), L"faulting file and offset" );
	report.check ( crash_note_has ( file, L"Command line: ./crash alpha" ), L"command line note" );
	report.check ( crash_note_has ( file, L"Linux core dump of crash (process 100)" ) && crash_note_has ( file, L"core file" ), L"summary notes" );
	report.check ( crash_note_has ( file, L"rip=0000000000400010" ), L"register note" );

	analysis::database* db = new analysis::database ( );

	db->build ( file, nullptr );
	report.check ( db->function_at ( 0x400000 ) >= 0 && db->is_start ( 0x400010 ) && db->is_start ( 0x40001B ), L"analysis decodes the core's code" );
	delete db;

	file.close ( );
	crash_damage ( source, L"damaged.core", report );

}

void loader::core_test_arm64 ( crash_report& report ) {

	crash_bytes source;
	binary file;
	base::writer problem;

	core_build_arm64 ( source );

	bool opened = file.open_memory ( source.bytes.data ( ), source.bytes.size ( ), L"arm.core", problem );

	report.check ( opened && file.type == format::ELF64 && file.arch == machine::ARM64 && file.crash, L"AArch64 core opens" );

	if ( opened && file.crash ) {

		const crash_image& image = *file.crash;
		const crash_register* x0 = crash_register_named ( image, 0, L"x0" );
		const crash_register* lr = crash_register_named ( image, 0, L"lr" );

		report.check ( image.threads.count ( ) == 1 && image.threads [ 0 ].pc == 0x400004 && image.threads [ 0 ].sp == 0x7FFFF000ull, L"AArch64 pc and sp" );
		report.check ( x0 && x0->value == 0x55 && lr && lr->value == 0x400100, L"AArch64 x0 and lr" );
		report.check ( file.entry == 0x400004 && image.code == 6, L"AArch64 entry and signal from NT_PRSTATUS" );
		report.check ( crash_note_has ( file, L"SIGABRT" ), L"AArch64 signal note" );

	}

	file.close ( );
	crash_damage ( source, L"damaged.core", report );

}

int32_t loader::core_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"core";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	core_test_x64 ( out );
	core_test_arm64 ( out );
	out.finish ( );

	return out.failures;

}
