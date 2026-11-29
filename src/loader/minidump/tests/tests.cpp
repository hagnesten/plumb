#include "loader/minidump/tests/tests.h"
#include "loader/minidump/reader/reader.h"
#include "analysis/database/database.h"
#include "base/strings/strings.h"

void loader::minidump_builder::start ( uint32_t count ) {

	slots = count;
	out.u32 ( minidump_signature );
	out.u32 ( 0xA793 );
	out.u32 ( count );
	out.u32 ( directory );
	out.u32 ( 0 );
	out.u32 ( 0x65000000u );
	out.u64 ( 0 );
	out.zeros ( static_cast < uint64_t > ( count ) * 12 );

}

void loader::minidump_builder::begin ( uint32_t type ) {

	out.align ( 4 );
	open_at = out.at ( );
	out.put32 ( directory + used * 12, type );
	out.put32 ( directory + used * 12 + 8, open_at );

}

void loader::minidump_builder::end ( ) {

	out.put32 ( directory + used * 12 + 4, out.at ( ) - open_at );
	used++;

}

uint32_t loader::minidump_builder::string ( const wchar_t* text ) {

	out.align ( 4 );

	uint32_t at = out.at ( );
	uint32_t length = 0;

	while ( text [ length ] )
		length++;

	out.u32 ( length * 2 );
	out.utf16 ( text );
	out.u16 ( 0 );

	return at;

}

void loader::minidump_test_context ( crash_bytes& out, uint16_t architecture, uint64_t pc, uint64_t sp, uint64_t first ) {

	uint32_t start = out.at ( );

	if ( architecture == 9 ) {

		out.zeros ( 1232 );
		out.put64 ( start + 120, first );
		out.put64 ( start + 152, sp );
		out.put64 ( start + 248, pc );
		out.put32 ( start + 68, 0x10246 );

	} else if ( architecture == 0 ) {

		out.zeros ( 716 );
		out.put32 ( start + 176, static_cast < uint32_t > ( first ) );
		out.put32 ( start + 196, static_cast < uint32_t > ( sp ) );
		out.put32 ( start + 184, static_cast < uint32_t > ( pc ) );

	} else if ( architecture == 12 ) {

		out.zeros ( 912 );
		out.put64 ( start + 8, first );
		out.put64 ( start + 256, sp );
		out.put64 ( start + 264, pc );

	} else {

		out.zeros ( 416 );
		out.put32 ( start + 4, static_cast < uint32_t > ( first ) );
		out.put32 ( start + 56, static_cast < uint32_t > ( sp ) );
		out.put32 ( start + 64, static_cast < uint32_t > ( pc ) );

	}

}

void loader::minidump_test_image ( crash_bytes& out ) {

	uint32_t start = out.at ( );

	out.zeros ( 0x1000 );
	out.bytes [ start ] = 'M';
	out.bytes [ start + 1 ] = 'Z';
	out.put32 ( start + 0x3C, 0x80 );
	out.put32 ( start + 0x80, 0x00004550u );

	uint32_t file_header = start + 0x84;
	uint32_t optional = file_header + 20;

	out.put32 ( file_header, 0x00018664u );
	out.put32 ( file_header + 4, 0x64000000u );
	out.put32 ( file_header + 16, 0x002200F0u );
	out.put32 ( optional, 0x20B );
	out.put32 ( optional + 16, 0x1000 );
	out.put64 ( optional + 24, 0x140000000ull );
	out.put32 ( optional + 56, 0x3000 );
	out.put32 ( optional + 60, 0x400 );
	out.put32 ( optional + 68, 3 );
	out.put32 ( optional + 108, 16 );
	out.put32 ( optional + 112, 0x200 );
	out.put32 ( optional + 116, 0x80 );
	out.put32 ( optional + 120, 0x300 );
	out.put32 ( optional + 124, 0x28 );

	uint32_t table = optional + 0xF0;

	out.bytes [ table ] = '.';
	out.bytes [ table + 1 ] = 't';
	out.bytes [ table + 2 ] = 'e';
	out.bytes [ table + 3 ] = 'x';
	out.bytes [ table + 4 ] = 't';
	out.put32 ( table + 8, 0x1000 );
	out.put32 ( table + 12, 0x1000 );
	out.put32 ( table + 16, 0x1000 );
	out.put32 ( table + 20, 0x400 );
	out.put32 ( table + 36, 0x60000020u );

	out.put32 ( start + 0x200 + 12, 0x260 );
	out.put32 ( start + 0x200 + 16, 1 );
	out.put32 ( start + 0x200 + 20, 1 );
	out.put32 ( start + 0x200 + 24, 1 );
	out.put32 ( start + 0x200 + 28, 0x240 );
	out.put32 ( start + 0x200 + 32, 0x248 );
	out.put32 ( start + 0x200 + 36, 0x24C );
	out.put32 ( start + 0x240, 0x1010 );
	out.put32 ( start + 0x248, 0x250 );

	const char* exported = "crash_here";
	const char* image = "app.exe";
	const char* library = "ntdll.dll";
	const char* function = "RtlExitUserProcess";

	for ( uint32_t i = 0; exported [ i ]; i++ )
		out.bytes [ start + 0x250 + i ] = static_cast < uint8_t > ( exported [ i ] );

	for ( uint32_t i = 0; image [ i ]; i++ )
		out.bytes [ start + 0x260 + i ] = static_cast < uint8_t > ( image [ i ] );

	out.put32 ( start + 0x300, 0x340 );
	out.put32 ( start + 0x300 + 12, 0x380 );
	out.put32 ( start + 0x300 + 16, 0x360 );
	out.put64 ( start + 0x340, 0x390 );
	out.put64 ( start + 0x360, 0x7FFA00001000ull );

	for ( uint32_t i = 0; library [ i ]; i++ )
		out.bytes [ start + 0x380 + i ] = static_cast < uint8_t > ( library [ i ] );

	out.put32 ( start + 0x390, 5 );

	for ( uint32_t i = 0; function [ i ]; i++ )
		out.bytes [ start + 0x392 + i ] = static_cast < uint8_t > ( function [ i ] );

}

void loader::minidump_build_full ( crash_bytes& result ) {

	minidump_builder b;
	const uint8_t code [ ] = { 0x48, 0x83, 0xEC, 0x28, 0xE8, 0x07, 0x00, 0x00, 0x00, 0x48, 0x83, 0xC4, 0x28, 0xC3, 0xCC, 0xCC, 0xC7, 0x04, 0x25, 0x10, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0xC3 };

	b.start ( 10 );

	uint32_t app_name = b.string ( L"C:\\app\\app.exe" );
	uint32_t ntdll_name = b.string ( L"C:\\Windows\\System32\\ntdll.dll" );
	uint32_t old_name = b.string ( L"C:\\app\\old.dll" );
	uint32_t file_type = b.string ( L"File" );
	uint32_t event_type = b.string ( L"Event" );

	b.out.align ( 4 );

	uint32_t codeview = b.out.at ( );

	b.out.u32 ( 0x53445352u );

	for ( int32_t g = 0; g < 16; g++ )
		b.out.u8 ( 0x10 + g );

	b.out.u32 ( 3 );
	b.out.ascii ( "C:\\build\\app.pdb", true );

	uint32_t codeview_size = b.out.at ( ) - codeview;

	b.out.align ( 16 );

	uint32_t list_context = b.out.at ( );

	minidump_test_context ( b.out, 9, 0x7FFA00001234ull, 0x7FFE1E00ull, 0 );

	uint32_t other_context = b.out.at ( );

	minidump_test_context ( b.out, 9, 0x7FFA00001000ull, 0x7FFE0F00ull, 7 );

	uint32_t fault_context = b.out.at ( );

	minidump_test_context ( b.out, 9, 0x140001010ull, 0x7FFE1F00ull, 0x1234 );

	b.begin ( minidump_system_info );
	b.out.u16 ( 9 );
	b.out.u16 ( 6 );
	b.out.u16 ( 0 );
	b.out.u8 ( 8 );
	b.out.u8 ( 1 );
	b.out.u32 ( 10 );
	b.out.u32 ( 0 );
	b.out.u32 ( 19045 );
	b.out.u32 ( 2 );
	b.out.u32 ( 0 );
	b.out.zeros ( 28 );
	b.end ( );

	b.begin ( minidump_module_list );
	b.out.u32 ( 2 );

	for ( int32_t m = 0; m < 2; m++ ) {

		b.out.u64 ( m ? 0x7FFA00000000ull : 0x140000000ull );
		b.out.u32 ( m ? 0x2000 : 0x3000 );
		b.out.u32 ( 0 );
		b.out.u32 ( 0x64000000u + static_cast < uint32_t > ( m ) );
		b.out.u32 ( m ? ntdll_name : app_name );
		b.out.u32 ( 0xFEEF04BDu );
		b.out.u32 ( 0x10000 );
		b.out.u32 ( 0x00010002u );
		b.out.u32 ( 0x00030004u );
		b.out.zeros ( 36 );
		b.out.u32 ( m ? 0 : codeview_size );
		b.out.u32 ( m ? 0 : codeview );
		b.out.zeros ( 24 );

	}

	b.end ( );

	b.begin ( minidump_unloaded_list );
	b.out.u32 ( 12 );
	b.out.u32 ( 24 );
	b.out.u32 ( 1 );
	b.out.u64 ( 0x180000000ull );
	b.out.u32 ( 0x1000 );
	b.out.u32 ( 0 );
	b.out.u32 ( 0 );
	b.out.u32 ( old_name );
	b.end ( );

	b.begin ( minidump_thread_list );
	b.out.u32 ( 2 );

	for ( int32_t t = 0; t < 2; t++ ) {

		b.out.u32 ( t ? 0x222 : 0x111 );
		b.out.u32 ( 0 );
		b.out.u32 ( 0x20 );
		b.out.u32 ( 0 );
		b.out.u64 ( 0x7FF000000000ull + static_cast < uint64_t > ( t ) * 0x2000 );
		b.out.u64 ( t ? 0x7FFE0000ull : 0x7FFE1000ull );
		b.out.u32 ( 0x1000 );
		b.out.u32 ( 0 );
		b.out.u32 ( 1232 );
		b.out.u32 ( t ? other_context : list_context );

	}

	b.end ( );

	b.begin ( minidump_exception );
	b.out.u32 ( 0x111 );
	b.out.u32 ( 0 );
	b.out.u32 ( 0xC0000005u );
	b.out.u32 ( 0 );
	b.out.u64 ( 0 );
	b.out.u64 ( 0x140001010ull );
	b.out.u32 ( 2 );
	b.out.u32 ( 0 );
	b.out.u64 ( 1 );
	b.out.u64 ( 0x10 );
	b.out.zeros ( 13 * 8 );
	b.out.u32 ( 1232 );
	b.out.u32 ( fault_context );
	b.end ( );

	b.begin ( minidump_misc_info );
	b.out.u32 ( 24 );
	b.out.u32 ( 3 );
	b.out.u32 ( 4242 );
	b.out.u32 ( 0x60000000u );
	b.out.u32 ( 0 );
	b.out.u32 ( 0 );
	b.end ( );

	b.begin ( minidump_handle_data );
	b.out.u32 ( 16 );
	b.out.u32 ( 32 );
	b.out.u32 ( 3 );
	b.out.u32 ( 0 );

	for ( int32_t h = 0; h < 3; h++ ) {

		b.out.u64 ( 4 + static_cast < uint64_t > ( h ) * 4 );
		b.out.u32 ( h == 1 ? event_type : file_type );
		b.out.zeros ( 20 );

	}

	b.end ( );

	b.begin ( minidump_comment_w );
	b.out.utf16 ( L"test dump" );
	b.end ( );

	b.begin ( minidump_memory_info_list );
	b.out.u32 ( 16 );
	b.out.u32 ( 48 );
	b.out.u64 ( 3 );

	const uint64_t region_base [ 3 ] = { 0x140000000ull, 0x140001000ull, 0x7FFE0000ull };
	const uint64_t region_size [ 3 ] = { 0x1000, 0x1000, 0x2000 };
	const uint32_t region_protect [ 3 ] = { 0x02, 0x20, 0x04 };

	for ( int32_t i = 0; i < 3; i++ ) {

		b.out.u64 ( region_base [ i ] );
		b.out.u64 ( region_base [ i ] );
		b.out.u32 ( region_protect [ i ] );
		b.out.u32 ( 0 );
		b.out.u64 ( region_size [ i ] );
		b.out.u32 ( 0x1000 );
		b.out.u32 ( region_protect [ i ] );
		b.out.u32 ( i == 2 ? 0x20000u : 0x1000000u );
		b.out.u32 ( 0 );

	}

	b.end ( );

	b.begin ( minidump_memory64_list );
	b.out.u64 ( 3 );

	uint32_t base_slot = b.out.at ( );

	b.out.u64 ( 0 );

	for ( int32_t i = 0; i < 3; i++ ) {

		b.out.u64 ( region_base [ i ] );
		b.out.u64 ( region_size [ i ] );

	}

	b.end ( );
	b.out.align ( 16 );
	b.out.put64 ( base_slot, b.out.at ( ) );
	minidump_test_image ( b.out );

	uint32_t text = b.out.at ( );

	b.out.zeros ( 0x1000 );

	for ( uint32_t i = 0; i < sizeof ( code ); i++ )
		b.out.bytes [ text + i ] = code [ i ];

	b.out.zeros ( 0x2000 );
	result.bytes = base::move ( b.out.bytes );

}

void loader::minidump_build_small ( crash_bytes& result, uint16_t architecture, uint64_t pc, uint64_t sp ) {

	minidump_builder b;

	b.start ( 3 );
	b.out.align ( 16 );

	uint32_t context = b.out.at ( );

	minidump_test_context ( b.out, architecture, pc, sp, 0x55 );

	uint32_t context_size = b.out.at ( ) - context;

	b.begin ( minidump_system_info );
	b.out.u16 ( architecture );
	b.out.zeros ( 54 );
	b.end ( );

	b.begin ( minidump_thread_list );
	b.out.u32 ( 1 );
	b.out.u32 ( 0x42 );
	b.out.zeros ( 20 );
	b.out.u64 ( sp & ~0xFFFull );
	b.out.u32 ( 0x1000 );
	b.out.u32 ( 0 );
	b.out.u32 ( context_size );
	b.out.u32 ( context );
	b.end ( );

	b.begin ( minidump_memory_list );
	b.out.u32 ( 1 );
	b.out.u64 ( pc & ~0xFFFull );

	uint32_t descriptor = b.out.at ( );

	b.out.u32 ( 0x1000 );
	b.out.u32 ( 0 );
	b.end ( );
	b.out.align ( 16 );
	b.out.put32 ( descriptor + 4, b.out.at ( ) );
	b.out.zeros ( 0x1000 );
	result.bytes = base::move ( b.out.bytes );

}

void loader::minidump_test_full ( crash_report& report ) {

	crash_bytes source;
	binary file;
	base::writer problem;

	minidump_build_full ( source );

	bool opened = file.open_memory ( source.bytes.data ( ), source.bytes.size ( ), L"test.dmp", problem );

	report.check ( opened, L"full minidump opens" );

	if ( !opened || !file.crash ) {

		file.close ( );

		return;

	}

	const crash_image& image = *file.crash;
	const crash_register* rax = crash_register_named ( image, 0, L"rax" );
	int32_t text = crash_section_named ( file, L"app.exe .text" );
	uint64_t offset = 0;

	report.check ( file.type == format::MINIDUMP, L"format is minidump" );
	report.check ( file.arch == machine::X64 && file.wide ( ), L"system info gives x86-64" );
	report.check ( image.threads.count ( ) == 2 && image.faulting == 0, L"two threads, the first one faulting" );
	report.check ( image.threads.count ( ) == 2 && image.threads [ 0 ].pc == 0x140001010ull && image.threads [ 0 ].sp == 0x7FFE1F00ull, L"faulting thread uses the exception context" );
	report.check ( image.threads.count ( ) == 2 && image.threads [ 1 ].pc == 0x7FFA00001000ull, L"second thread context" );
	report.check ( rax && rax->value == 0x1234, L"rax from the exception context" );
	report.check ( file.entry == 0x140001010ull, L"current address is the faulting instruction" );
	report.check ( image.code == 0xC0000005u && image.code_detail == 1 && image.fault_data == 0x10, L"access violation writing 0x10" );
	report.check ( image.modules.count ( ) == 3 && image.modules [ 2 ].unloaded && base::same_text ( image.modules [ 2 ].name.get ( ), L"old.dll" ), L"unloaded module listed" );
	report.check ( image.modules.count ( ) == 3 && image.modules [ 0 ].codeview && image.modules [ 0 ].age == 3 && image.modules [ 0 ].guid [ 0 ] == 0x10 && base::same_text ( file.debug_path.get ( ), L"C:\\build\\app.pdb" ), L"CodeView record of the main module" );
	report.check ( image.modules.count ( ) == 3 && image.modules [ 0 ].version_high == 0x00010002u, L"module version" );
	report.check ( file.base == 0x140000000ull, L"base is the main module" );
	report.check ( file.sections.count ( ) == 4, L"header plus three memory sections" );
	report.check ( text > 0 && file.sections [ static_cast < size_t > ( text ) ].type == kind::CODE && file.sections [ static_cast < size_t > ( text ) ].execute, L"text section is executable code" );
	report.check ( crash_section_named ( file, L"stack 111" ) > 0, L"stack section named after its thread" );
	report.check ( crash_section_named ( file, L"app.exe" ) > 0 && file.sections [ static_cast < size_t > ( crash_section_named ( file, L"app.exe" ) ) ].type == kind::CONSTANT, L"header page is read-only data" );
	report.check ( file.offset_of ( 0x140001010ull, offset ) && file.byte ( offset ) == 0xC7, L"memory maps through to the dump bytes" );
	report.check ( crash_has_function ( file, L"start", 0x140001000ull ), L"entry point from the in-memory PE header" );
	report.check ( crash_has_function ( file, L"crash_here", 0x140001010ull ), L"export from the in-memory PE header" );
	report.check ( file.imports.count ( ) == 1 && file.imports [ 0 ].slot == 0x140000360ull && base::same_text ( file.imports [ 0 ].name.get ( ), L"RtlExitUserProcess" ), L"imports from the in-memory PE header" );
	report.check ( crash_has_label ( file, L"ntdll.dll", 0x7FFA00000000ull ), L"module name labels its base" );
	report.check ( crash_note_has ( file, L"EXCEPTION_ACCESS_VIOLATION" ) && crash_note_has ( file, L"writing 0x10" ), L"exception note" );
	report.check ( crash_note_has ( file, L"at app.exe+0x1010" ), L"faulting module and offset" );
	report.check ( crash_note_has ( file, L"2 threads" ) && crash_note_has ( file, L"process 4242" ), L"summary note" );
	report.check ( crash_note_has ( file, L"Handles: 3 (File 2, Event 1)" ), L"handle summary" );
	report.check ( crash_note_has ( file, L"Comment: test dump" ), L"comment stream" );
	report.check ( crash_note_has ( file, L"Unloaded modules: old.dll" ), L"unloaded module note" );
	report.check ( crash_note_has ( file, L"Windows 10.0.19045, 8 processors" ), L"system note" );
	report.check ( crash_note_has ( file, L"rip=0000000140001010" ), L"register note" );

	analysis::database* db = new analysis::database ( );

	db->build ( file, nullptr );
	report.check ( db->function_at ( 0x140001000ull ) >= 0 && db->is_start ( 0x140001010ull ) && db->is_start ( 0x14000101Bull ), L"analysis decodes the dumped image" );
	delete db;

	file.close ( );
	crash_damage ( source, L"damaged.dmp", report );

}

void loader::minidump_test_small ( crash_report& report ) {

	const uint16_t architectures [ 4 ] = { 0, 12, 5, 9 };
	const machine expected [ 4 ] = { machine::X86, machine::ARM64, machine::ARM, machine::X64 };
	const uint64_t pcs [ 4 ] = { 0x401010ull, 0x140002004ull, 0x10204ull, 0x7FF600001000ull };
	const wchar_t* first [ 4 ] = { L"eax", L"x0", L"r0", L"rax" };

	for ( int32_t i = 0; i < 4; i++ ) {

		crash_bytes source;
		binary file;
		base::writer problem;

		minidump_build_small ( source, architectures [ i ], pcs [ i ], 0x20000 );

		bool opened = file.open_memory ( source.bytes.data ( ), source.bytes.size ( ), L"small.dmp", problem );

		report.check ( opened && file.type == format::MINIDUMP && file.arch == expected [ i ], L"small minidump architecture" );

		if ( opened && file.crash ) {

			const crash_register* value = crash_register_named ( *file.crash, 0, first [ i ] );
			uint64_t offset = 0;

			report.check ( file.entry == pcs [ i ], L"small minidump entry is the thread pc" );
			report.check ( value && value->value == 0x55, L"small minidump first register" );
			report.check ( file.crash->threads.count ( ) == 1 && file.crash->threads [ 0 ].sp == 0x20000, L"small minidump stack pointer" );
			report.check ( file.offset_of ( pcs [ i ] & ~0xFFFull, offset ) && file.sections.count ( ) == 2, L"memory list range mapped" );
			report.check ( crash_note_has ( file, L"No exception record" ), L"no exception note" );

		}

		file.close ( );

	}

}

int32_t loader::minidump_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"minidump";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	minidump_test_full ( out );
	minidump_test_small ( out );
	out.finish ( );

	return out.failures;

}
