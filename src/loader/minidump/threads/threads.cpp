#include "loader/minidump/threads/threads.h"
#include "loader/minidump/vectors/vectors.h"

const loader::crash_layout loader::minidump_x64_layout [ ] = {
	{ L"rax", 120, 8, 0 }, { L"rbx", 144, 8, 0 }, { L"rcx", 128, 8, 0 }, { L"rdx", 136, 8, 0 },
	{ L"rsi", 168, 8, 0 }, { L"rdi", 176, 8, 0 }, { L"rbp", 160, 8, 0 }, { L"rsp", 152, 8, 2 },
	{ L"r8", 184, 8, 0 }, { L"r9", 192, 8, 0 }, { L"r10", 200, 8, 0 }, { L"r11", 208, 8, 0 },
	{ L"r12", 216, 8, 0 }, { L"r13", 224, 8, 0 }, { L"r14", 232, 8, 0 }, { L"r15", 240, 8, 0 },
	{ L"rip", 248, 8, 1 }, { L"eflags", 68, 4, 0 }, { L"cs", 56, 2, 0 }, { L"ss", 66, 2, 0 }
};

const int32_t loader::minidump_x64_count = static_cast < int32_t > ( sizeof ( minidump_x64_layout ) / sizeof ( minidump_x64_layout [ 0 ] ) );

const loader::crash_layout loader::minidump_x86_layout [ ] = {
	{ L"eax", 176, 4, 0 }, { L"ebx", 164, 4, 0 }, { L"ecx", 172, 4, 0 }, { L"edx", 168, 4, 0 },
	{ L"esi", 160, 4, 0 }, { L"edi", 156, 4, 0 }, { L"ebp", 180, 4, 0 }, { L"esp", 196, 4, 2 },
	{ L"eip", 184, 4, 1 }, { L"eflags", 192, 4, 0 }, { L"cs", 188, 2, 0 }, { L"ss", 200, 2, 0 }
};

const int32_t loader::minidump_x86_count = static_cast < int32_t > ( sizeof ( minidump_x86_layout ) / sizeof ( minidump_x86_layout [ 0 ] ) );

const loader::crash_layout loader::minidump_arm64_layout [ ] = {
	{ L"x0", 8, 8, 0 }, { L"x1", 16, 8, 0 }, { L"x2", 24, 8, 0 }, { L"x3", 32, 8, 0 },
	{ L"x4", 40, 8, 0 }, { L"x5", 48, 8, 0 }, { L"x6", 56, 8, 0 }, { L"x7", 64, 8, 0 },
	{ L"x8", 72, 8, 0 }, { L"x9", 80, 8, 0 }, { L"x10", 88, 8, 0 }, { L"x11", 96, 8, 0 },
	{ L"x12", 104, 8, 0 }, { L"x13", 112, 8, 0 }, { L"x14", 120, 8, 0 }, { L"x15", 128, 8, 0 },
	{ L"x16", 136, 8, 0 }, { L"x17", 144, 8, 0 }, { L"x18", 152, 8, 0 }, { L"x19", 160, 8, 0 },
	{ L"x20", 168, 8, 0 }, { L"x21", 176, 8, 0 }, { L"x22", 184, 8, 0 }, { L"x23", 192, 8, 0 },
	{ L"x24", 200, 8, 0 }, { L"x25", 208, 8, 0 }, { L"x26", 216, 8, 0 }, { L"x27", 224, 8, 0 },
	{ L"x28", 232, 8, 0 }, { L"fp", 240, 8, 0 }, { L"lr", 248, 8, 0 }, { L"sp", 256, 8, 2 },
	{ L"pc", 264, 8, 1 }, { L"cpsr", 4, 4, 0 }
};

const int32_t loader::minidump_arm64_count = static_cast < int32_t > ( sizeof ( minidump_arm64_layout ) / sizeof ( minidump_arm64_layout [ 0 ] ) );

const loader::crash_layout loader::minidump_arm_layout [ ] = {
	{ L"r0", 4, 4, 0 }, { L"r1", 8, 4, 0 }, { L"r2", 12, 4, 0 }, { L"r3", 16, 4, 0 },
	{ L"r4", 20, 4, 0 }, { L"r5", 24, 4, 0 }, { L"r6", 28, 4, 0 }, { L"r7", 32, 4, 0 },
	{ L"r8", 36, 4, 0 }, { L"r9", 40, 4, 0 }, { L"r10", 44, 4, 0 }, { L"r11", 48, 4, 0 },
	{ L"r12", 52, 4, 0 }, { L"sp", 56, 4, 2 }, { L"lr", 60, 4, 0 }, { L"pc", 64, 4, 1 },
	{ L"cpsr", 68, 4, 0 }
};

const int32_t loader::minidump_arm_count = static_cast < int32_t > ( sizeof ( minidump_arm_layout ) / sizeof ( minidump_arm_layout [ 0 ] ) );

bool loader::minidump_read_context ( const minidump_reader& r, machine arch, uint32_t size, uint32_t at, crash_image& image, crash_thread& thread ) {

	if ( !size || !r.fits ( at, size ) )
		return false;

	const crash_layout* layout = nullptr;
	int32_t count = 0;

	switch ( arch ) {

		case machine::X64:
			layout = minidump_x64_layout;
			count = minidump_x64_count;
			break;

		case machine::X86:
			layout = minidump_x86_layout;
			count = minidump_x86_count;
			break;

		case machine::ARM64:
			layout = minidump_arm64_layout;
			count = minidump_arm64_count;
			break;

		case machine::ARM:
			layout = minidump_arm_layout;
			count = minidump_arm_count;
			break;

		default:
			return false;

	}

	crash_apply_layout ( image, thread, layout, count, r.data + at, size, false );
	minidump_read_vectors ( r, arch, size, at, image, thread );

	if ( arch == machine::ARM )
		thread.pc &= ~1ull;

	return thread.context;

}

void loader::minidump_read_threads ( const minidump_reader& r, machine arch, crash_image& image ) {

	const minidump_stream* list = r.find ( minidump_thread_list );
	uint64_t step = 48;

	if ( !list ) {

		list = r.find ( minidump_thread_ex_list );
		step = 64;

	}

	if ( !list || list->size < 4 )
		return;

	uint32_t count = r.u32 ( list->at );

	for ( uint32_t i = 0; i < count && i < 65536; i++ ) {

		uint64_t at = static_cast < uint64_t > ( list->at ) + 4 + static_cast < uint64_t > ( i ) * step;

		if ( at + step > static_cast < uint64_t > ( list->at ) + list->size || !r.fits ( at, step ) )
			break;

		crash_thread& item = image.threads.emplace ( );

		item.id = r.u32 ( at );
		item.suspend = r.u32 ( at + 4 );
		item.priority = r.u32 ( at + 12 );
		item.teb = r.u64 ( at + 16 );
		item.stack = r.u64 ( at + 24 );
		item.stack_size = r.u32 ( at + 32 );
		item.first = image.registers.count ( );
		minidump_read_context ( r, arch, r.u32 ( at + 40 ), r.u32 ( at + 44 ), image, item );

	}

}
