#include "loader/crash/checks/checks.h"
#include "loader/minidump/reader/reader.h"
#include "loader/core/notes/notes.h"
#include "loader/crash/unwind/cfi/cfi.h"
#include "loader/crash/unwind/walk/walk.h"
#include "loader/crash/splice/splice.h"
#include "analysis/database/database.h"
#include "base/strings/strings.h"

void loader::crash_check_dump ( crash_bytes& result, uint16_t architecture, const crash_bytes& context, const crash_check_range* ranges, int32_t range_count, const crash_check_module* modules, int32_t module_count ) {

	minidump_builder b;
	uint32_t names [ 8 ] = { };

	b.start ( module_count ? 4 : 3 );

	for ( int32_t m = 0; m < module_count && m < 8; m++ )
		names [ m ] = b.string ( modules [ m ].name );

	b.out.align ( 16 );

	uint32_t context_at = b.out.at ( );

	b.out.raw ( context.bytes.data ( ), context.bytes.size ( ) );

	b.begin ( minidump_system_info );
	b.out.u16 ( architecture );
	b.out.zeros ( 54 );
	b.end ( );

	if ( module_count ) {

		b.begin ( minidump_module_list );
		b.out.u32 ( static_cast < uint64_t > ( module_count ) );

		for ( int32_t m = 0; m < module_count && m < 8; m++ ) {

			b.out.u64 ( modules [ m ].base );
			b.out.u32 ( modules [ m ].size );
			b.out.u32 ( 0 );
			b.out.u32 ( 0 );
			b.out.u32 ( names [ m ] );
			b.out.zeros ( 84 );

		}

		b.end ( );

	}

	b.begin ( minidump_thread_list );
	b.out.u32 ( 1 );
	b.out.u32 ( 0x42 );
	b.out.zeros ( 20 );
	b.out.zeros ( 16 );
	b.out.u32 ( context.bytes.size ( ) );
	b.out.u32 ( context_at );
	b.end ( );

	b.begin ( minidump_memory64_list );
	b.out.u64 ( static_cast < uint64_t > ( range_count ) );

	uint32_t base_slot = b.out.at ( );

	b.out.u64 ( 0 );

	for ( int32_t i = 0; i < range_count; i++ ) {

		b.out.u64 ( ranges [ i ].address );
		b.out.u64 ( ranges [ i ].bytes->bytes.size ( ) );

	}

	b.end ( );
	b.out.align ( 16 );
	b.out.put64 ( base_slot, b.out.at ( ) );

	for ( int32_t i = 0; i < range_count; i++ )
		b.out.raw ( ranges [ i ].bytes->bytes.data ( ), ranges [ i ].bytes->bytes.size ( ) );

	result.bytes = base::move ( b.out.bytes );

}

void loader::crash_check_note ( crash_bytes& out, const char* owner, uint32_t type, const crash_bytes& data ) {

	uint32_t length = 0;

	while ( owner [ length ] )
		length++;

	out.u32 ( length + 1 );
	out.u32 ( data.bytes.size ( ) );
	out.u32 ( type );
	out.ascii ( owner, true );
	out.align ( 4 );
	out.raw ( data.bytes.data ( ), data.bytes.size ( ) );
	out.align ( 4 );

}

void loader::crash_check_core32 ( crash_bytes& result, uint16_t machine_code, const crash_bytes& notes, const core_segment* segments, int32_t count ) {

	crash_bytes& out = result;
	uint64_t headers = 52 + static_cast < uint64_t > ( count + 1 ) * 32;
	uint64_t cursor = ( headers + notes.bytes.size ( ) + 0xFFF ) & ~0xFFFull;

	out.ascii ( "\x7F" "ELF", false );
	out.u8 ( 1 );
	out.u8 ( 1 );
	out.u8 ( 1 );
	out.zeros ( 9 );
	out.u16 ( 4 );
	out.u16 ( machine_code );
	out.u32 ( 1 );
	out.u32 ( 0 );
	out.u32 ( 52 );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.u16 ( 52 );
	out.u16 ( 32 );
	out.u16 ( static_cast < uint64_t > ( count + 1 ) );
	out.u16 ( 0 );
	out.u16 ( 0 );
	out.u16 ( 0 );

	out.u32 ( 4 );
	out.u32 ( headers );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.u32 ( notes.bytes.size ( ) );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.u32 ( 4 );

	for ( int32_t i = 0; i < count; i++ ) {

		out.u32 ( 1 );
		out.u32 ( cursor );
		out.u32 ( segments [ i ].address );
		out.u32 ( 0 );
		out.u32 ( segments [ i ].size );
		out.u32 ( segments [ i ].size );
		out.u32 ( segments [ i ].flags );
		out.u32 ( 0x1000 );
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

void loader::crash_check_pe ( crash_bytes& out, uint16_t machine_code, uint32_t exception_rva, uint32_t exception_size ) {

	uint32_t start = out.at ( );

	out.zeros ( 0x1000 );
	out.bytes [ start ] = 'M';
	out.bytes [ start + 1 ] = 'Z';
	out.put32 ( start + 0x3C, 0x80 );
	out.put32 ( start + 0x80, 0x00004550u );

	uint32_t file_header = start + 0x84;
	uint32_t optional = file_header + 20;

	out.put32 ( file_header, machine_code );
	out.put32 ( file_header + 16, 0x002200F0u );
	out.put32 ( optional, 0x20B );
	out.put64 ( optional + 24, 0x140000000ull );
	out.put32 ( optional + 56, 0x3000 );
	out.put32 ( optional + 60, 0x400 );
	out.put32 ( optional + 108, 16 );
	out.put32 ( optional + 112 + 24, exception_rva );
	out.put32 ( optional + 112 + 28, exception_size );

}

bool loader::crash_check_open ( const crash_bytes& source, const wchar_t* label, binary& file ) {

	base::writer problem;

	return file.open_memory ( source.bytes.data ( ), source.bytes.size ( ), label, problem ) && file.crash;

}

void loader::crash_check_spans ( crash_report& report ) {

	const uint8_t main_code [ ] = { 0xC3 };
	const uint8_t library [ ] = { 0xE8, 0x0B, 0x00, 0x00, 0x00, 0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0x48, 0x8D, 0x05, 0xE9, 0x0F, 0x00, 0x00, 0xC3 };
	const uint8_t top_code [ ] = { 0xE8, 0x0B, 0x00, 0x00, 0x00, 0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xC3 };
	crash_bytes notes;
	crash_bytes status;

	status.zeros ( 336 );
	status.put32 ( 32, 7 );
	status.put64 ( 112 + 128, 0x400000 );
	status.put64 ( 112 + 152, 0x7FFD0800ull );
	core_test_note ( notes, core_prstatus, status );

	core_segment segments [ 4 ];

	segments [ 0 ].flags = 5;
	segments [ 0 ].address = 0x400000;
	segments [ 0 ].size = 0x1000;
	segments [ 0 ].bytes = main_code;
	segments [ 0 ].count = sizeof ( main_code );
	segments [ 1 ].flags = 5;
	segments [ 1 ].address = 0x7F0000000000ull;
	segments [ 1 ].size = 0x1000;
	segments [ 1 ].bytes = library;
	segments [ 1 ].count = sizeof ( library );
	segments [ 2 ].flags = 6;
	segments [ 2 ].address = 0x7F0000001000ull;
	segments [ 2 ].size = 0x1000;
	segments [ 3 ].flags = 5;
	segments [ 3 ].address = 0xFFFFFFFFFF600000ull;
	segments [ 3 ].size = 0x1000;
	segments [ 3 ].bytes = top_code;
	segments [ 3 ].count = sizeof ( top_code );

	crash_bytes source;
	binary file;

	core_build ( source, 62, notes, segments, 4 );

	if ( !crash_check_open ( source, L"wide.core", file ) ) {

		report.check ( false, L"wide core opens" );

		return;

	}

	symbol& seed = file.functions.emplace ( );

	seed.name.set ( L"far_entry" );
	seed.address = 0x7F0000000000ull;
	seed.type = symbol_kind::EXPORT;

	symbol& high = file.functions.emplace ( );

	high.name.set ( L"top_entry" );
	high.address = 0xFFFFFFFFFF600000ull;
	high.type = symbol_kind::EXPORT;

	analysis::database* db = new analysis::database ( );
	int32_t first = 0;
	int32_t count = 0;
	uint64_t offset = 0;

	db->build ( file, nullptr );
	report.check ( db->wide_refs ( ), L"images over 4 GB use wide reference offsets" );
	db->refs_to ( 0x7F0000000010ull, first, count );
	report.check ( count == 1 && db->ref_source ( db->refs [ static_cast < size_t > ( first ) ] ) == 0x7F0000000000ull && db->refs [ static_cast < size_t > ( first ) ].type == analysis::ref::CALL, L"call 4 TB above the base keeps its exact source and target" );
	db->refs_to ( 0x7F0000001000ull, first, count );
	report.check ( count == 1 && db->ref_source ( db->refs [ static_cast < size_t > ( first ) ] ) == 0x7F0000000010ull, L"lea into the data segment above 4 GB" );
	db->refs_to ( 0xFFFFFFFFFF600010ull, first, count );
	report.check ( count == 1 && db->ref_source ( db->refs [ static_cast < size_t > ( first ) ] ) == 0xFFFFFFFFFF600000ull, L"call at the very top of the address space" );
	report.check ( db->function_starting ( 0x7F0000000010ull ) >= 0 && db->function_starting ( 0xFFFFFFFFFF600010ull ) >= 0, L"call targets above 4 GB become functions" );
	report.check ( db->ref_offset ( 0xFFFFFFFFFF600FFFull, offset ) && db->ref_address ( offset ) == 0xFFFFFFFFFF600FFFull && !db->ref_offset ( 0x7E0000000000ull, offset ), L"offsets round trip and unmapped addresses are refused" );

	bool ordered = true;

	for ( int32_t i = 1; i < db->functions.count ( ); i++ )
		ordered = ordered && db->functions [ static_cast < size_t > ( i - 1 ) ].start < db->functions [ static_cast < size_t > ( i ) ].start;

	for ( int32_t i = 1; i < db->refs.count ( ); i++ )
		ordered = ordered && db->ref_target ( db->refs [ static_cast < size_t > ( i - 1 ) ] ) <= db->ref_target ( db->refs [ static_cast < size_t > ( i ) ] );

	report.check ( ordered, L"functions and references stay sorted by full address" );
	delete db;
	file.close ( );

	analysis::xref packed;

	analysis::ref_pack ( packed, 0xABC12345678ull, 0x5FE87654321ull );
	report.check ( analysis::ref_target_offset ( packed ) == 0xABC12345678ull && analysis::ref_source_offset ( packed ) == 0x5FE87654321ull && sizeof ( analysis::xref ) == 12, L"44-bit offsets pack into the 12-byte reference" );

	crash_bytes plain;

	minidump_build_small ( plain, 9, 0x7FF600001000ull, 0x20000 );

	if ( crash_check_open ( plain, L"narrow.dmp", file ) ) {

		file.sections.resize ( 2 );
		file.base = file.sections [ 1 ].address;

		analysis::database* narrow = new analysis::database ( );

		narrow->build ( file, nullptr );
		report.check ( !narrow->wide_refs ( ) && narrow->ref_offset ( file.base + 0x10, offset ) && offset == 0x10, L"images within 4 GB keep the 32-bit base offsets" );
		delete narrow;

	}

	file.close ( );

}

void loader::crash_check_core_layouts ( crash_report& report ) {

	const uint8_t code [ ] = { 0x90, 0x90, 0xC3 };
	core_segment segments [ 1 ];

	segments [ 0 ].flags = 5;
	segments [ 0 ].address = 0x8048000;
	segments [ 0 ].size = 0x1000;
	segments [ 0 ].bytes = code;
	segments [ 0 ].count = sizeof ( code );

	crash_bytes notes;
	crash_bytes status;

	status.zeros ( 144 );
	status.put32 ( 0, 11 );
	status.bytes [ 12 ] = 11;
	status.put32 ( 24, 1234 );

	const uint32_t values [ 17 ] = { 0x0B0B0B0B, 0x0C0C0C0C, 0x0D0D0D0D, 0x51515151, 0xD1D1D1D1, 0xBFFFF100, 0xAAAAAAAA, 0x2B, 0x2B, 0, 0x63, 0xFFFFFFFF, 0x8048001, 0x23, 0x246, 0xBFFFF0F0, 0x2B };

	for ( int32_t i = 0; i < 17; i++ )
		status.put32 ( 72 + static_cast < uint64_t > ( i ) * 4, values [ i ] );

	crash_check_note ( notes, "CORE", core_prstatus, status );

	crash_bytes source;
	binary file;

	crash_check_core32 ( source, 3, notes, segments, 1 );

	if ( crash_check_open ( source, L"i386.core", file ) ) {

		const crash_image& image = *file.crash;
		const crash_register* eax = crash_register_named ( image, 0, L"eax" );
		const crash_register* ebx = crash_register_named ( image, 0, L"ebx" );
		const crash_register* esi = crash_register_named ( image, 0, L"esi" );
		const crash_register* ebp = crash_register_named ( image, 0, L"ebp" );
		const crash_register* flags = crash_register_named ( image, 0, L"eflags" );
		const crash_register* orig = crash_register_named ( image, 0, L"orig_eax" );

		report.check ( file.type == format::ELF32 && file.arch == machine::X86, L"i386 core opens as ELF32 x86" );
		report.check ( image.threads.count ( ) == 1 && image.threads [ 0 ].id == 1234 && image.threads [ 0 ].signal == 11, L"i386 NT_PRSTATUS pid and signal" );
		report.check ( image.threads.count ( ) == 1 && image.threads [ 0 ].pc == 0x8048001 && image.threads [ 0 ].sp == 0xBFFFF0F0, L"i386 eip and esp from user_regs_struct" );
		report.check ( eax && eax->value == 0xAAAAAAAA && ebx && ebx->value == 0x0B0B0B0B && esi && esi->value == 0x51515151 && ebp && ebp->value == 0xBFFFF100 && eax->width == 4, L"i386 eax, ebx, esi and ebp offsets" );
		report.check ( flags && flags->value == 0x246 && orig && orig->value == 0xFFFFFFFF, L"i386 eflags and orig_eax" );
		report.check ( crash_note_has ( file, L"eip=08048001" ), L"i386 register note" );

	} else
		report.check ( false, L"i386 core opens" );

	file.close ( );

	crash_bytes arm_notes;
	crash_bytes arm_status;

	arm_status.zeros ( 148 );
	arm_status.put32 ( 0, 6 );
	arm_status.bytes [ 12 ] = 6;
	arm_status.put32 ( 24, 77 );

	for ( int32_t i = 0; i < 18; i++ )
		arm_status.put32 ( 72 + static_cast < uint64_t > ( i ) * 4, 0x1000 + static_cast < uint32_t > ( i ) );

	arm_status.put32 ( 72 + 13 * 4, 0xBEFFF000 );
	arm_status.put32 ( 72 + 15 * 4, 0x8049003 );
	arm_status.put32 ( 72 + 16 * 4, 0x60000030 );
	crash_check_note ( arm_notes, "CORE", core_prstatus, arm_status );
	segments [ 0 ].address = 0x8049000;

	crash_bytes arm_source;

	crash_check_core32 ( arm_source, 40, arm_notes, segments, 1 );

	if ( crash_check_open ( arm_source, L"arm.core", file ) ) {

		const crash_image& image = *file.crash;
		const crash_register* r0 = crash_register_named ( image, 0, L"r0" );
		const crash_register* r12 = crash_register_named ( image, 0, L"r12" );
		const crash_register* lr = crash_register_named ( image, 0, L"lr" );
		const crash_register* cpsr = crash_register_named ( image, 0, L"cpsr" );

		report.check ( file.type == format::ELF32 && file.arch == machine::ARM, L"ARM core opens as ELF32 ARM" );
		report.check ( image.threads.count ( ) == 1 && image.threads [ 0 ].id == 77 && image.threads [ 0 ].sp == 0xBEFFF000 && image.threads [ 0 ].pc == 0x8049002, L"ARM sp and Thumb pc with the low bit cleared" );
		report.check ( r0 && r0->value == 0x1000 && r12 && r12->value == 0x100C && lr && lr->value == 0x100E && cpsr && cpsr->value == 0x60000030, L"ARM r0, r12, lr and cpsr offsets" );

	} else
		report.check ( false, L"ARM core opens" );

	file.close ( );

}

void loader::crash_check_core_vectors ( crash_report& report ) {

	const uint8_t code [ ] = { 0xC3 };
	core_segment segments [ 1 ];

	segments [ 0 ].flags = 5;
	segments [ 0 ].address = 0x400000;
	segments [ 0 ].size = 0x1000;
	segments [ 0 ].bytes = code;
	segments [ 0 ].count = 1;

	crash_bytes notes;
	crash_bytes status;
	crash_bytes fx;
	crash_bytes xstate;

	status.zeros ( 336 );
	status.put32 ( 32, 5 );
	status.put64 ( 112 + 128, 0x400000 );
	core_test_note ( notes, core_prstatus, status );
	fx.zeros ( 512 );
	fx.put32 ( 0, 0x037F );
	fx.put32 ( 24, 0x1F80 );

	for ( int32_t b = 0; b < 10; b++ )
		fx.bytes [ static_cast < size_t > ( 32 + b ) ] = static_cast < uint8_t > ( 0xA0 + b );

	for ( int32_t b = 0; b < 16; b++ )
		fx.bytes [ static_cast < size_t > ( 160 + b ) ] = static_cast < uint8_t > ( 0x10 + b );

	crash_check_note ( notes, "CORE", 2, fx );
	xstate.bytes = fx.bytes;
	xstate.zeros ( 2688 - 512 );
	xstate.bytes [ 512 ] = 0xE7;

	for ( int32_t b = 0; b < 16; b++ )
		xstate.bytes [ static_cast < size_t > ( 576 + b ) ] = static_cast < uint8_t > ( 0x20 + b );

	for ( int32_t b = 0; b < 32; b++ )
		xstate.bytes [ static_cast < size_t > ( 1152 + b ) ] = static_cast < uint8_t > ( 0x40 + b );

	xstate.bytes [ 1088 + 8 ] = 0x5A;
	xstate.bytes [ 1664 ] = 0x99;
	crash_check_note ( notes, "LINUX", 0x202, xstate );

	crash_bytes source;
	binary file;

	core_build ( source, 62, notes, segments, 1 );

	if ( crash_check_open ( source, L"vectors.core", file ) ) {

		const crash_image& image = *file.crash;
		const crash_vector* zmm0 = crash_vector_named ( image, 0, L"zmm0" );
		const crash_vector* zmm16 = crash_vector_named ( image, 0, L"zmm16" );
		const crash_vector* st0 = crash_vector_named ( image, 0, L"st0" );
		const crash_vector* k1 = crash_vector_named ( image, 0, L"k1" );
		const crash_vector* mxcsr = crash_vector_named ( image, 0, L"mxcsr" );

		report.check ( zmm0 && zmm0->width == 64 && zmm0->bytes [ 0 ] == 0x10 && zmm0->bytes [ 16 ] == 0x20 && zmm0->bytes [ 32 ] == 0x40 && zmm0->bytes [ 63 ] == 0x5F, L"zmm0 joins FXSAVE, YMM_Hi128 and ZMM_Hi256 from NT_X86_XSTATE" );
		report.check ( zmm16 && zmm16->bytes [ 0 ] == 0x99 && k1 && k1->bytes [ 0 ] == 0x5A, L"Hi16_ZMM and opmask registers" );
		report.check ( st0 && st0->width == 10 && st0->bytes [ 0 ] == 0xA0 && st0->bytes [ 9 ] == 0xA9 && mxcsr && mxcsr->bytes [ 0 ] == 0x80 && mxcsr->bytes [ 1 ] == 0x1F, L"x87 st0 and mxcsr from NT_FPREGSET" );
		report.check ( crash_note_has ( file, L"zmm0=" ), L"vector registers in the notes" );

	} else
		report.check ( false, L"vector core opens" );

	file.close ( );

	crash_bytes arm_notes;
	crash_bytes arm_status;
	crash_bytes simd;

	arm_status.zeros ( 392 );
	arm_status.put64 ( 112 + 256, 0x400000 );
	core_test_note ( arm_notes, core_prstatus, arm_status );
	simd.zeros ( 528 );
	simd.bytes [ 31 * 16 + 15 ] = 0x3F;
	simd.put32 ( 512, 0x10 );
	simd.put32 ( 516, 0x03000000 );
	crash_check_note ( arm_notes, "CORE", 2, simd );

	crash_bytes arm_source;

	core_build ( arm_source, 183, arm_notes, segments, 1 );

	if ( crash_check_open ( arm_source, L"simd.core", file ) ) {

		const crash_vector* v31 = crash_vector_named ( *file.crash, 0, L"v31" );
		const crash_vector* fpcr = crash_vector_named ( *file.crash, 0, L"fpcr" );

		report.check ( v31 && v31->width == 16 && v31->bytes [ 15 ] == 0x3F && fpcr && fpcr->bytes [ 3 ] == 0x03, L"AArch64 v0-v31, fpsr and fpcr from NT_PRFPREG" );

	} else
		report.check ( false, L"AArch64 SIMD core opens" );

	file.close ( );

	crash_bytes x86_notes;
	crash_bytes x86_status;
	crash_bytes fsave;
	crash_bytes fxsr;

	x86_status.zeros ( 144 );
	x86_status.put32 ( 72 + 48, 0x8048000 );
	crash_check_note ( x86_notes, "CORE", core_prstatus, x86_status );
	fsave.zeros ( 108 );
	fsave.put32 ( 0, 0x037F );
	fsave.bytes [ 28 + 10 * 7 + 9 ] = 0x40;
	crash_check_note ( x86_notes, "CORE", 2, fsave );

	crash_bytes x86_source;

	segments [ 0 ].address = 0x8048000;
	crash_check_core32 ( x86_source, 3, x86_notes, segments, 1 );

	if ( crash_check_open ( x86_source, L"fsave.core", file ) ) {

		const crash_vector* st7 = crash_vector_named ( *file.crash, 0, L"st7" );

		report.check ( st7 && st7->bytes [ 9 ] == 0x40, L"i386 st0-st7 from the FSAVE NT_PRFPREG" );

	} else
		report.check ( false, L"i386 FSAVE core opens" );

	file.close ( );
	fxsr.zeros ( 512 );
	fxsr.bytes [ 160 + 7 * 16 ] = 0x77;
	crash_check_note ( x86_notes, "LINUX", 0x46E62B7Fu, fxsr );
	x86_source.bytes.clear ( );
	crash_check_core32 ( x86_source, 3, x86_notes, segments, 1 );

	if ( crash_check_open ( x86_source, L"fxsr.core", file ) ) {

		const crash_vector* xmm7 = crash_vector_named ( *file.crash, 0, L"xmm7" );

		report.check ( xmm7 && xmm7->bytes [ 0 ] == 0x77 && !crash_vector_named ( *file.crash, 0, L"xmm8" ), L"i386 xmm0-xmm7 from NT_PRXFPREG" );

	} else
		report.check ( false, L"i386 FXSR core opens" );

	file.close ( );

	crash_bytes vfp_notes;
	crash_bytes vfp_status;
	crash_bytes vfp;

	vfp_status.zeros ( 148 );
	vfp_status.put32 ( 72 + 60, 0x8048000 );
	crash_check_note ( vfp_notes, "CORE", core_prstatus, vfp_status );
	vfp.zeros ( 260 );
	vfp.bytes [ 31 * 8 + 7 ] = 0x7F;
	vfp.put32 ( 256, 0x03C00000 );
	crash_check_note ( vfp_notes, "LINUX", 0x400, vfp );

	crash_bytes vfp_source;

	crash_check_core32 ( vfp_source, 40, vfp_notes, segments, 1 );

	if ( crash_check_open ( vfp_source, L"vfp.core", file ) ) {

		const crash_vector* d31 = crash_vector_named ( *file.crash, 0, L"d31" );
		const crash_vector* fpscr = crash_vector_named ( *file.crash, 0, L"fpscr" );

		report.check ( d31 && d31->width == 8 && d31->bytes [ 7 ] == 0x7F && fpscr && fpscr->bytes [ 2 ] == 0xC0, L"ARM d0-d31 and fpscr from NT_ARM_VFP" );

	} else
		report.check ( false, L"ARM VFP core opens" );

	file.close ( );

}

void loader::crash_check_dump_vectors ( crash_report& report ) {

	crash_bytes stack;
	crash_bytes context;

	stack.zeros ( 0x1000 );
	context.zeros ( 0x4D0 + 24 + 320 );
	context.put32 ( 0x30, 0x0010005Fu );
	context.put64 ( 152, 0x20800 );
	context.put64 ( 248, 0x20010 );
	context.bytes [ 0x100 + 160 + 15 * 16 ] = 0x15;
	context.put32 ( 0x4D0, static_cast < uint32_t > ( -0x4D0 ) );
	context.put32 ( 0x4D0 + 4, 0x4D0 + 24 + 320 );
	context.put32 ( 0x4D0 + 8, static_cast < uint32_t > ( -0x4D0 ) );
	context.put32 ( 0x4D0 + 12, 0x4D0 );
	context.put32 ( 0x4D0 + 16, 24 );
	context.put32 ( 0x4D0 + 20, 320 );
	context.put64 ( 0x4D0 + 24, 7 );
	context.put64 ( 0x4D0 + 32, 0x8000000000000004ull );
	context.bytes [ 0x4D0 + 24 + 64 + 15 * 16 + 15 ] = 0xEE;

	crash_check_range ranges [ 1 ] = { { 0x20000, &stack } };
	crash_bytes source;
	binary file;

	crash_check_dump ( source, 9, context, ranges, 1, nullptr, 0 );

	if ( crash_check_open ( source, L"avx.dmp", file ) ) {

		const crash_vector* ymm15 = crash_vector_named ( *file.crash, 0, L"ymm15" );

		report.check ( ymm15 && ymm15->width == 32 && ymm15->bytes [ 0 ] == 0x15 && ymm15->bytes [ 31 ] == 0xEE, L"x64 minidump ymm0-ymm15 from the CONTEXT_EX XState chunk" );

	} else
		report.check ( false, L"AVX minidump opens" );

	file.close ( );

	crash_bytes plain;

	plain.zeros ( 0x4D0 );
	plain.put32 ( 0x30, 0x0010001Fu );
	plain.put64 ( 152, 0x20800 );
	plain.put64 ( 248, 0x20010 );
	plain.bytes [ 0x100 + 32 + 9 ] = 0xC0;
	crash_check_dump ( source, 9, plain, ranges, 1, nullptr, 0 );

	if ( crash_check_open ( source, L"sse.dmp", file ) )
		report.check ( crash_vector_named ( *file.crash, 0, L"xmm15" ) && crash_vector_named ( *file.crash, 0, L"st0" )->bytes [ 9 ] == 0xC0 && !crash_vector_named ( *file.crash, 0, L"ymm0" ), L"x64 minidump x87 and xmm from FltSave" );
	else
		report.check ( false, L"SSE minidump opens" );

	file.close ( );

	crash_bytes arm;

	arm.zeros ( 0x390 );
	arm.put32 ( 0, 0x00400007u );
	arm.put64 ( 0x100, 0x20800 );
	arm.put64 ( 0x108, 0x20010 );
	arm.bytes [ 0x110 + 31 * 16 ] = 0x31;
	arm.put32 ( 0x310, 0x02000000 );
	crash_check_dump ( source, 12, arm, ranges, 1, nullptr, 0 );

	if ( crash_check_open ( source, L"arm64.dmp", file ) ) {

		const crash_vector* v31 = crash_vector_named ( *file.crash, 0, L"v31" );
		const crash_vector* fpcr = crash_vector_named ( *file.crash, 0, L"fpcr" );

		report.check ( v31 && v31->bytes [ 0 ] == 0x31 && fpcr && fpcr->bytes [ 3 ] == 0x02, L"ARM64 minidump v0-v31 and fpcr" );

	} else
		report.check ( false, L"ARM64 vector minidump opens" );

	file.close ( );

	crash_bytes arm32;

	arm32.zeros ( 0x1A0 );
	arm32.put32 ( 0, 0x00200007u );
	arm32.put32 ( 0x38, 0x20800 );
	arm32.put32 ( 0x40, 0x20010 );
	arm32.bytes [ 0x50 + 31 * 8 ] = 0xD3;
	crash_check_dump ( source, 5, arm32, ranges, 1, nullptr, 0 );

	if ( crash_check_open ( source, L"arm.dmp", file ) ) {

		const crash_vector* d31 = crash_vector_named ( *file.crash, 0, L"d31" );

		report.check ( d31 && d31->bytes [ 0 ] == 0xD3 && crash_vector_named ( *file.crash, 0, L"fpscr" ), L"ARM minidump d0-d31 and fpscr" );

	} else
		report.check ( false, L"ARM vector minidump opens" );

	file.close ( );

	crash_bytes x86;

	x86.zeros ( 716 );
	x86.put32 ( 0, 0x0001003Fu );
	x86.put32 ( 196, 0x20800 );
	x86.put32 ( 184, 0x20010 );
	x86.bytes [ 0xCC + 160 + 7 * 16 ] = 0x87;
	crash_check_dump ( source, 0, x86, ranges, 1, nullptr, 0 );

	if ( crash_check_open ( source, L"x86.dmp", file ) ) {

		const crash_vector* xmm7 = crash_vector_named ( *file.crash, 0, L"xmm7" );

		report.check ( xmm7 && xmm7->bytes [ 0 ] == 0x87 && !crash_vector_named ( *file.crash, 0, L"xmm8" ), L"x86 minidump xmm0-xmm7 from ExtendedRegisters" );

	} else
		report.check ( false, L"x86 vector minidump opens" );

	file.close ( );

}

void loader::crash_check_x64_unwind ( crash_report& report ) {

	crash_bytes header;
	crash_bytes text;
	crash_bytes stack;

	crash_check_pe ( header, 0x8664, 0x400, 24 );
	header.put32 ( 0x400, 0x1000 );
	header.put32 ( 0x404, 0x1040 );
	header.put32 ( 0x408, 0x500 );
	header.put32 ( 0x40C, 0x1100 );
	header.put32 ( 0x410, 0x1140 );
	header.put32 ( 0x414, 0x520 );
	header.bytes [ 0x500 ] = 1;
	header.bytes [ 0x501 ] = 5;
	header.bytes [ 0x502 ] = 2;
	header.bytes [ 0x504 ] = 5;
	header.bytes [ 0x505 ] = 0x32;
	header.bytes [ 0x506 ] = 1;
	header.bytes [ 0x507 ] = 0x30;
	header.bytes [ 0x520 ] = 1;
	header.bytes [ 0x521 ] = 4;
	header.bytes [ 0x522 ] = 1;
	header.bytes [ 0x524 ] = 4;
	header.bytes [ 0x525 ] = 0x42;
	text.zeros ( 0x1000 );

	const uint8_t callee [ ] = { 0x53, 0x48, 0x83, 0xEC, 0x20 };
	const uint8_t caller [ ] = { 0x48, 0x83, 0xEC, 0x28, 0xE8, 0xF7, 0xFE, 0xFF, 0xFF, 0x48, 0x83, 0xC4, 0x28, 0xC3 };

	for ( uint32_t i = 0; i < sizeof ( callee ); i++ )
		text.bytes [ i ] = callee [ i ];

	for ( uint32_t i = 0; i < sizeof ( caller ); i++ )
		text.bytes [ 0x100 + i ] = caller [ i ];

	stack.zeros ( 0x1000 );
	stack.put64 ( 0x100 + 0x20, 0x1111 );
	stack.put64 ( 0x100 + 0x28, 0x140001109ull );

	crash_bytes context;

	context.zeros ( 0x4D0 );
	context.put32 ( 0x30, 0x0010000Bu );
	context.put64 ( 152, 0x7FFE0100ull );
	context.put64 ( 248, 0x140001010ull );
	context.put64 ( 144, 0x2222 );

	crash_check_range ranges [ 3 ] = { { 0x140000000ull, &header }, { 0x140001000ull, &text }, { 0x7FFE0000ull, &stack } };
	crash_check_module modules [ 1 ] = { { 0x140000000ull, 0x3000, L"C:\\nowhere\\unwind.exe" } };
	crash_bytes source;
	binary file;

	crash_check_dump ( source, 9, context, ranges, 3, modules, 1 );

	if ( crash_check_open ( source, L"unwind.dmp", file ) ) {

		const crash_image& image = *file.crash;
		const crash_thread& thread = image.threads [ 0 ];
		bool framed = thread.frame_count >= 2;
		const crash_frame* second = framed ? &image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ] : nullptr;

		report.check ( framed && second->pc == 0x140001109ull && second->sp == 0x7FFE0130ull && second->how == frame_source::TABLE, L"x64 UNWIND_INFO: push rbx and sub rsp reversed to the caller" );
		report.check ( crash_note_has ( file, L"Call stack of thread 0x42:" ) && crash_note_has ( file, L"#1   unwind.exe+0x1109" ), L"call stack note with module offsets" );

	} else
		report.check ( false, L"x64 unwind minidump opens" );

	file.close ( );

	stack.put64 ( 0x200 + 0x28, 0x140001130ull );
	context.put64 ( 152, 0x7FFE0200ull );
	context.put64 ( 248, 0x140001109ull );
	crash_check_dump ( source, 9, context, ranges, 3, modules, 1 );

	if ( crash_check_open ( source, L"epilog.dmp", file ) ) {

		const crash_image& image = *file.crash;
		const crash_thread& thread = image.threads [ 0 ];

		report.check ( thread.frame_count >= 2 && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].pc == 0x140001130ull && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].sp == 0x7FFE0230ull, L"x64 epilog add rsp and ret emulated" );

	} else
		report.check ( false, L"x64 epilog minidump opens" );

	file.close ( );

}

void loader::crash_check_arm64_unwind ( crash_report& report ) {

	crash_bytes header;
	crash_bytes text;
	crash_bytes stack;
	uint32_t packed = 1u | ( 16u << 2 ) | ( 2u << 16 ) | ( 3u << 21 ) | ( 3u << 23 );

	crash_check_pe ( header, 0xAA64, 0x400, 8 );
	header.put32 ( 0x400, 0x1000 );
	header.put32 ( 0x404, packed );
	text.zeros ( 0x2000 );
	text.put32 ( 0x1000, 0x94000000u );
	stack.zeros ( 0x1000 );
	stack.put64 ( 0x100, 0 );
	stack.put64 ( 0x108, 0x140002004ull );
	stack.put64 ( 0x120, 0x19 );
	stack.put64 ( 0x128, 0x20 );

	crash_bytes context;

	context.zeros ( 0x390 );
	context.put32 ( 0, 0x00400003u );
	context.put64 ( 240, 0x7FFE0100ull );
	context.put64 ( 0x100, 0x7FFE0100ull );
	context.put64 ( 0x108, 0x140001010ull );

	crash_check_range ranges [ 3 ] = { { 0x140000000ull, &header }, { 0x140001000ull, &text }, { 0x7FFE0000ull, &stack } };
	crash_check_module modules [ 1 ] = { { 0x140000000ull, 0x3000, L"C:\\nowhere\\arm.exe" } };
	crash_bytes source;
	binary file;

	crash_check_dump ( source, 12, context, ranges, 3, modules, 1 );

	if ( crash_check_open ( source, L"arm64unwind.dmp", file ) ) {

		const crash_image& image = *file.crash;
		const crash_thread& thread = image.threads [ 0 ];

		report.check ( thread.frame_count >= 2 && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].pc == 0x140002004ull && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].sp == 0x7FFE0130ull && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].how == frame_source::TABLE, L"ARM64 packed .pdata with CR=3, RegI=2, FrameSize=3" );

	} else
		report.check ( false, L"ARM64 unwind minidump opens" );

	file.close ( );

	crash_bytes xdata_header;

	crash_check_pe ( xdata_header, 0xAA64, 0x400, 8 );
	xdata_header.put32 ( 0x400, 0x1000 );
	xdata_header.put32 ( 0x404, 0x600 );
	xdata_header.put32 ( 0x600, 16u | ( 1u << 21 ) | ( 1u << 27 ) );
	xdata_header.bytes [ 0x604 ] = 0xE1;
	xdata_header.bytes [ 0x605 ] = 0x82;
	xdata_header.bytes [ 0x606 ] = 0xE4;
	xdata_header.bytes [ 0x607 ] = 0xE4;
	stack.put64 ( 0x100, 0 );
	stack.put64 ( 0x108, 0x140002004ull );

	crash_check_range xranges [ 3 ] = { { 0x140000000ull, &xdata_header }, { 0x140001000ull, &text }, { 0x7FFE0000ull, &stack } };

	crash_check_dump ( source, 12, context, xranges, 3, modules, 1 );

	if ( crash_check_open ( source, L"xdata.dmp", file ) ) {

		const crash_image& image = *file.crash;
		const crash_thread& thread = image.threads [ 0 ];

		report.check ( thread.frame_count >= 2 && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].pc == 0x140002004ull && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].sp == 0x7FFE0118ull, L"ARM64 xdata set_fp and save_fplr_x codes" );

	} else
		report.check ( false, L"ARM64 xdata minidump opens" );

	file.close ( );

}

void loader::crash_check_cfi ( crash_report& report ) {

	const uint8_t code [ ] = { 0x55, 0x90, 0xC3 };
	core_segment segments [ 2 ];

	segments [ 0 ].flags = 5;
	segments [ 0 ].address = 0x400000;
	segments [ 0 ].size = 0x1000;
	segments [ 0 ].bytes = code;
	segments [ 0 ].count = sizeof ( code );
	segments [ 1 ].flags = 6;
	segments [ 1 ].address = 0x7FFD0000ull;
	segments [ 1 ].size = 0x1000;

	crash_bytes notes;
	crash_bytes status;

	status.zeros ( 336 );
	status.put64 ( 112 + 128, 0x400001 );
	status.put64 ( 112 + 152, 0x7FFD0100ull );
	core_test_note ( notes, core_prstatus, status );

	crash_bytes source;
	binary file;

	core_build ( source, 62, notes, segments, 2 );

	if ( !crash_check_open ( source, L"cfi.core", file ) ) {

		report.check ( false, L"CFI core opens" );

		return;

	}

	file.owned [ static_cast < size_t > ( file.sections [ 2 ].offset + 0x100 ) ] = 0x77;

	for ( int32_t b = 0; b < 8; b++ )
		file.owned [ static_cast < size_t > ( file.sections [ 2 ].offset + 0x108 + static_cast < uint64_t > ( b ) ) ] = static_cast < uint8_t > ( 0x400050ull >> ( b * 8 ) );

	crash_bytes frame;

	frame.u32 ( 16 );
	frame.u32 ( 0xFFFFFFFFu );
	frame.u8 ( 1 );
	frame.u8 ( 0 );
	frame.u8 ( 1 );
	frame.u8 ( 0x78 );
	frame.u8 ( 16 );
	frame.u8 ( 0x0C );
	frame.u8 ( 7 );
	frame.u8 ( 8 );
	frame.u8 ( 0x90 );
	frame.u8 ( 1 );
	frame.u8 ( 0 );
	frame.u8 ( 0 );
	frame.u32 ( 28 );
	frame.u32 ( 0 );
	frame.u64 ( 0x400000 );
	frame.u64 ( 0x100 );
	frame.u8 ( 0x41 );
	frame.u8 ( 0x0E );
	frame.u8 ( 16 );
	frame.u8 ( 0x86 );
	frame.u8 ( 2 );
	frame.u8 ( 0 );
	frame.u8 ( 0 );
	frame.u8 ( 0 );

	crash_module module;

	module.base = 0x400000;
	module.size = 0x1000;
	module.debug_frame = frame.bytes;

	crash_view view;
	crash_regs regs;

	crash_open_view ( file, view );
	crash_set ( regs, 16, 0x400001 );
	crash_set ( regs, 7, 0x7FFD0100ull );
	crash_set ( regs, 6, 0x55 );

	int32_t result = crash_unwind_cfi ( view, module, machine::X64, 0, 0x400001, regs );

	report.check ( result == 1 && regs.value [ 16 ] == 0x400050 && regs.value [ 7 ] == 0x7FFD0110ull && regs.value [ 6 ] == 0x77, L".debug_frame CIE and FDE rules give the caller's rip, rsp and rbp" );

	crash_regs before;

	crash_set ( before, 16, 0x400000 );
	crash_set ( before, 7, 0x7FFD0108ull );
	crash_set ( before, 6, 0x55 );
	result = crash_unwind_cfi ( view, module, machine::X64, 0, 0x400000, before );
	report.check ( result == 1 && before.value [ 16 ] == 0x400050 && before.value [ 7 ] == 0x7FFD0110ull && before.value [ 6 ] == 0x55, L"CFI row before advance_loc uses the CIE rules only" );
	file.close ( );

	crash_bytes arm_notes;
	crash_bytes arm_status;
	crash_bytes arm_source;

	arm_status.zeros ( 392 );
	arm_status.put64 ( 112 + 256, 0x400008 );
	arm_status.put64 ( 112 + 248, 0x7FFD0100ull );
	core_test_note ( arm_notes, core_prstatus, arm_status );
	core_build ( arm_source, 183, arm_notes, segments, 2 );

	if ( !crash_check_open ( arm_source, L"cfi64.core", file ) ) {

		report.check ( false, L"AArch64 CFI core opens" );

		return;

	}

	for ( int32_t b = 0; b < 8; b++ ) {

		file.owned [ static_cast < size_t > ( file.sections [ 2 ].offset + 0x100 + static_cast < uint64_t > ( b ) ) ] = static_cast < uint8_t > ( 0x7FFD0200ull >> ( b * 8 ) );
		file.owned [ static_cast < size_t > ( file.sections [ 2 ].offset + 0x108 + static_cast < uint64_t > ( b ) ) ] = static_cast < uint8_t > ( 0x400100ull >> ( b * 8 ) );

	}

	crash_bytes arm_frame;
	const uint8_t cie [ ] = { 0x01, 0x00, 0x04, 0x78, 0x1E, 0x0C, 0x1F, 0x00, 0x00, 0x00, 0x00, 0x00 };
	const uint8_t program [ ] = { 0x41, 0x0E, 0x10, 0x9D, 0x02, 0x9E, 0x01, 0x00 };

	arm_frame.u32 ( 4 + sizeof ( cie ) );
	arm_frame.u32 ( 0xFFFFFFFFu );
	arm_frame.raw ( cie, sizeof ( cie ) );
	arm_frame.u32 ( 4 + 16 + sizeof ( program ) );
	arm_frame.u32 ( 0 );
	arm_frame.u64 ( 0x400000 );
	arm_frame.u64 ( 0x100 );
	arm_frame.raw ( program, sizeof ( program ) );
	module.debug_frame = arm_frame.bytes;
	crash_open_view ( file, view );

	crash_regs arm;

	crash_set ( arm, 32, 0x400008 );
	crash_set ( arm, 31, 0x7FFD0100ull );
	crash_set ( arm, 29, 0x1 );
	crash_set ( arm, 30, 0x2 );
	result = crash_unwind_cfi ( view, module, machine::ARM64, 0, 0x400008, arm );
	report.check ( result == 1 && arm.value [ 32 ] == 0x400100 && arm.value [ 31 ] == 0x7FFD0110ull && arm.value [ 29 ] == 0x7FFD0200ull && arm.value [ 30 ] == 0x400100, L"AArch64 CFI restores x29, x30 and sp with code alignment 4" );
	file.close ( );

}

void loader::crash_check_chain ( crash_report& report ) {

	crash_bytes text;
	crash_bytes stack;
	crash_bytes context;

	text.zeros ( 0x1000 );
	text.bytes [ 0x100 ] = 0xE8;
	stack.zeros ( 0x1000 );
	stack.put32 ( 0x200, 0 );
	stack.put32 ( 0x204, 0x401105 );
	context.zeros ( 716 );
	context.put32 ( 0, 0x00010007u );
	context.put32 ( 184, 0x401010 );
	context.put32 ( 196, 0x200100 );
	context.put32 ( 180, 0x200200 );

	crash_check_range ranges [ 2 ] = { { 0x401000, &text }, { 0x200000, &stack } };
	crash_check_module modules [ 1 ] = { { 0x400000, 0x10000, L"C:\\nowhere\\chain.exe" } };
	crash_bytes source;
	binary file;

	crash_check_dump ( source, 0, context, ranges, 2, modules, 1 );

	if ( crash_check_open ( source, L"chain.dmp", file ) ) {

		const crash_image& image = *file.crash;
		const crash_thread& thread = image.threads [ 0 ];

		report.check ( thread.frame_count >= 2 && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].pc == 0x401105 && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].sp == 0x200208 && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].how == frame_source::CHAIN, L"x86 ebp chain to a return site after a call" );

	} else
		report.check ( false, L"x86 chain minidump opens" );

	file.close ( );

	crash_bytes arm_text;
	crash_bytes arm_stack;
	crash_bytes arm_context;

	arm_text.zeros ( 0x1000 );
	arm_text.put32 ( 0x100, 0x94000010u );
	arm_stack.zeros ( 0x1000 );
	arm_stack.put64 ( 0x300, 0 );
	arm_stack.put64 ( 0x308, 0x401104 );
	arm_context.zeros ( 0x390 );
	arm_context.put32 ( 0, 0x00400003u );
	arm_context.put64 ( 240, 0x200300 );
	arm_context.put64 ( 248, 0x401200 );
	arm_context.put64 ( 0x100, 0x200100 );
	arm_context.put64 ( 0x108, 0x401010 );

	crash_check_range arm_ranges [ 2 ] = { { 0x401000, &arm_text }, { 0x200000, &arm_stack } };

	crash_check_dump ( source, 12, arm_context, arm_ranges, 2, nullptr, 0 );

	if ( crash_check_open ( source, L"chain64.dmp", file ) ) {

		const crash_image& image = *file.crash;
		const crash_thread& thread = image.threads [ 0 ];

		report.check ( thread.frame_count >= 2 && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].pc == 0x401104 && image.frames [ static_cast < size_t > ( thread.first_frame + 1 ) ].sp == 0x200310, L"ARM64 x29 frame record chain" );

	} else
		report.check ( false, L"ARM64 chain minidump opens" );

	file.close ( );

	crash_bytes scan_stack;
	crash_bytes scan_context;

	scan_stack.zeros ( 0x1000 );
	scan_stack.put32 ( 0x140, 0x401105 );
	scan_context.zeros ( 716 );
	scan_context.put32 ( 0, 0x00010007u );
	scan_context.put32 ( 184, 0x401010 );
	scan_context.put32 ( 196, 0x200100 );
	scan_context.put32 ( 180, 0x10 );

	crash_check_range scan_ranges [ 2 ] = { { 0x401000, &text }, { 0x200000, &scan_stack } };

	crash_check_dump ( source, 0, scan_context, scan_ranges, 2, modules, 1 );

	if ( crash_check_open ( source, L"scan.dmp", file ) ) {

		const crash_image& image = *file.crash;
		const crash_thread& thread = image.threads [ 0 ];
		bool found = false;

		for ( int32_t i = 1; i < thread.frame_count; i++ )
			found = found || ( image.frames [ static_cast < size_t > ( thread.first_frame + i ) ].pc == 0x401105 && image.frames [ static_cast < size_t > ( thread.first_frame + i ) ].how == frame_source::SCAN );

		report.check ( found, L"stack scan finds return sites when no frame chain exists" );

	} else
		report.check ( false, L"scan minidump opens" );

	file.close ( );

}

void loader::crash_check_labels ( crash_report& report ) {

	crash_bytes source;
	binary file;

	minidump_build_full ( source );

	if ( crash_check_open ( source, L"labels.dmp", file ) ) {

		report.check ( crash_has_label ( file, L"app.exe", 0x140000000ull ) && crash_has_label ( file, L"ntdll.dll", 0x7FFA00000000ull ), L"every module base, the main one too, is labeled with its file name" );
		report.check ( crash_note_has ( file, L"app.exe+0x1010" ) && crash_note_has ( file, L"ntdll.dll+0x1000" ), L"places read name+0xOFFSET" );

	} else
		report.check ( false, L"label minidump opens" );

	file.close ( );

	crash_bytes core;

	core_build_x64 ( core );

	if ( crash_check_open ( core, L"labels.core", file ) )
		report.check ( crash_has_label ( file, L"libc.so.6", 0x7F0000000000ull ) && crash_has_label ( file, L"crash", 0x400000 ), L"core mapped files are labeled with their names" );
	else
		report.check ( false, L"label core opens" );

	file.close ( );

}

void loader::crash_check_splice ( crash_report& report ) {

	crash_bytes source;
	binary file;

	minidump_build_small ( source, 9, 0x7FF600001000ull, 0x20000 );

	if ( !crash_check_open ( source, L"splice.dmp", file ) ) {

		report.check ( false, L"splice minidump opens" );

		return;

	}

	uint64_t old_size = file.size;
	base::list < crash_piece > pieces;
	crash_piece& made = pieces.emplace ( );

	made.address = 0x7FF600003000ull;
	made.bytes.resize ( 16 );
	made.bytes [ 0 ] = 0xC3;
	made.type = kind::CODE;
	made.execute = true;
	base::copy_text ( L"lib .text", made.name, 32 );

	section& empty = file.sections.emplace ( );

	empty.address = 0x7FF600002000ull;
	empty.size = 0x3000;
	empty.raw = 0;

	base::list < crash_range > gaps;

	crash_gaps ( file, 0x7FF600000800ull, 0x1000, gaps );
	report.check ( gaps.count ( ) == 1 && gaps [ 0 ].address == 0x7FF600000800ull && gaps [ 0 ].size == 0x800, L"gaps skip bytes the dump already holds" );

	bool spliced = crash_splice ( file, pieces );
	uint64_t offset = 0;
	int32_t owner = file.section_at ( 0x7FF600003000ull );

	report.check ( spliced && file.size == old_size + 16 && file.offset_of ( 0x7FF600003000ull, offset ) && file.byte ( offset ) == 0xC3, L"spliced module bytes are reachable at their address" );
	report.check ( owner > 0 && file.sections [ static_cast < size_t > ( owner ) ].raw == 16 && crash_code_at ( file, 0x7FF600003000ull ), L"spliced bytes win over the empty placeholder segment" );
	report.check ( file.section_at ( 0x7FF600004000ull ) > 0 && file.section_at ( 0x7FF600002000ull ) > 0, L"the placeholder is split around the spliced bytes" );
	file.close ( );

}

int32_t loader::crash_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"crash";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	crash_check_spans ( out );
	crash_check_core_layouts ( out );
	crash_check_core_vectors ( out );
	crash_check_dump_vectors ( out );
	crash_check_x64_unwind ( out );
	crash_check_arm64_unwind ( out );
	crash_check_cfi ( out );
	crash_check_chain ( out );
	crash_check_labels ( out );
	crash_check_splice ( out );
	out.finish ( );

	return out.failures;

}
