#include "loader/core/notes/notes.h"
#include "loader/core/vdso/vdso.h"
#include "loader/core/disk/disk.h"
#include "loader/core/vectors/vectors.h"
#include "loader/crash/unwind/walk/walk.h"
#include "base/strings/strings.h"

const loader::core_signal loader::core_signals [ ] = {
	{ 1, L"SIGHUP", L"hangup" },
	{ 2, L"SIGINT", L"interrupt" },
	{ 3, L"SIGQUIT", L"quit" },
	{ 4, L"SIGILL", L"illegal instruction" },
	{ 5, L"SIGTRAP", L"trace or breakpoint trap" },
	{ 6, L"SIGABRT", L"aborted" },
	{ 7, L"SIGBUS", L"bus error" },
	{ 8, L"SIGFPE", L"arithmetic exception" },
	{ 9, L"SIGKILL", L"killed" },
	{ 10, L"SIGUSR1", L"user signal 1" },
	{ 11, L"SIGSEGV", L"segmentation fault" },
	{ 12, L"SIGUSR2", L"user signal 2" },
	{ 13, L"SIGPIPE", L"broken pipe" },
	{ 14, L"SIGALRM", L"alarm clock" },
	{ 15, L"SIGTERM", L"terminated" },
	{ 16, L"SIGSTKFLT", L"stack fault" },
	{ 17, L"SIGCHLD", L"child status changed" },
	{ 18, L"SIGCONT", L"continued" },
	{ 19, L"SIGSTOP", L"stopped" },
	{ 20, L"SIGTSTP", L"stopped from the terminal" },
	{ 21, L"SIGTTIN", L"background read from the terminal" },
	{ 22, L"SIGTTOU", L"background write to the terminal" },
	{ 23, L"SIGURG", L"urgent socket data" },
	{ 24, L"SIGXCPU", L"CPU time limit exceeded" },
	{ 25, L"SIGXFSZ", L"file size limit exceeded" },
	{ 26, L"SIGVTALRM", L"virtual timer expired" },
	{ 27, L"SIGPROF", L"profiling timer expired" },
	{ 28, L"SIGWINCH", L"window size changed" },
	{ 29, L"SIGIO", L"I/O possible" },
	{ 30, L"SIGPWR", L"power failure" },
	{ 31, L"SIGSYS", L"bad system call" }
};

const int32_t loader::core_signal_count = static_cast < int32_t > ( sizeof ( core_signals ) / sizeof ( core_signals [ 0 ] ) );

const loader::crash_layout loader::core_x64_layout [ ] = {
	{ L"rax", 80, 8, 0 }, { L"rbx", 40, 8, 0 }, { L"rcx", 88, 8, 0 }, { L"rdx", 96, 8, 0 },
	{ L"rsi", 104, 8, 0 }, { L"rdi", 112, 8, 0 }, { L"rbp", 32, 8, 0 }, { L"rsp", 152, 8, 2 },
	{ L"r8", 72, 8, 0 }, { L"r9", 64, 8, 0 }, { L"r10", 56, 8, 0 }, { L"r11", 48, 8, 0 },
	{ L"r12", 24, 8, 0 }, { L"r13", 16, 8, 0 }, { L"r14", 8, 8, 0 }, { L"r15", 0, 8, 0 },
	{ L"rip", 128, 8, 1 }, { L"eflags", 144, 8, 0 }, { L"orig_rax", 120, 8, 0 }, { L"fs_base", 168, 8, 0 }
};

const int32_t loader::core_x64_count = static_cast < int32_t > ( sizeof ( core_x64_layout ) / sizeof ( core_x64_layout [ 0 ] ) );

const loader::crash_layout loader::core_arm64_layout [ ] = {
	{ L"x0", 0, 8, 0 }, { L"x1", 8, 8, 0 }, { L"x2", 16, 8, 0 }, { L"x3", 24, 8, 0 },
	{ L"x4", 32, 8, 0 }, { L"x5", 40, 8, 0 }, { L"x6", 48, 8, 0 }, { L"x7", 56, 8, 0 },
	{ L"x8", 64, 8, 0 }, { L"x9", 72, 8, 0 }, { L"x10", 80, 8, 0 }, { L"x11", 88, 8, 0 },
	{ L"x12", 96, 8, 0 }, { L"x13", 104, 8, 0 }, { L"x14", 112, 8, 0 }, { L"x15", 120, 8, 0 },
	{ L"x16", 128, 8, 0 }, { L"x17", 136, 8, 0 }, { L"x18", 144, 8, 0 }, { L"x19", 152, 8, 0 },
	{ L"x20", 160, 8, 0 }, { L"x21", 168, 8, 0 }, { L"x22", 176, 8, 0 }, { L"x23", 184, 8, 0 },
	{ L"x24", 192, 8, 0 }, { L"x25", 200, 8, 0 }, { L"x26", 208, 8, 0 }, { L"x27", 216, 8, 0 },
	{ L"x28", 224, 8, 0 }, { L"fp", 232, 8, 0 }, { L"lr", 240, 8, 0 }, { L"sp", 248, 8, 2 },
	{ L"pc", 256, 8, 1 }, { L"pstate", 264, 8, 0 }
};

const int32_t loader::core_arm64_count = static_cast < int32_t > ( sizeof ( core_arm64_layout ) / sizeof ( core_arm64_layout [ 0 ] ) );

const loader::crash_layout loader::core_x86_layout [ ] = {
	{ L"eax", 24, 4, 0 }, { L"ebx", 0, 4, 0 }, { L"ecx", 4, 4, 0 }, { L"edx", 8, 4, 0 },
	{ L"esi", 12, 4, 0 }, { L"edi", 16, 4, 0 }, { L"ebp", 20, 4, 0 }, { L"esp", 60, 4, 2 },
	{ L"eip", 48, 4, 1 }, { L"eflags", 56, 4, 0 }, { L"orig_eax", 44, 4, 0 }
};

const int32_t loader::core_x86_count = static_cast < int32_t > ( sizeof ( core_x86_layout ) / sizeof ( core_x86_layout [ 0 ] ) );

const loader::crash_layout loader::core_arm_layout [ ] = {
	{ L"r0", 0, 4, 0 }, { L"r1", 4, 4, 0 }, { L"r2", 8, 4, 0 }, { L"r3", 12, 4, 0 },
	{ L"r4", 16, 4, 0 }, { L"r5", 20, 4, 0 }, { L"r6", 24, 4, 0 }, { L"r7", 28, 4, 0 },
	{ L"r8", 32, 4, 0 }, { L"r9", 36, 4, 0 }, { L"r10", 40, 4, 0 }, { L"r11", 44, 4, 0 },
	{ L"r12", 48, 4, 0 }, { L"sp", 52, 4, 2 }, { L"lr", 56, 4, 0 }, { L"pc", 60, 4, 1 },
	{ L"cpsr", 64, 4, 0 }
};

const int32_t loader::core_arm_count = static_cast < int32_t > ( sizeof ( core_arm_layout ) / sizeof ( core_arm_layout [ 0 ] ) );

const loader::core_signal* loader::core_signal_of ( int32_t number ) {

	for ( int32_t i = 0; i < core_signal_count; i++ ) {

		if ( core_signals [ i ].number == number )
			return &core_signals [ i ];

	}

	return nullptr;

}

void loader::core_copy_text ( const elf_reader& r, uint64_t at, uint64_t limit, base::text& out ) {

	wchar_t buffer [ 300 ];
	int32_t length = 0;

	for ( uint64_t i = 0; i < limit && length < 299 && at + i < r.size; i++ ) {

		uint8_t c = r.u8 ( at + i );

		if ( !c )
			break;

		buffer [ length++ ] = static_cast < wchar_t > ( c < 0x20 ? L' ' : c );

	}

	while ( length && buffer [ length - 1 ] == L' ' )
		length--;

	buffer [ length ] = 0;
	out.set ( buffer );

}

void loader::core_read_prstatus ( const elf_reader& r, uint64_t at, uint64_t size, uint16_t machine_code, crash_image& image ) {

	uint64_t registers = r.wide ? 112 : 72;

	if ( size < registers + 16 )
		return;

	crash_thread& item = image.threads.emplace ( );

	item.signal = static_cast < int16_t > ( r.u16 ( at + 12 ) );
	item.id = r.u32 ( at + ( r.wide ? 32 : 24 ) );

	const crash_layout* layout = nullptr;
	int32_t count = 0;

	switch ( machine_code ) {

		case 62:
			layout = core_x64_layout;
			count = core_x64_count;
			break;

		case 183:
			layout = core_arm64_layout;
			count = core_arm64_count;
			break;

		case 3:
			layout = core_x86_layout;
			count = core_x86_count;
			break;

		case 40:
			layout = core_arm_layout;
			count = core_arm_count;
			break;

		default:
			break;

	}

	if ( layout )
		crash_apply_layout ( image, item, layout, count, r.data + at + registers, size - registers, r.big );

	if ( machine_code == 40 )
		item.pc &= ~1ull;

}

void loader::core_read_prpsinfo ( const elf_reader& r, uint64_t at, uint64_t size, crash_image& image ) {

	uint64_t name = r.wide ? 40 : 28;

	if ( size < name + 96 )
		return;

	image.process_id = r.u32 ( at + ( r.wide ? 24 : 12 ) );
	image.parent_id = r.u32 ( at + ( r.wide ? 28 : 16 ) );
	core_copy_text ( r, at + name, 16, image.process );
	core_copy_text ( r, at + name + 16, 80, image.arguments );

}

void loader::core_read_auxv ( const elf_reader& r, uint64_t at, uint64_t size, crash_image& image ) {

	uint64_t step = r.wide ? 16 : 8;
	uint64_t half = r.wide ? 8 : 4;

	for ( uint64_t p = at; p + step <= at + size; p += step ) {

		uint64_t key = r.word ( p );
		uint64_t value = r.word ( p + half );

		if ( !key )
			break;

		if ( key == 9 )
			image.entry_point = value;
		else if ( key == 7 )
			image.interpreter = value;
		else if ( key == 6 )
			image.page_size = value;
		else if ( key == 33 )
			image.vdso = value;

	}

}

void loader::core_read_siginfo ( const elf_reader& r, uint64_t at, uint64_t size, crash_image& image ) {

	if ( size < 24 || image.has_signal )
		return;

	image.has_signal = true;
	image.code = r.u32 ( at );
	image.code_detail = r.u32 ( at + 8 );

	if ( image.code == 4 || image.code == 7 || image.code == 8 || image.code == 11 )
		image.fault_data = r.word ( at + ( r.wide ? 16 : 12 ) );

}

void loader::core_read_files ( const elf_reader& r, uint64_t at, uint64_t size, base::list < core_mapping >& out ) {

	uint64_t width = r.wide ? 8 : 4;

	if ( size < width * 2 )
		return;

	uint64_t count = r.word ( at );
	uint64_t page = r.word ( at + width );
	uint64_t table = at + width * 2;

	if ( count > 0x100000 || table + count * width * 3 > at + size )
		return;

	uint64_t text = table + count * width * 3;

	for ( uint64_t i = 0; i < count; i++ ) {

		core_mapping& item = out.emplace ( );
		uint64_t entry = table + i * width * 3;

		item.start = r.word ( entry );
		item.end = r.word ( entry + width );
		item.offset = r.word ( entry + width * 2 ) * page;

		uint64_t length = 0;

		while ( text + length < at + size && r.u8 ( text + length ) )
			length++;

		core_copy_text ( r, text, length, item.path );
		text += length + 1;

	}

}

void loader::core_walk_notes ( const elf_reader& r, uint64_t at, uint64_t size, uint16_t machine_code, crash_image& image, base::list < core_mapping >& files ) {

	uint64_t end = at + size;
	uint64_t p = at;

	if ( end > r.size || end < at )
		return;

	while ( p + 12 <= end ) {

		uint64_t name_size = r.u32 ( p );
		uint64_t data_size = r.u32 ( p + 4 );
		uint32_t type = r.u32 ( p + 8 );
		uint64_t name_at = p + 12;
		uint64_t data_at = name_at + ( ( name_size + 3 ) & ~3ull );
		uint64_t next = data_at + ( ( data_size + 3 ) & ~3ull );

		if ( name_size > 256 || data_at > end || data_size > end - data_at )
			break;

		bool core = name_size >= 4 && r.u8 ( name_at ) == 'C' && r.u8 ( name_at + 1 ) == 'O' && r.u8 ( name_at + 2 ) == 'R' && r.u8 ( name_at + 3 ) == 'E';
		bool linux_note = name_size >= 5 && r.u8 ( name_at ) == 'L' && r.u8 ( name_at + 1 ) == 'I' && r.u8 ( name_at + 2 ) == 'N' && r.u8 ( name_at + 3 ) == 'U' && r.u8 ( name_at + 4 ) == 'X';

		if ( ( core || linux_note ) && core_vector_note ( type ) )
			core_read_vectors ( r, data_at, data_size, type, machine_code, image );
		else if ( core ) {

			if ( type == core_prstatus )
				core_read_prstatus ( r, data_at, data_size, machine_code, image );
			else if ( type == core_prpsinfo )
				core_read_prpsinfo ( r, data_at, data_size, image );
			else if ( type == core_auxv )
				core_read_auxv ( r, data_at, data_size, image );
			else if ( type == core_siginfo )
				core_read_siginfo ( r, data_at, data_size, image );
			else if ( type == core_file )
				core_read_files ( r, data_at, data_size, files );

		}

		p = next;

	}

}

void loader::core_build_modules ( binary& file, crash_image& image, const base::list < core_mapping >& files ) {

	for ( const core_mapping& item : files ) {

		int32_t found = -1;

		for ( int32_t i = 0; i < image.modules.count ( ); i++ ) {

			if ( base::same_text ( image.modules [ static_cast < size_t > ( i ) ].path.get ( ), item.path.get ( ) ) )
				found = i;

		}

		if ( found < 0 ) {

			crash_module& made = image.modules.emplace ( );

			made.path = item.path;
			made.name.set ( crash_base_name ( item.path.get ( ) ) );
			made.base = item.start;
			made.size = item.end - item.start;
			found = image.modules.count ( ) - 1;

		}

		crash_module& owner = image.modules [ static_cast < size_t > ( found ) ];
		uint64_t top = base::max ( owner.base + owner.size, item.end );

		if ( item.start < owner.base )
			owner.base = item.start;

		owner.size = top - owner.base;

		if ( item.offset == 0 && item.start == owner.base )
			owner.mapped = true;

	}

	for ( const crash_module& item : image.modules )
		crash_add_label ( file, item.name.get ( ), item.base );

}

void loader::core_describe_signal ( const crash_image& image, base::writer& out ) {

	const core_signal* known = core_signal_of ( static_cast < int32_t > ( image.code ) );

	out.add ( L"Signal " ).number ( image.code );

	if ( known )
		out.add ( L" " ).add ( known->name ).add ( L", " ).add ( known->meaning );

	if ( image.code == 11 && ( image.code_detail == 1 || image.code_detail == 2 ) )
		out.add ( image.code_detail == 1 ? L" (SEGV_MAPERR, nothing mapped there)" : L" (SEGV_ACCERR, access not allowed)" );

	if ( image.code == 4 || image.code == 7 || image.code == 8 || image.code == 11 )
		out.add ( L" touching 0x" ).hex ( image.fault_data );

	out.add ( L", at " );
	crash_place ( image, image.fault_address, out );

	if ( crash_module_at ( image, image.fault_address ) >= 0 )
		out.add ( L" (0x" ).hex ( image.fault_address ).add ( L")" );

	out.add ( L" in thread " ).number ( image.fault_thread ).add ( L"." );

}

void loader::core_notes ( binary& file, const crash_image& image, int32_t segments ) {

	base::writer line;

	line.add ( L"Linux core dump" );

	if ( !image.process.empty ( ) )
		line.add ( L" of " ).add ( image.process.get ( ) );

	if ( image.process_id )
		line.add ( L" (process " ).number ( image.process_id ).add ( L")" );

	line.add ( L", " ).add ( file.machine_name ( ) ).add ( L", " ).number ( image.threads.count ( ) ).add ( image.threads.count ( ) == 1 ? L" thread, " : L" threads, " ).number ( image.modules.count ( ) ).add ( image.modules.count ( ) == 1 ? L" mapped file, " : L" mapped files, " ).number ( segments ).add ( L" memory segments with " ).grouped ( image.memory_bytes ).add ( L" bytes." );
	file.notes.emplace ( ).set ( line.text ( ) );
	line.clear ( );

	if ( image.has_signal || image.faulting >= 0 ) {

		core_describe_signal ( image, line );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );

	} else {

		file.notes.emplace ( ).set ( L"No signal recorded. The current address is the first thread's instruction pointer." );

	}

	if ( !image.arguments.empty ( ) ) {

		line.add ( L"Command line: " ).add ( image.arguments.get ( ) );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );

	}

	int32_t current = image.faulting >= 0 ? image.faulting : ( image.threads.empty ( ) ? -1 : 0 );

	if ( current >= 0 ) {

		const crash_thread& item = image.threads [ static_cast < size_t > ( current ) ];

		line.add ( image.faulting >= 0 ? L"Faulting thread " : L"Thread " ).number ( item.id );

		if ( item.context ) {

			line.add ( L" at " );
			crash_place ( image, item.pc, line );

		}

		line.add ( item.context ? L", registers:" : L" has no saved registers." );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );
		crash_register_notes ( file, image, current );

	}

	if ( image.threads.count ( ) > 1 ) {

		line.add ( L"Threads:" );

		for ( int32_t i = 0; i < image.threads.count ( ) && i < 12; i++ ) {

			const crash_thread& item = image.threads [ static_cast < size_t > ( i ) ];

			line.add ( i ? L", " : L" " ).number ( item.id );

			if ( item.context ) {

				line.add ( L" at " );
				crash_place ( image, item.pc, line );

			}

		}

		line.add ( image.threads.count ( ) > 12 ? L", ..." : L"." );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );

	}

	if ( image.entry_point ) {

		line.add ( L"Program entry " );
		crash_place ( image, image.entry_point, line );

		if ( image.interpreter )
			line.add ( L", interpreter loaded at 0x" ).hex ( image.interpreter );

		line.add ( L"." );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );

	}

	if ( !image.modules.empty ( ) ) {

		line.add ( L"Mapped files:" );

		for ( int32_t i = 0; i < image.modules.count ( ) && i < 16; i++ )
			line.add ( i ? L", " : L" " ).add ( image.modules [ static_cast < size_t > ( i ) ].name.get ( ) );

		line.add ( image.modules.count ( ) > 16 ? L", ..." : L"." );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );

	}

	crash_symbol_notes ( file, image );

}

bool loader::elf_core_parse ( binary& file, const elf_reader& r, uint64_t program_offset, uint16_t program_entry, uint16_t program_count, uint16_t machine_code ) {

	crash_image& image = crash_attach ( file );
	base::list < core_mapping > files;
	int32_t segments = 0;

	for ( uint16_t i = 0; i < program_count; i++ ) {

		uint64_t at = program_offset + static_cast < uint64_t > ( i ) * program_entry;
		uint32_t kind_code = r.u32 ( at );
		uint64_t offset = r.wide ? r.u64 ( at + 8 ) : r.u32 ( at + 4 );
		uint64_t filesz = r.wide ? r.u64 ( at + 32 ) : r.u32 ( at + 16 );

		if ( kind_code == 4 )
			core_walk_notes ( r, offset, filesz, machine_code, image, files );
		else if ( kind_code == 1 ) {

			segments++;

			if ( offset < r.size )
				image.memory_bytes += base::min ( filesz, r.size - offset );

		}

	}

	if ( !file.sections.empty ( ) ) {

		file.sections [ 0 ].size = 0;
		file.sections [ 0 ].raw = 0;

	}

	for ( int32_t i = 0; i < image.threads.count ( ); i++ ) {

		if ( image.faulting < 0 && image.threads [ static_cast < size_t > ( i ) ].signal )
			image.faulting = i;

	}

	if ( image.faulting < 0 && image.has_signal && !image.threads.empty ( ) )
		image.faulting = 0;

	if ( image.faulting >= 0 ) {

		const crash_thread& owner = image.threads [ static_cast < size_t > ( image.faulting ) ];

		image.fault_thread = owner.id;
		image.fault_address = owner.pc;

		if ( !image.has_signal ) {

			image.code = static_cast < uint32_t > ( owner.signal );
			image.has_signal = owner.signal != 0;

		}

	}

	core_build_modules ( file, image, files );
	core_vdso_module ( file, image );
	crash_name_sections ( file, image, true );
	core_kernel_pages ( file, image );
	core_load_modules ( file, image );

	if ( image.faulting >= 0 )
		file.entry = image.fault_address;
	else if ( !image.threads.empty ( ) )
		file.entry = image.threads [ 0 ].pc;

	int32_t owner = image.entry_point ? file.section_at ( image.entry_point ) : -1;

	bool named = false;

	for ( const symbol& item : file.functions )
		named = named || ( item.address == image.entry_point && !item.name.empty ( ) );

	if ( owner > 0 && !named && file.sections [ static_cast < size_t > ( owner ) ].type == kind::CODE && file.sections [ static_cast < size_t > ( owner ) ].raw ) {

		symbol& start = file.functions.emplace ( );

		start.name.set ( L"start" );
		start.address = image.entry_point;
		start.type = symbol_kind::ENTRY;

	}

	crash_sort_labels ( file );
	core_notes ( file, image, segments );
	crash_walk_all ( file );

	return true;

}