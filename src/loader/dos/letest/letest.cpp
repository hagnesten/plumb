#include "loader/dos/letest/letest.h"
#include "loader/dos/le/le.h"
#include "loader/dos/exepack/exepack.h"
#include "loader/dos/fixups/fixups.h"
#include "loader/dos/tests/tests.h"
#include "base/strings/strings.h"

const uint8_t loader::le_test_compressed [ ] = {
	0x10, 0x41, 0x42, 0x43, 0x44,
	0x00, 0x03, 0x55,
	0x89, 0x04, 0x78, 0x79,
	0xC6, 0x00,
	0x47, 0x11, 0x01, 0x7A,
	0x26, 0x00,
	0x00, 0x00,
};

const int32_t loader::le_test_compressed_size = static_cast < int32_t > ( sizeof ( le_test_compressed ) );

const uint8_t loader::le_test_expanded [ ] = {
	0x41, 0x42, 0x43, 0x44, 0x55, 0x55, 0x55, 0x78, 0x79, 0x41, 0x42, 0x43, 0x41, 0x42, 0x43, 0x44,
	0x7A, 0x41, 0x42, 0x43, 0x44, 0x55, 0x44, 0x55, 0x44, 0x55,
};

const int32_t loader::le_test_expanded_size = static_cast < int32_t > ( sizeof ( le_test_expanded ) );

const uint8_t loader::le_test_iterated [ ] = {
	0x03, 0x00, 0x02, 0x00, 0x61, 0x62,
	0x01, 0x00, 0x03, 0x00, 0x78, 0x79, 0x7A,
	0x00, 0x00, 0x00, 0x00,
};

const int32_t loader::le_test_iterated_size = static_cast < int32_t > ( sizeof ( le_test_iterated ) );

const uint8_t loader::le_test_records [ ] = {
	0x00, 0x00, 0x00, 0x00, 0x01, 0x34, 0x12,
	0x02, 0x00, 0x02, 0x00, 0x03,
	0x03, 0x00, 0x04, 0x00, 0x03, 0x20, 0x00,
	0x05, 0x00, 0x08, 0x00, 0x01, 0xF0, 0x01,
	0x06, 0x10, 0x0A, 0x00, 0x01, 0x00, 0x02, 0x00, 0x00,
	0x07, 0x44, 0x10, 0x00, 0x01, 0x00, 0x00, 0x03, 0x05, 0x00,
	0x08, 0x00, 0x14, 0x00, 0x01, 0x00, 0x01,
	0x07, 0x81, 0x18, 0x00, 0x01, 0x05,
	0x07, 0x01, 0x1C, 0x00, 0x01, 0x23, 0x01,
	0x07, 0x11, 0x20, 0x00, 0x02, 0x07, 0x00, 0x00, 0x00,
	0x08, 0x02, 0x24, 0x00, 0x02, 0x00, 0x00,
	0x07, 0x36, 0x28, 0x00, 0x01, 0x09, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00,
	0x07, 0x03, 0x2C, 0x00, 0x03,
	0x07, 0x43, 0x30, 0x00, 0x06, 0x00,
	0x27, 0x00, 0x03, 0x01, 0x40, 0x00, 0x34, 0x00, 0x38, 0x00, 0x3C, 0x00,
	0x07, 0x08, 0x40, 0x00, 0x01, 0x00, 0x00,
	0x13, 0x00, 0x48, 0x00, 0x01, 0x80, 0x00,
};

const int32_t loader::le_test_records_size = static_cast < int32_t > ( sizeof ( le_test_records ) );

const uint8_t loader::le_test_code16_records [ ] = { 0x03, 0x00, 0x11, 0x00, 0x03, 0x40, 0x00 };

const int32_t loader::le_test_code16_records_size = static_cast < int32_t > ( sizeof ( le_test_code16_records ) );

const uint8_t loader::le_test_entries [ ] = {
	0x01, 0x00,
	0x01, 0x01, 0x03, 0x00, 0x01, 0x40, 0x00,
	0x01, 0x83, 0x01, 0x00, 0x01, 0x00, 0x04, 0x00, 0x00,
	0x01, 0x02, 0x03, 0x00, 0x01, 0x50, 0x00, 0x00, 0x00,
	0x02, 0x04, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x00, 0x55, 0x00, 0x00, 0x00,
	0x00,
};

const int32_t loader::le_test_entries_size = static_cast < int32_t > ( sizeof ( le_test_entries ) );

const uint8_t loader::le_test_le_records [ ] = {
	0x07, 0x00, 0x00, 0x00, 0x01, 0x10, 0x00,
	0x08, 0x02, 0x04, 0x00, 0x01, 0x00, 0x00,
};

const int32_t loader::le_test_le_records_size = static_cast < int32_t > ( sizeof ( le_test_le_records ) );

void loader::le_test_put ( base::list < uint8_t >& out, uint64_t at, uint32_t value, int32_t size ) {

	for ( int32_t i = 0; i < size; i++ )
		out [ static_cast < size_t > ( at + static_cast < uint64_t > ( i ) ) ] = static_cast < uint8_t > ( value >> ( i * 8 ) );

}

void loader::le_test_copy ( base::list < uint8_t >& out, uint64_t at, const uint8_t* bytes, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		out [ static_cast < size_t > ( at + static_cast < uint64_t > ( i ) ) ] = bytes [ i ];

}

uint64_t loader::le_test_name ( base::list < uint8_t >& out, uint64_t at, const char* text, int32_t ordinal ) {

	int32_t length = base::text_length ( text );

	out [ static_cast < size_t > ( at ) ] = static_cast < uint8_t > ( length );

	for ( int32_t i = 0; i < length; i++ )
		out [ static_cast < size_t > ( at + 1 + static_cast < uint64_t > ( i ) ) ] = static_cast < uint8_t > ( text [ i ] );

	at += 1 + static_cast < uint64_t > ( length );

	if ( ordinal >= 0 ) {

		le_test_put ( out, at, static_cast < uint32_t > ( ordinal ), 2 );
		at += 2;

	}

	return at;

}

void loader::le_test_object ( base::list < uint8_t >& out, uint64_t at, uint32_t size, uint32_t base_address, uint32_t flags, uint32_t first, uint32_t count ) {

	le_test_put ( out, at, size, 4 );
	le_test_put ( out, at + 4, base_address, 4 );
	le_test_put ( out, at + 8, flags, 4 );
	le_test_put ( out, at + 12, first, 4 );
	le_test_put ( out, at + 16, count, 4 );

}

void loader::le_test_lx_page ( base::list < uint8_t >& out, uint64_t at, uint32_t offset, uint32_t size, uint32_t flags ) {

	le_test_put ( out, at, offset, 4 );
	le_test_put ( out, at + 4, size, 2 );
	le_test_put ( out, at + 6, flags, 2 );

}

void loader::le_test_header ( base::list < uint8_t >& out, bool lx, uint32_t pages, uint32_t objects, uint32_t page_size, uint32_t shift ) {

	uint64_t h = 0x80;

	out [ 0 ] = 'M';
	out [ 1 ] = 'Z';
	le_test_put ( out, 0x3C, 0x80, 4 );
	out [ h ] = 'L';
	out [ h + 1 ] = lx ? 'X' : 'E';
	le_test_put ( out, h + 8, 2, 2 );
	le_test_put ( out, h + 10, lx ? 1 : 4, 2 );
	le_test_put ( out, h + 20, pages, 4 );
	le_test_put ( out, h + 24, 1, 4 );
	le_test_put ( out, h + 40, page_size, 4 );
	le_test_put ( out, h + 44, shift, 4 );
	le_test_put ( out, h + 64, 0xB0, 4 );
	le_test_put ( out, h + 68, objects, 4 );
	le_test_put ( out, h + 72, 0x100, 4 );
	le_test_put ( out, h + 76, 0x400, 4 );
	le_test_put ( out, h + 88, 0x140, 4 );
	le_test_put ( out, h + 92, 0x180, 4 );
	le_test_put ( out, h + 104, 0x1C0, 4 );
	le_test_put ( out, h + 108, 0x1E0, 4 );
	le_test_put ( out, h + 112, 0x2C0, 4 );
	le_test_put ( out, h + 120, 0x2D0, 4 );
	le_test_put ( out, h + 128, 0x400, 4 );

}

void loader::le_test_build_lx ( base::list < uint8_t >& out ) {

	uint64_t h = 0x80;
	uint32_t fixups [ 8 ] = { 0, 0, 0, 0, 0, 0, 0, 0 };

	out.clear ( );
	out.resize ( 0x780 );
	le_test_header ( out, true, 7, 3, 0x100, 0 );
	le_test_put ( out, h + 116, 2, 4 );
	le_test_put ( out, h + 136, 0x380, 4 );
	le_test_put ( out, h + 140, 0x20, 4 );
	le_test_object ( out, h + 0xB0, 0x500, 0x10000, 0x2005, 1, 5 );
	le_test_object ( out, h + 0xC8, 0x100, 0, 0x2003, 6, 1 );
	le_test_object ( out, h + 0xE0, 0x80, 0, 0x0005, 7, 1 );
	le_test_lx_page ( out, h + 0x100, 0, 0x100, LE_PAGE_LEGAL );
	le_test_lx_page ( out, h + 0x108, 0x100, static_cast < uint32_t > ( le_test_iterated_size ), LE_PAGE_ITERATED );
	le_test_lx_page ( out, h + 0x110, 0x120, static_cast < uint32_t > ( le_test_compressed_size ), LE_PAGE_COMPRESSED );
	le_test_lx_page ( out, h + 0x118, 0, 0, LE_PAGE_ZERO );
	le_test_lx_page ( out, h + 0x120, 0, 0, LE_PAGE_INVALID );
	le_test_lx_page ( out, h + 0x128, 0x200, 0x100, LE_PAGE_LEGAL );
	le_test_lx_page ( out, h + 0x130, 0x300, 0x80, LE_PAGE_LEGAL );

	uint64_t at = le_test_name ( out, h + 0x140, "LXTEST", 0 );

	at = le_test_name ( out, at, "Code16", 2 );
	at = le_test_name ( out, at, "Code32", 3 );
	le_test_name ( out, at, "FwdName", 5 );
	le_test_copy ( out, h + 0x180, le_test_entries, le_test_entries_size );
	fixups [ 6 ] = static_cast < uint32_t > ( le_test_records_size );
	fixups [ 7 ] = static_cast < uint32_t > ( le_test_records_size + le_test_code16_records_size );

	for ( int32_t i = 0; i < 8; i++ )
		le_test_put ( out, h + 0x1C0 + static_cast < uint64_t > ( i ) * 4, fixups [ i ], 4 );

	le_test_copy ( out, h + 0x1E0, le_test_records, le_test_records_size );
	le_test_copy ( out, h + 0x1E0 + static_cast < uint64_t > ( le_test_records_size ), le_test_code16_records, le_test_code16_records_size );
	at = le_test_name ( out, h + 0x2C0, "MODA", -1 );
	le_test_name ( out, at, "MODB", -1 );
	at = le_test_name ( out, h + 0x2D0, "DosWrite", -1 );
	le_test_name ( out, at, "Second", -1 );
	at = le_test_name ( out, 0x380, "LX test image", 0 );
	le_test_name ( out, at, "Gate", 4 );

	for ( uint32_t i = 0; i < 0x100; i++ )
		out [ 0x400 + i ] = static_cast < uint8_t > ( i ^ 0x5A );

	le_test_copy ( out, 0x500, le_test_iterated, le_test_iterated_size );
	le_test_copy ( out, 0x520, le_test_compressed, le_test_compressed_size );
	le_test_put ( out, 0x600 + 0x40, ( 0x044u << 20 ) | 0x10, 4 );
	le_test_put ( out, 0x600 + 0x44, ( 0xFFFu << 20 ) | 0x20, 4 );

	for ( uint32_t i = 0; i < 0x80; i++ )
		out [ 0x700 + i ] = 0x90;

	out [ 0x710 ] = 0x9A;
	out [ 0x740 ] = 0xCB;

}

void loader::le_test_build_le ( base::list < uint8_t >& out ) {

	uint64_t h = 0x80;

	out.clear ( );
	out.resize ( 0x640 );
	le_test_header ( out, false, 3, 2, 0x100, 0x40 );
	le_test_put ( out, h + 116, 1, 4 );
	le_test_object ( out, h + 0xB0, 0x200, 0x10000, 0x2005, 1, 2 );
	le_test_object ( out, h + 0xC8, 0x40, 0, 0x2003, 3, 1 );
	le_test_put ( out, h + 0x100, 0x00010000, 4 );
	le_test_put ( out, h + 0x104, 0x01020000, 4 );
	le_test_put ( out, h + 0x108, 0x00030000, 4 );

	uint64_t at = le_test_name ( out, h + 0x140, "LETEST", 0 );

	le_test_name ( out, at, "Start", 1 );
	out [ h + 0x180 ] = 1;
	out [ h + 0x181 ] = 3;
	le_test_put ( out, h + 0x182, 1, 2 );
	out [ h + 0x184 ] = 1;
	le_test_put ( out, h + 0x185, 0x20, 4 );
	le_test_put ( out, h + 0x1CC, static_cast < uint32_t > ( le_test_le_records_size ), 4 );
	le_test_copy ( out, h + 0x1E0, le_test_le_records, le_test_le_records_size );
	le_test_name ( out, h + 0x2C0, "VMM", -1 );
	le_test_name ( out, h + 0x2D0, "Get_Cur_VM_Handle", -1 );

	for ( uint32_t i = 0; i < 0x100; i++ )
		out [ 0x400 + i ] = static_cast < uint8_t > ( i ^ 0xA5 );

	le_test_copy ( out, 0x500, le_test_iterated, le_test_iterated_size );

	for ( uint32_t i = 0; i < 0x40; i++ )
		out [ 0x600 + i ] = 0xEE;

}

bool loader::le_test_value ( const binary& file, uint64_t linear, int32_t size, uint32_t expected ) {

	uint64_t offset = 0;

	if ( !file.offset_of ( linear, offset ) || offset + static_cast < uint64_t > ( size ) > file.size )
		return false;

	uint32_t value = size == 4 ? file.read32 ( offset ) : ( size == 2 ? file.read16 ( offset ) : file.byte ( offset ) );

	return value == expected;

}

bool loader::le_test_label ( const binary& file, uint64_t address, const wchar_t* name ) {

	for ( const symbol& item : file.labels ) {

		if ( item.address == address && base::same_text ( item.name.get ( ), name ) )
			return true;

	}

	return false;

}

const loader::exported* loader::le_test_export ( const binary& file, uint32_t ordinal ) {

	for ( const exported& item : file.exports ) {

		if ( item.ordinal == ordinal )
			return &item;

	}

	return nullptr;

}

bool loader::le_test_exepack ( ) {

	uint8_t out [ 64 ];

	if ( !exepack_compressed ( le_test_compressed, static_cast < uint32_t > ( le_test_compressed_size ), out, 64 ) )
		return false;

	for ( int32_t i = 0; i < 64; i++ ) {

		uint8_t want = i < le_test_expanded_size ? le_test_expanded [ i ] : 0;

		if ( out [ i ] != want )
			return false;

	}

	uint8_t bad [ ] = { 0x02, 0x10 };

	if ( exepack_compressed ( bad, 2, out, 64 ) )
		return false;

	uint8_t over [ ] = { 0x00, 0x50, 0x41 };

	if ( exepack_compressed ( over, 3, out, 64 ) )
		return false;

	uint8_t cut [ ] = { 0x47, 0x11 };

	return !exepack_compressed ( cut, 2, out, 64 );

}

bool loader::le_test_iterate ( ) {

	uint8_t out [ 16 ];
	const char* want = "abababxyz";

	if ( !exepack_iterated ( le_test_iterated, static_cast < uint32_t > ( le_test_iterated_size ), out, 16 ) )
		return false;

	for ( int32_t i = 0; i < 16; i++ ) {

		if ( out [ i ] != ( i < 9 ? static_cast < uint8_t > ( want [ i ] ) : 0 ) )
			return false;

	}

	uint8_t big [ ] = { 0x10, 0x00, 0x02, 0x00, 0x61, 0x62 };

	return !exepack_iterated ( big, 6, out, 16 );

}

bool loader::le_test_words ( ) {

	uint8_t words [ 6 ] = { 0x58, 0, 0, 0, 0, 0 };

	exepack_copy_words ( words, 1, 1, 3 );

	if ( words [ 1 ] != 0x58 || words [ 2 ] != 0x58 || words [ 3 ] != 0 )
		return false;

	uint8_t pairs [ 8 ] = { 1, 2, 0, 0, 0, 0, 0, 0 };

	exepack_copy_words ( pairs, 2, 2, 6 );

	if ( pairs [ 2 ] != 1 || pairs [ 3 ] != 2 || pairs [ 4 ] != 1 || pairs [ 5 ] != 2 || pairs [ 6 ] != 1 || pairs [ 7 ] != 2 )
		return false;

	uint8_t moved [ 5 ] = { 7, 8, 0, 0, 0 };

	exepack_move ( moved, 2, 1, 3 );

	if ( moved [ 2 ] != 8 || moved [ 3 ] != 0 || moved [ 4 ] != 0 )
		return false;

	uint8_t far_copy [ 12 ] = { 1, 2, 3, 4, 5, 6, 0, 0, 0, 0, 0, 0 };

	exepack_copy_words ( far_copy, 6, 6, 6 );

	for ( int32_t i = 0; i < 6; i++ ) {

		if ( far_copy [ 6 + i ] != i + 1 )
			return false;

	}

	return true;

}

bool loader::le_test_malformed ( ) {

	base::list < uint8_t > bytes;
	binary file;
	base::list < le_fixup > fixups;

	le_test_build_lx ( bytes );
	dos_view ( file, bytes.data ( ), bytes.size ( ), L"broken.dll" );

	le_info info;

	if ( !le_read ( file, info ) )
		return false;

	uint64_t cut = 0;

	if ( le_record ( file, info.at + info.fixup_records, info.at + info.fixup_records + 5, 6, fixups ) != cut || !fixups.empty ( ) )
		return false;

	bytes [ 0x80 + 0x44 ] = 0xFF;
	bytes [ 0x80 + 0x45 ] = 0xFF;

	binary huge;

	dos_view ( huge, bytes.data ( ), bytes.size ( ), L"huge.dll" );

	return !le_read ( huge, info );

}

bool loader::le_test_lx_pages ( ) {

	base::list < uint8_t > bytes;
	binary file;

	le_test_build_lx ( bytes );
	dos_view ( file, bytes.data ( ), bytes.size ( ), L"LXTEST.DLL" );

	if ( !le_parse ( file ) || file.type != format::LX || file.code_bits != 32 || file.entry != 0x10000 || file.sections.count ( ) != 5 )
		return false;

	for ( uint32_t i = 0; i < 0x100; i++ ) {

		if ( !le_test_value ( file, 0x10000 + i, 1, ( i ^ 0x5A ) & 0xFF ) )
			return false;

	}

	const char* want = "abababxyz";

	for ( uint32_t i = 0; i < 0x100; i++ ) {

		if ( !le_test_value ( file, 0x10100 + i, 1, i < 9 ? static_cast < uint32_t > ( want [ i ] ) : 0 ) )
			return false;

		if ( !le_test_value ( file, 0x10200 + i, 1, i < static_cast < uint32_t > ( le_test_expanded_size ) ? le_test_expanded [ i ] : 0 ) )
			return false;

		if ( !le_test_value ( file, 0x10300 + i, 1, 0 ) || !le_test_value ( file, 0x10400 + i, 1, 0 ) )
			return false;

	}

	for ( const base::text& note : file.notes ) {

		if ( base::same_text ( note.get ( ), L"Pages: 3 legal, 1 iterated, 1 compressed, 1 zero-filled, 1 invalid, 0 range, 0 unreadable." ) )
			return true;

	}

	return false;

}

bool loader::le_test_lx_fixups ( ) {

	base::list < uint8_t > bytes;
	binary file;

	le_test_build_lx ( bytes );
	dos_view ( file, bytes.data ( ), bytes.size ( ), L"LXTEST.DLL" );

	if ( !le_parse ( file ) )
		return false;

	uint64_t d = 0x20000;

	if ( !le_test_value ( file, d, 1, 0x34 ) || !le_test_value ( file, d + 2, 2, 0x3000 ) || !le_test_value ( file, d + 4, 2, 0x20 ) || !le_test_value ( file, d + 6, 2, 0x3000 ) )
		return false;

	if ( !le_test_value ( file, d + 8, 2, 0x01F0 ) || !le_test_value ( file, d + 0x0A, 4, 0x10200 ) || !le_test_value ( file, d + 0x0E, 2, 0 ) )
		return false;

	if ( !le_test_value ( file, d + 0x10, 4, 0x10305 ) || !le_test_value ( file, d + 0x14, 4, 0xFFFF00E8u ) )
		return false;

	if ( !le_test_value ( file, d + 0x18, 4, 0x40000 ) || !le_test_value ( file, d + 0x1C, 4, 0x40008 ) || !le_test_value ( file, d + 0x20, 4, 0x40010 ) )
		return false;

	if ( !le_test_value ( file, d + 0x24, 4, 0x1FFEC ) || !le_test_value ( file, d + 0x28, 4, 0x4001C ) || !le_test_value ( file, d + 0x2C, 4, 0x10400 ) || !le_test_value ( file, d + 0x30, 4, 0x40004 ) )
		return false;

	if ( !le_test_value ( file, d + 0x34, 4, 0x10040 ) || !le_test_value ( file, d + 0x38, 4, 0x10040 ) || !le_test_value ( file, d + 0x3C, 4, 0x10040 ) )
		return false;

	if ( !le_test_value ( file, d + 0x40, 4, 0x10010 ) || !le_test_value ( file, d + 0x44, 4, 0x10020 ) || !le_test_value ( file, d + 0x48, 2, 0x80 ) || !le_test_value ( file, d + 0x4A, 2, 0x1000 ) )
		return false;

	if ( !le_test_value ( file, 0x30011, 2, 0x40 ) || !le_test_value ( file, 0x30013, 2, 0x3000 ) )
		return false;

	if ( file.imports.count ( ) != 6 || file.modules.count ( ) != 2 || file.modules [ 0 ].count != 4 || file.modules [ 1 ].count != 2 )
		return false;

	if ( !le_test_label ( file, 0x40000, L"MODA.5" ) || !le_test_label ( file, 0x40004, L"MODA.85" ) || !le_test_label ( file, 0x40008, L"MODA.291" ) || !le_test_label ( file, 0x4000C, L"MODA.Second" ) )
		return false;

	if ( !le_test_label ( file, 0x40010, L"MODB.7" ) || !le_test_label ( file, 0x40014, L"MODB.DosWrite" ) )
		return false;

	for ( const base::text& note : file.notes ) {

		if ( base::same_text ( note.get ( ), L"Fixups: 18 records, 20 sites, 21 applied (13 internal, 3 by ordinal, 2 by name, 2 through entries, 2 chained), 0 unresolved, 0 malformed; entries 5, imported modules 2, imports 6." ) )
			return true;

	}

	return false;

}

bool loader::le_test_lx_entries ( ) {

	base::list < uint8_t > bytes;
	binary file;

	le_test_build_lx ( bytes );
	dos_view ( file, bytes.data ( ), bytes.size ( ), L"LXTEST.DLL" );

	if ( !le_parse ( file ) || file.exports.count ( ) != 5 )
		return false;

	const exported* code16 = le_test_export ( file, 2 );
	const exported* code32 = le_test_export ( file, 3 );
	const exported* gate = le_test_export ( file, 4 );
	const exported* named = le_test_export ( file, 5 );
	const exported* numbered = le_test_export ( file, 6 );

	if ( le_test_export ( file, 1 ) || !code16 || !code32 || !gate || !named || !numbered )
		return false;

	if ( code16->address != 0x30040 || !base::same_text ( code16->name.get ( ), L"Code16" ) || !code16->forward.empty ( ) )
		return false;

	if ( code32->address != 0x10400 || !base::same_text ( code32->name.get ( ), L"Code32" ) )
		return false;

	if ( gate->address != 0x30050 || !base::same_text ( gate->name.get ( ), L"Gate" ) )
		return false;

	if ( named->address || !base::same_text ( named->name.get ( ), L"FwdName" ) || !base::same_text ( named->forward.get ( ), L"MODB.DosWrite" ) )
		return false;

	if ( numbered->address || !base::same_text ( numbered->name.get ( ), L"Ordinal_6" ) || !base::same_text ( numbered->forward.get ( ), L"MODA.#85" ) )
		return false;

	int32_t code = 0;

	for ( const symbol& item : file.functions ) {

		if ( item.type == symbol_kind::EXPORT && ( item.address == 0x30040 || item.address == 0x10400 || item.address == 0x30050 ) )
			code++;

	}

	base::list < le_entry_point > entries;
	le_info info;

	if ( code != 3 || !le_read ( file, info ) )
		return false;

	le_read_entries ( file, info, entries );

	return entries.count ( ) == 5 && entries [ 0 ].type == 1 && entries [ 1 ].type == 3 && entries [ 2 ].type == 2 && entries [ 2 ].gate == 0 && entries [ 3 ].type == 4 && entries [ 3 ].module == 2 && entries [ 4 ].value == 0x55;

}

bool loader::le_test_le_image ( ) {

	base::list < uint8_t > bytes;
	binary file;

	le_test_build_le ( bytes );
	dos_view ( file, bytes.data ( ), bytes.size ( ), L"TEST.VXD" );

	if ( !le_parse ( file ) || file.type != format::LE || file.code_bits != 32 )
		return false;

	for ( uint32_t i = 0; i < 0x100; i++ ) {

		if ( !le_test_value ( file, 0x10000 + i, 1, ( i ^ 0xA5 ) & 0xFF ) )
			return false;

	}

	const char* want = "abababxyz";

	for ( uint32_t i = 0; i < 9; i++ ) {

		if ( !le_test_value ( file, 0x10100 + i, 1, static_cast < uint32_t > ( want [ i ] ) ) )
			return false;

	}

	if ( !le_test_value ( file, 0x20000, 4, 0x10010 ) || !le_test_value ( file, 0x20004, 4, 0xFFF8 ) || !le_test_value ( file, 0x20008, 1, 0xEE ) || !le_test_value ( file, 0x20040, 1, 0 ) )
		return false;

	const exported* start = le_test_export ( file, 1 );

	return start && start->address == 0x10020 && base::same_text ( start->name.get ( ), L"Start" ) && le_test_label ( file, 0x30000, L"VMM.Get_Cur_VM_Handle" ) && file.imports.count ( ) == 1;

}

bool loader::le_test_bare ( ) {

	base::list < uint8_t > bytes;
	binary file;

	bytes.resize ( 0x140 );
	bytes [ 0 ] = 'L';
	bytes [ 1 ] = 'X';
	le_test_put ( bytes, 8, 2, 2 );
	le_test_put ( bytes, 10, 1, 2 );
	le_test_put ( bytes, 40, 0x1000, 4 );
	le_test_put ( bytes, 88, 0xB0, 4 );
	le_test_put ( bytes, 92, 0xC0, 4 );
	le_test_put ( bytes, 112, 0xE0, 4 );
	le_test_put ( bytes, 116, 1, 4 );
	le_test_put ( bytes, 120, 0xF0, 4 );

	uint64_t at = le_test_name ( bytes, 0xB0, "FWD", 0 );

	le_test_name ( bytes, at, "puts", 2 );
	bytes [ 0xC0 ] = 2;
	bytes [ 0xC1 ] = 0x84;
	bytes [ 0xC4 ] = 1;
	le_test_put ( bytes, 0xC5, 1, 2 );
	le_test_put ( bytes, 0xC7, 17, 4 );
	bytes [ 0xCB ] = 0;
	le_test_put ( bytes, 0xCC, 1, 2 );
	le_test_put ( bytes, 0xCE, 5, 4 );
	le_test_name ( bytes, 0xE0, "LIBC066", -1 );
	bytes [ 0xF0 ] = 0;
	le_test_name ( bytes, 0xF5, "puts", -1 );
	dos_view ( file, bytes.data ( ), bytes.size ( ), L"FWD.DLL" );

	if ( !le_parse ( file ) || file.type != format::LX || file.exports.count ( ) != 2 )
		return false;

	const exported* first = le_test_export ( file, 1 );
	const exported* second = le_test_export ( file, 2 );

	return first && second && base::same_text ( first->name.get ( ), L"Ordinal_1" ) && base::same_text ( first->forward.get ( ), L"LIBC066.#17" ) && base::same_text ( second->name.get ( ), L"puts" ) && base::same_text ( second->forward.get ( ), L"LIBC066.puts" );

}

int32_t loader::le_self_test ( wchar_t* report, int32_t room ) {

	int32_t failures = 0;
	int32_t total = 0;
	int32_t used = 0;
	base::writer line;

	auto check = [ & ] ( bool ok, const wchar_t* name ) {

		total++;

		if ( ok )
			return;

		failures++;
		line.add ( L"FAIL le/lx " ).add ( name ).add ( L"\n" );

	};

	check ( le_test_exepack ( ), L"exepack2" );
	check ( le_test_iterate ( ), L"exepack1" );
	check ( le_test_words ( ), L"copy forms" );
	check ( le_test_malformed ( ), L"malformed" );
	check ( le_test_lx_pages ( ), L"lx pages" );
	check ( le_test_lx_fixups ( ), L"lx fixups" );
	check ( le_test_lx_entries ( ), L"lx entries" );
	check ( le_test_le_image ( ), L"le image" );
	check ( le_test_bare ( ), L"bare lx forwarders" );

	line.add ( L"le/lx: " ).number ( total - failures ).add ( L" passed, " ).number ( failures ).add ( L" failed" );

	for ( const wchar_t* at = line.text ( ); *at && used < room - 1; at++ )
		report [ used++ ] = *at;

	if ( room > 0 )
		report [ used ] = 0;

	return failures;

}
