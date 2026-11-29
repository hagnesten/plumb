#include "ui/views/dosheaders/dosheaders.h"
#include "loader/dos/mz/mz.h"
#include "loader/dos/ne/ne.h"
#include "loader/dos/le/le.h"
#include "loader/dos/boot/boot.h"
#include "loader/dos/resources/resources.h"
#include "base/strings/strings.h"

void ui::dos_heading ( base::list < header_row >& rows, const wchar_t* title ) {

	header_row& row = rows.emplace ( );

	row.kind = 0;
	row.name = title;

}

void ui::dos_field ( const loader::binary& file, base::list < header_row >& rows, const wchar_t* name, uint64_t at, uint32_t size, const wchar_t* meaning ) {

	if ( at + size > file.size )
		return;

	header_row& row = rows.emplace ( );
	base::writer value;
	uint64_t number = size == 1 ? file.byte ( at ) : ( size == 2 ? file.read16 ( at ) : file.read32 ( at ) );

	row.name = name;
	row.offset = at;
	row.size = size;
	value.hex ( number, static_cast < int32_t > ( size * 2 ) );
	base::copy_text ( value.text ( ), row.value, 48 );
	base::copy_text ( meaning, row.meaning, 160 );

}

void ui::dos_text_row ( base::list < header_row >& rows, const wchar_t* name, uint64_t at, uint32_t size, const wchar_t* value, const wchar_t* meaning ) {

	header_row& row = rows.emplace ( );

	row.name = name;
	row.offset = at;
	row.size = size;
	base::copy_text ( value, row.value, 48 );
	base::copy_text ( meaning, row.meaning, 160 );

}

void ui::dos_stub_rows ( const loader::binary& file, base::list < header_row >& rows, bool stub ) {

	dos_heading ( rows, stub ? L"DOS stub header" : L"DOS header" );
	dos_field ( file, rows, L"e_magic", 0, 2, L"\"MZ\" signature" );
	dos_field ( file, rows, L"e_cblp", 2, 2, L"Bytes on the last 512-byte page" );
	dos_field ( file, rows, L"e_cp", 4, 2, L"Pages in the file" );
	dos_field ( file, rows, L"e_crlc", 6, 2, L"Relocation entries" );
	dos_field ( file, rows, L"e_cparhdr", 8, 2, L"Header size in paragraphs" );
	dos_field ( file, rows, L"e_minalloc", 10, 2, L"Minimum extra paragraphs" );
	dos_field ( file, rows, L"e_maxalloc", 12, 2, L"Maximum extra paragraphs" );
	dos_field ( file, rows, L"e_ss", 14, 2, L"Initial SS, relative to the load segment" );
	dos_field ( file, rows, L"e_sp", 16, 2, L"Initial SP" );
	dos_field ( file, rows, L"e_csum", 18, 2, L"Checksum" );
	dos_field ( file, rows, L"e_ip", 20, 2, L"Initial IP" );
	dos_field ( file, rows, L"e_cs", 22, 2, L"Initial CS, relative to the load segment" );
	dos_field ( file, rows, L"e_lfarlc", 24, 2, L"Relocation table offset" );
	dos_field ( file, rows, L"e_ovno", 26, 2, L"Overlay number" );

	if ( stub )
		dos_field ( file, rows, L"e_lfanew", 60, 4, L"Offset of the new header" );

}

void ui::mz_header_rows ( const loader::binary& file, base::list < header_row >& rows ) {

	loader::mz_header header;

	dos_stub_rows ( file, rows, false );

	if ( !loader::mz_read ( file, header ) )
		return;

	dos_heading ( rows, L"Load image" );

	{

		base::writer value;
		base::writer meaning;

		value.hex ( header.header_bytes, 4 );
		meaning.grouped ( header.image_end - header.header_bytes ).add ( L" bytes of image, loaded at segment " ).hex ( loader::mz_load_segment, 4 ).add ( L"h" );
		dos_text_row ( rows, L"Image start", 8, 2, value.text ( ), meaning.text ( ) );

	}

	{

		base::writer value;
		base::writer meaning;

		value.hex ( header.cs, 4 ).add ( L":" ).hex ( header.ip, 4 );
		meaning.add ( L"Entry at " ).hex ( ( loader::mz_load_segment + header.cs ) & 0xFFFF, 4 ).add ( L":" ).hex ( header.ip, 4 );
		dos_text_row ( rows, L"CS:IP", 20, 4, value.text ( ), meaning.text ( ) );

	}

	{

		base::writer value;
		base::writer meaning;

		value.hex ( header.ss, 4 ).add ( L":" ).hex ( header.sp, 4 );
		meaning.add ( L"Stack at " ).hex ( ( loader::mz_load_segment + header.ss ) & 0xFFFF, 4 ).add ( L":" ).hex ( header.sp, 4 );
		dos_text_row ( rows, L"SS:SP", 14, 4, value.text ( ), meaning.text ( ) );

	}

	if ( header.image_end < file.size && header.declared_end > header.image_end ) {

		base::writer value;
		base::writer meaning;

		value.hex ( header.image_end, 4 );
		meaning.grouped ( file.size - header.image_end ).add ( L" bytes after the image" );
		dos_text_row ( rows, L"Overlay", header.image_end, 0, value.text ( ), meaning.text ( ) );

	}

	if ( !header.relocations )
		return;

	dos_heading ( rows, L"Relocations" );

	for ( uint32_t i = 0; i < header.relocations && i < 256; i++ ) {

		uint64_t at = static_cast < uint64_t > ( header.table ) + static_cast < uint64_t > ( i ) * 4;

		if ( at + 4 > file.size )
			break;

		base::writer value;
		base::writer meaning;
		uint16_t offset = file.read16 ( at );
		uint16_t segment = file.read16 ( at + 2 );

		value.hex ( segment, 4 ).add ( L":" ).hex ( offset, 4 );
		meaning.add ( L"Segment word at " ).hex ( ( loader::mz_load_segment + segment ) & 0xFFFF, 4 ).add ( L":" ).hex ( offset, 4 );
		dos_text_row ( rows, L"Fixup", at, 4, value.text ( ), meaning.text ( ) );

	}

}

void ui::ne_header_rows ( const loader::binary& file, base::list < header_row >& rows ) {

	loader::ne_info info;

	dos_stub_rows ( file, rows, true );

	if ( !loader::ne_read ( file, info ) )
		return;

	uint64_t at = info.at;

	dos_heading ( rows, L"NE header" );
	dos_field ( file, rows, L"ne_magic", at, 2, L"\"NE\" signature" );
	dos_field ( file, rows, L"ne_ver", at + 2, 1, L"Linker version" );
	dos_field ( file, rows, L"ne_rev", at + 3, 1, L"Linker revision" );
	dos_field ( file, rows, L"ne_enttab", at + 4, 2, L"Entry table offset" );
	dos_field ( file, rows, L"ne_cbenttab", at + 6, 2, L"Entry table size" );
	dos_field ( file, rows, L"ne_crc", at + 8, 4, L"File checksum" );

	{

		const uint32_t bits [ ] = { 0x0001, 0x0002, 0x0004, 0x0008, 0x0010, 0x0020, 0x0040, 0x0080, 0x0800, 0x2000, 0x8000 };
		const wchar_t* const labels [ ] = { L"SINGLEDATA", L"MULTIPLEDATA", L"GLOBAL_INIT", L"PROTECTED_MODE", L"8086", L"80286", L"80386", L"80x87", L"SELF_LOAD", L"LINK_ERRORS", L"LIBRARY" };
		base::writer meaning;

		describe_flags ( info.flags, bits, labels, 11, meaning );
		dos_field ( file, rows, L"ne_flags", at + 12, 2, meaning.text ( ) );

	}

	dos_field ( file, rows, L"ne_autodata", at + 14, 2, L"Automatic data segment number" );
	dos_field ( file, rows, L"ne_heap", at + 16, 2, L"Initial local heap size" );
	dos_field ( file, rows, L"ne_stack", at + 18, 2, L"Initial stack size" );

	{

		base::writer meaning;

		meaning.add ( L"Entry segment " ).number ( info.cs ).add ( L" offset " ).hex ( info.ip, 4 );
		dos_field ( file, rows, L"ne_csip", at + 20, 4, meaning.text ( ) );
		meaning.clear ( );
		meaning.add ( L"Stack segment " ).number ( info.ss ).add ( L" offset " ).hex ( info.sp, 4 );
		dos_field ( file, rows, L"ne_sssp", at + 24, 4, meaning.text ( ) );

	}

	dos_field ( file, rows, L"ne_cseg", at + 28, 2, L"Segment count" );
	dos_field ( file, rows, L"ne_cmod", at + 30, 2, L"Module reference count" );
	dos_field ( file, rows, L"ne_cbnrestab", at + 32, 2, L"Nonresident name table size" );
	dos_field ( file, rows, L"ne_segtab", at + 34, 2, L"Segment table offset" );
	dos_field ( file, rows, L"ne_rsrctab", at + 36, 2, L"Resource table offset" );
	dos_field ( file, rows, L"ne_restab", at + 38, 2, L"Resident name table offset" );
	dos_field ( file, rows, L"ne_modtab", at + 40, 2, L"Module reference table offset" );
	dos_field ( file, rows, L"ne_imptab", at + 42, 2, L"Imported names table offset" );
	dos_field ( file, rows, L"ne_nrestab", at + 44, 4, L"Nonresident name table, file offset" );
	dos_field ( file, rows, L"ne_cmovent", at + 48, 2, L"Moveable entry points" );
	dos_field ( file, rows, L"ne_align", at + 50, 2, L"Sector alignment shift" );
	dos_field ( file, rows, L"ne_cres", at + 52, 2, L"Resource segments" );
	dos_field ( file, rows, L"ne_exetyp", at + 54, 1, loader::ne_target_name ( info.target ) );
	dos_field ( file, rows, L"ne_flagsothers", at + 55, 1, L"Other flags" );
	dos_field ( file, rows, L"ne_pretthunks", at + 56, 2, L"Return thunks offset" );
	dos_field ( file, rows, L"ne_psegrefbytes", at + 58, 2, L"Segment reference thunks offset" );
	dos_field ( file, rows, L"ne_swaparea", at + 60, 2, L"Minimum code swap area" );

	{

		base::writer meaning;

		if ( info.windows )
			meaning.add ( L"Windows " ).number ( info.windows >> 8 ).add ( L"." ).number ( ( info.windows & 0xFF ) / 10 ).number ( ( info.windows & 0xFF ) % 10 );

		dos_field ( file, rows, L"ne_expver", at + 62, 2, meaning.text ( ) );

	}

	base::list < loader::ne_segment > segments;

	loader::ne_read_segments ( file, info, segments );

	if ( segments.count ( ) )
		dos_heading ( rows, L"Segment table" );

	for ( int32_t i = 0; i < segments.count ( ); i++ ) {

		const loader::ne_segment& item = segments [ static_cast < size_t > ( i ) ];
		base::writer value;
		base::writer meaning;
		const uint32_t bits [ ] = { 0x0010, 0x0020, 0x0040, 0x0080, 0x0100, 0x1000 };
		const wchar_t* const labels [ ] = { L"MOVEABLE", L"PURE", L"PRELOAD", L"READONLY", L"RELOCINFO", L"DISCARDABLE" };

		value.hex ( item.offset, 6 ).add ( L"  " ).hex ( item.length, 5 );
		meaning.number ( i + 1 ).add ( ( item.flags & 1 ) ? L"  DATA at " : L"  CODE at " ).hex ( item.paragraph, 4 ).add ( L":0000, alloc " ).hex ( item.alloc, 5 ).add ( L"  \x00B7  " );
		describe_flags ( item.flags, bits, labels, 6, meaning );
		dos_text_row ( rows, ( item.flags & 1 ) ? L"dseg" : L"cseg", info.at + info.segment_table + static_cast < uint64_t > ( i ) * 8, 8, value.text ( ), meaning.text ( ) );

	}

	base::list < loader::ne_resource > resources;

	loader::ne_read_resources ( file, info, resources );

	if ( resources.count ( ) )
		dos_heading ( rows, L"Resource table" );

	for ( int32_t i = 0; i < resources.count ( ) && i < 512; i++ ) {

		const loader::ne_resource& item = resources [ static_cast < size_t > ( i ) ];
		base::writer value;
		base::writer meaning;
		const uint32_t bits [ ] = { 0x0010, 0x0020, 0x0040 };
		const wchar_t* const labels [ ] = { L"MOVEABLE", L"PURE", L"PRELOAD" };

		value.hex ( item.offset, 6 ).add ( L"  " ).hex ( item.length, 5 );
		loader::ne_resource_label ( item, meaning );
		meaning.add ( L"  \x00B7  " );
		describe_flags ( item.flags, bits, labels, 3, meaning );
		dos_text_row ( rows, L"Resource", item.offset, item.length, value.text ( ), meaning.text ( ) );

	}

}

void ui::le_header_rows ( const loader::binary& file, base::list < header_row >& rows ) {

	loader::le_info info;

	if ( !loader::le_read ( file, info ) )
		return;

	uint64_t at = info.at;

	if ( at )
		dos_stub_rows ( file, rows, true );

	dos_heading ( rows, info.lx ? L"LX header" : L"LE header" );
	dos_field ( file, rows, L"e32_magic", at, 2, info.lx ? L"\"LX\" signature" : L"\"LE\" signature" );
	dos_field ( file, rows, L"e32_border", at + 2, 1, L"Byte order, 0 little endian" );
	dos_field ( file, rows, L"e32_worder", at + 3, 1, L"Word order, 0 little endian" );
	dos_field ( file, rows, L"e32_level", at + 4, 4, L"Format level" );
	dos_field ( file, rows, L"e32_cpu", at + 8, 2, loader::le_cpu_name ( info.cpu ) );
	dos_field ( file, rows, L"e32_os", at + 10, 2, loader::ne_target_name ( static_cast < uint8_t > ( info.system ) ) );
	dos_field ( file, rows, L"e32_ver", at + 12, 4, L"Module version" );

	{

		const uint32_t bits [ ] = { 0x4, 0x10, 0x20, 0x100, 0x200, 0x2000, 0x8000, 0x38000 };
		const wchar_t* const labels [ ] = { L"PER_PROCESS_INIT", L"INTERNAL_FIXUPS_DONE", L"EXTERNAL_FIXUPS_DONE", L"PM_COMPATIBLE", L"PM_API", L"NOT_LOADABLE", L"LIBRARY", L"DRIVER" };
		base::writer meaning;

		describe_flags ( info.flags, bits, labels, 8, meaning );
		dos_field ( file, rows, L"e32_mflags", at + 16, 4, meaning.text ( ) );

	}

	dos_field ( file, rows, L"e32_mpages", at + 20, 4, L"Pages in the module" );
	dos_field ( file, rows, L"e32_startobj", at + 24, 4, L"Object holding the entry point" );
	dos_field ( file, rows, L"e32_eip", at + 28, 4, L"Entry offset" );
	dos_field ( file, rows, L"e32_stackobj", at + 32, 4, L"Object holding the stack" );
	dos_field ( file, rows, L"e32_esp", at + 36, 4, L"Initial stack offset" );
	dos_field ( file, rows, L"e32_pagesize", at + 40, 4, L"Page size" );
	dos_field ( file, rows, info.lx ? L"e32_pageshift" : L"e32_lastpagesize", at + 44, 4, info.lx ? L"Page offset shift" : L"Bytes on the last page" );
	dos_field ( file, rows, L"e32_fixupsize", at + 48, 4, L"Fixup section size" );
	dos_field ( file, rows, L"e32_fixupsum", at + 52, 4, L"Fixup section checksum" );
	dos_field ( file, rows, L"e32_ldrsize", at + 56, 4, L"Loader section size" );
	dos_field ( file, rows, L"e32_ldrsum", at + 60, 4, L"Loader section checksum" );
	dos_field ( file, rows, L"e32_objtab", at + 64, 4, L"Object table offset" );
	dos_field ( file, rows, L"e32_objcnt", at + 68, 4, L"Objects" );
	dos_field ( file, rows, L"e32_objmap", at + 72, 4, L"Object page table offset" );
	dos_field ( file, rows, L"e32_itermap", at + 76, 4, L"Iterated pages offset" );
	dos_field ( file, rows, L"e32_rsrctab", at + 80, 4, L"Resource table offset" );
	dos_field ( file, rows, L"e32_rsrccnt", at + 84, 4, L"Resources" );
	dos_field ( file, rows, L"e32_restab", at + 88, 4, L"Resident name table offset" );
	dos_field ( file, rows, L"e32_enttab", at + 92, 4, L"Entry table offset" );
	dos_field ( file, rows, L"e32_dirtab", at + 96, 4, L"Module directives offset" );
	dos_field ( file, rows, L"e32_dircnt", at + 100, 4, L"Module directives" );
	dos_field ( file, rows, L"e32_fpagetab", at + 104, 4, L"Fixup page table offset" );
	dos_field ( file, rows, L"e32_frectab", at + 108, 4, L"Fixup record table offset" );
	dos_field ( file, rows, L"e32_impmod", at + 112, 4, L"Imported module names offset" );
	dos_field ( file, rows, L"e32_impmodcnt", at + 116, 4, L"Imported modules" );
	dos_field ( file, rows, L"e32_impproc", at + 120, 4, L"Imported procedure names offset" );
	dos_field ( file, rows, L"e32_pagesum", at + 124, 4, L"Per-page checksum table offset" );
	dos_field ( file, rows, L"e32_datapage", at + 128, 4, L"Data pages, file offset" );
	dos_field ( file, rows, L"e32_preload", at + 132, 4, L"Preload pages" );
	dos_field ( file, rows, L"e32_nrestab", at + 136, 4, L"Nonresident name table, file offset" );
	dos_field ( file, rows, L"e32_cbnrestab", at + 140, 4, L"Nonresident name table size" );
	dos_field ( file, rows, L"e32_nressum", at + 144, 4, L"Nonresident name table checksum" );
	dos_field ( file, rows, L"e32_autodata", at + 148, 4, L"Automatic data object" );
	dos_field ( file, rows, L"e32_debuginfo", at + 152, 4, L"Debug information offset" );
	dos_field ( file, rows, L"e32_debuglen", at + 156, 4, L"Debug information size" );
	dos_field ( file, rows, L"e32_instpreload", at + 160, 4, L"Instance pages in the preload section" );
	dos_field ( file, rows, L"e32_instdemand", at + 164, 4, L"Instance pages in the demand section" );
	dos_field ( file, rows, L"e32_heapsize", at + 168, 4, L"Heap size" );

	base::list < loader::le_object > objects;

	loader::le_read_objects ( file, info, objects );

	if ( objects.count ( ) )
		dos_heading ( rows, L"Object table" );

	for ( int32_t i = 0; i < objects.count ( ); i++ ) {

		const loader::le_object& item = objects [ static_cast < size_t > ( i ) ];
		base::writer value;
		base::writer meaning;
		const uint32_t bits [ ] = { 0x1, 0x2, 0x4, 0x8, 0x10, 0x20, 0x40, 0x80, 0x1000, 0x2000, 0x4000 };
		const wchar_t* const labels [ ] = { L"READ", L"WRITE", L"EXECUTE", L"RESOURCE", L"DISCARDABLE", L"SHARED", L"PRELOAD", L"INVALID", L"ALIAS_16_16", L"BIG", L"CONFORMING" };

		value.hex ( item.base, 8 ).add ( L"  " ).hex ( item.size, 8 );
		meaning.number ( i + 1 ).add ( L"  pages " ).number ( item.first_page ).add ( L"+" ).number ( item.page_count ).add ( ( item.flags & loader::le_object_big ) ? L", 32-bit" : L", 16-bit" ).add ( L"  \x00B7  " );
		describe_flags ( item.flags, bits, labels, 11, meaning );
		dos_text_row ( rows, L"Object", at + info.object_table + static_cast < uint64_t > ( i ) * 24, 24, value.text ( ), meaning.text ( ) );

	}

}

void ui::boot_header_rows ( const loader::binary& file, base::list < header_row >& rows ) {

	uint64_t parameters_end = 0;
	loader::boot_kind shape = loader::boot_classify ( file, parameters_end );

	dos_heading ( rows, L"Boot sector" );
	dos_field ( file, rows, L"Jump", 0, 2, L"Jump over the parameter block" );

	if ( shape == loader::boot_kind::FAT || shape == loader::boot_kind::FAT32 || shape == loader::boot_kind::NTFS ) {

		dos_text_row ( rows, L"OEM name", 3, 8, L"", L"" );

		{

			wchar_t name [ 9 ];

			for ( int32_t i = 0; i < 8; i++ ) {

				uint8_t ch = file.byte ( 3 + static_cast < uint64_t > ( i ) );

				name [ i ] = ch >= 32 && ch < 127 ? static_cast < wchar_t > ( ch ) : L'.';

			}

			name [ 8 ] = 0;
			base::copy_text ( name, rows.back ( ).value, 48 );

		}

		dos_field ( file, rows, L"Bytes per sector", 0x0B, 2, L"" );
		dos_field ( file, rows, L"Sectors per cluster", 0x0D, 1, L"" );
		dos_field ( file, rows, L"Reserved sectors", 0x0E, 2, L"" );

		if ( shape != loader::boot_kind::NTFS ) {

			dos_field ( file, rows, L"FAT copies", 0x10, 1, L"" );
			dos_field ( file, rows, L"Root entries", 0x11, 2, L"" );
			dos_field ( file, rows, L"Sectors (16-bit)", 0x13, 2, L"" );

		}

		dos_field ( file, rows, L"Media", 0x15, 1, L"Media descriptor" );
		dos_field ( file, rows, L"Sectors per track", 0x18, 2, L"" );
		dos_field ( file, rows, L"Heads", 0x1A, 2, L"" );
		dos_field ( file, rows, L"Hidden sectors", 0x1C, 4, L"" );

	}

	if ( shape == loader::boot_kind::MASTER ) {

		dos_heading ( rows, L"Partition table" );

		loader::boot_partition parts [ 4 ];
		loader::boot_read_partitions ( file, parts );

		for ( int32_t i = 0; i < 4; i++ ) {

			base::writer value;
			base::writer meaning;
			const loader::boot_partition& item = parts [ i ];

			if ( !item.type )
				continue;

			value.hex ( item.start, 8 ).add ( L"  " ).hex ( item.sectors, 8 );
			meaning.add ( item.status == 0x80 ? L"Active, " : L"" ).add ( loader::boot_type_name ( item.type ) );
			dos_text_row ( rows, L"Partition", 0x1BE + static_cast < uint64_t > ( i ) * 16, 16, value.text ( ), meaning.text ( ) );

		}

	}

	dos_field ( file, rows, L"Signature", 510, 2, L"55AAh marks a bootable sector" );

}

bool ui::dos_header_rows ( const loader::binary& file, base::list < header_row >& rows ) {

	switch ( file.type ) {

		case loader::format::MZ:
			mz_header_rows ( file, rows );
			return true;

		case loader::format::NE:
			ne_header_rows ( file, rows );
			return true;

		case loader::format::LE:
		case loader::format::LX:
			le_header_rows ( file, rows );
			return true;

		case loader::format::BOOT:
			boot_header_rows ( file, rows );
			return true;

		default:
			return false;

	}

}
