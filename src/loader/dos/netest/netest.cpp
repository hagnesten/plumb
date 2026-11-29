#include "loader/dos/netest/netest.h"
#include "loader/dos/detect/detect.h"
#include "loader/dos/ne/ne.h"
#include "loader/dos/resources/resources.h"
#include "loader/dos/tests/tests.h"
#include "base/strings/strings.h"

void loader::ne_test_byte ( base::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value ) );

}

void loader::ne_test_word ( base::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value ) );
	out.push ( static_cast < uint8_t > ( value >> 8 ) );

}

void loader::ne_test_set16 ( base::list < uint8_t >& out, uint64_t at, uint32_t value ) {

	out [ static_cast < size_t > ( at ) ] = static_cast < uint8_t > ( value );
	out [ static_cast < size_t > ( at + 1 ) ] = static_cast < uint8_t > ( value >> 8 );

}

void loader::ne_test_pascal ( base::list < uint8_t >& out, const char* text ) {

	int32_t length = base::text_length ( text );

	out.push ( static_cast < uint8_t > ( length ) );

	for ( int32_t i = 0; i < length; i++ )
		out.push ( static_cast < uint8_t > ( text [ i ] ) );

}

void loader::ne_test_align ( base::list < uint8_t >& out, uint32_t unit ) {

	while ( out.count ( ) % static_cast < int32_t > ( unit ) )
		out.push ( 0 );

}

void loader::ne_test_sample ( base::list < uint8_t >& out, ne_test_layout& layout ) {

	out.clear ( );
	out.resize ( 0x90 );
	out [ 0 ] = 'M';
	out [ 1 ] = 'Z';
	out [ 0x3C ] = 0x40;
	out [ 0x40 ] = 'N';
	out [ 0x41 ] = 'E';
	out [ 0x42 ] = 5;
	out [ 0x43 ] = 1;

	uint64_t ne = 0x40;
	uint64_t resources = static_cast < uint64_t > ( out.count ( ) );

	ne_test_word ( out, 4 );
	ne_test_word ( out, 0x8008 );
	ne_test_word ( out, 2 );
	ne_test_word ( out, 0 );
	ne_test_word ( out, 0 );

	uint64_t first = static_cast < uint64_t > ( out.count ( ) );

	for ( int32_t i = 0; i < 6; i++ )
		ne_test_word ( out, 0 );

	uint64_t second = static_cast < uint64_t > ( out.count ( ) );

	for ( int32_t i = 0; i < 6; i++ )
		ne_test_word ( out, 0 );

	uint64_t custom = static_cast < uint64_t > ( out.count ( ) );

	ne_test_word ( out, 0 );
	ne_test_word ( out, 1 );
	ne_test_word ( out, 0 );
	ne_test_word ( out, 0 );

	uint64_t third = static_cast < uint64_t > ( out.count ( ) );

	for ( int32_t i = 0; i < 6; i++ )
		ne_test_word ( out, 0 );

	ne_test_word ( out, 0 );

	uint64_t hello = static_cast < uint64_t > ( out.count ( ) ) - resources;

	ne_test_pascal ( out, "HELLO" );

	uint64_t mine = static_cast < uint64_t > ( out.count ( ) ) - resources;

	ne_test_pascal ( out, "MY TYPE" );
	ne_test_byte ( out, 0 );

	uint64_t resident = static_cast < uint64_t > ( out.count ( ) );

	ne_test_pascal ( out, "SAMPLE" );
	ne_test_word ( out, 0 );
	ne_test_pascal ( out, "FIXEDPROC" );
	ne_test_word ( out, 1 );
	ne_test_pascal ( out, "MAXVALUE" );
	ne_test_word ( out, 4 );
	ne_test_byte ( out, 0 );

	uint64_t modules = static_cast < uint64_t > ( out.count ( ) );

	ne_test_word ( out, 1 );

	uint64_t names = static_cast < uint64_t > ( out.count ( ) );

	ne_test_byte ( out, 0 );
	ne_test_pascal ( out, "KERNEL" );

	uint64_t version = static_cast < uint64_t > ( out.count ( ) ) - names;

	ne_test_pascal ( out, "GETVERSION" );

	uint64_t entries = static_cast < uint64_t > ( out.count ( ) );

	ne_test_byte ( out, 2 );
	ne_test_byte ( out, 1 );
	ne_test_byte ( out, 1 );
	ne_test_word ( out, 0x0000 );
	ne_test_byte ( out, 1 );
	ne_test_word ( out, 0x0010 );
	ne_test_byte ( out, 1 );
	ne_test_byte ( out, 0xFF );
	ne_test_byte ( out, 1 );
	ne_test_byte ( out, 0xCD );
	ne_test_byte ( out, 0x3F );
	ne_test_byte ( out, 1 );
	ne_test_word ( out, 0x0020 );
	ne_test_byte ( out, 1 );
	ne_test_byte ( out, 0xFE );
	ne_test_byte ( out, 1 );
	ne_test_word ( out, 0x1234 );
	ne_test_byte ( out, 1 );
	ne_test_byte ( out, 2 );
	ne_test_byte ( out, 1 );
	ne_test_word ( out, 0x0004 );
	ne_test_word ( out, 0 );

	uint64_t entries_end = static_cast < uint64_t > ( out.count ( ) );
	uint64_t nonresident = entries_end;

	ne_test_pascal ( out, "Sample NE" );
	ne_test_word ( out, 0 );
	ne_test_pascal ( out, "MOVEPROC" );
	ne_test_word ( out, 3 );
	ne_test_byte ( out, 0 );

	uint64_t nonresident_end = static_cast < uint64_t > ( out.count ( ) );

	ne_test_align ( out, 16 );
	layout.code = static_cast < uint64_t > ( out.count ( ) );

	for ( int32_t i = 0; i < 0x30; i++ )
		ne_test_byte ( out, 0x90 );

	ne_test_set16 ( out, layout.code + 0x02, 0x0008 );
	ne_test_set16 ( out, layout.code + 0x04, 0 );
	ne_test_set16 ( out, layout.code + 0x08, 0xFFFF );
	ne_test_set16 ( out, layout.code + 0x0A, 0 );
	ne_test_set16 ( out, layout.code + 0x0E, 0x0003 );
	ne_test_set16 ( out, layout.code + 0x12, 0xFFFF );
	ne_test_set16 ( out, layout.code + 0x16, 0xD99B );
	ne_test_set16 ( out, layout.code + 0x1A, 0xFFFF );
	out [ static_cast < size_t > ( layout.code + 0x1E ) ] = 0;

	ne_test_word ( out, 6 );

	const uint16_t records [ 6 ] [ 4 ] = {
		{ 0x0203, 0x0002, 1, static_cast < uint16_t > ( version ) },
		{ 0x0405, 0x000E, 2, 4 },
		{ 0x0002, 0x0012, 0xFF, 3 },
		{ 0x0305, 0x0016, 5, 0 },
		{ 0x0105, 0x001A, 1, 7 },
		{ 0x0000, 0x001E, 2, 0x44 },
	};

	for ( int32_t r = 0; r < 6; r++ ) {

		for ( int32_t k = 0; k < 4; k++ )
			ne_test_word ( out, records [ r ] [ k ] );

	}

	ne_test_align ( out, 16 );
	layout.data = static_cast < uint64_t > ( out.count ( ) );

	for ( int32_t i = 0; i < 0x10; i++ )
		ne_test_byte ( out, static_cast < uint32_t > ( 0xA0 + i ) );

	ne_test_align ( out, 16 );

	uint64_t blobs = static_cast < uint64_t > ( out.count ( ) );

	for ( int32_t i = 0; i < 0x30; i++ )
		ne_test_byte ( out, static_cast < uint32_t > ( i ) );

	ne_test_set16 ( out, first, static_cast < uint32_t > ( blobs >> 4 ) );
	ne_test_set16 ( out, first + 2, 1 );
	ne_test_set16 ( out, first + 4, 0x0030 );
	ne_test_set16 ( out, first + 6, 0x8001 );
	ne_test_set16 ( out, second, static_cast < uint32_t > ( ( blobs + 16 ) >> 4 ) );
	ne_test_set16 ( out, second + 2, 1 );
	ne_test_set16 ( out, second + 4, 0x0050 );
	ne_test_set16 ( out, second + 6, static_cast < uint32_t > ( hello ) );
	ne_test_set16 ( out, custom, static_cast < uint32_t > ( mine ) );
	ne_test_set16 ( out, third, static_cast < uint32_t > ( ( blobs + 32 ) >> 4 ) );
	ne_test_set16 ( out, third + 2, 1 );
	ne_test_set16 ( out, third + 6, 0x8005 );

	ne_test_set16 ( out, 0x80, static_cast < uint32_t > ( layout.code >> 4 ) );
	ne_test_set16 ( out, 0x82, 0x30 );
	ne_test_set16 ( out, 0x84, 0x0100 );
	ne_test_set16 ( out, 0x86, 0x30 );
	ne_test_set16 ( out, 0x88, static_cast < uint32_t > ( layout.data >> 4 ) );
	ne_test_set16 ( out, 0x8A, 0x10 );
	ne_test_set16 ( out, 0x8C, 0x0001 );
	ne_test_set16 ( out, 0x8E, 0x10 );

	ne_test_set16 ( out, ne + 4, static_cast < uint32_t > ( entries - ne ) );
	ne_test_set16 ( out, ne + 6, static_cast < uint32_t > ( entries_end - entries ) );
	ne_test_set16 ( out, ne + 12, 0x0002 );
	ne_test_set16 ( out, ne + 14, 2 );
	ne_test_set16 ( out, ne + 16, 0x400 );
	ne_test_set16 ( out, ne + 18, 0x800 );
	ne_test_set16 ( out, ne + 22, 1 );
	ne_test_set16 ( out, ne + 26, 2 );
	ne_test_set16 ( out, ne + 28, 2 );
	ne_test_set16 ( out, ne + 30, 1 );
	ne_test_set16 ( out, ne + 32, static_cast < uint32_t > ( nonresident_end - nonresident ) );
	ne_test_set16 ( out, ne + 34, 0x40 );
	ne_test_set16 ( out, ne + 36, static_cast < uint32_t > ( resources - ne ) );
	ne_test_set16 ( out, ne + 38, static_cast < uint32_t > ( resident - ne ) );
	ne_test_set16 ( out, ne + 40, static_cast < uint32_t > ( modules - ne ) );
	ne_test_set16 ( out, ne + 42, static_cast < uint32_t > ( names - ne ) );
	ne_test_set16 ( out, ne + 44, static_cast < uint32_t > ( nonresident ) );
	ne_test_set16 ( out, ne + 48, 1 );
	ne_test_set16 ( out, ne + 50, 4 );
	ne_test_set16 ( out, ne + 52, 3 );
	out [ static_cast < size_t > ( ne + 54 ) ] = 2;
	ne_test_set16 ( out, ne + 62, 0x0300 );

}

bool loader::ne_test_label ( const binary& file, const wchar_t* name, uint64_t address ) {

	for ( const symbol& item : file.labels ) {

		if ( item.address == address && base::same_text ( item.name.get ( ), name ) )
			return true;

	}

	return false;

}

const loader::exported* loader::ne_test_export ( const binary& file, uint32_t ordinal ) {

	for ( const exported& item : file.exports ) {

		if ( item.ordinal == ordinal )
			return &item;

	}

	return nullptr;

}

bool loader::ne_test_relocations ( ) {

	base::list < uint8_t > bytes;
	ne_test_layout layout;
	binary file;

	ne_test_sample ( bytes, layout );
	dos_view ( file, bytes.data ( ), bytes.size ( ), L"sample16.exe" );

	if ( !dos_parse ( file ) || file.type != format::NE || file.entry != 0x10000 )
		return false;

	uint64_t code = layout.code;

	if ( file.read16 ( code + 0x02 ) != 0x0004 || file.read16 ( code + 0x04 ) != 0x1004 || file.read16 ( code + 0x08 ) != 0x0004 || file.read16 ( code + 0x0A ) != 0x1004 )
		return false;

	if ( file.read16 ( code + 0x0E ) != 0x0007 || file.read16 ( code + 0x12 ) != 0x1000 || file.read16 ( code + 0x16 ) != 0xD99B || file.read16 ( code + 0x1A ) != 0x0000 || file.byte ( code + 0x1E ) != 0x44 )
		return false;

	if ( !ne_test_label ( file, L"FIDRQQ_1000_0016", 0x10016 ) || !ne_test_label ( file, L"KERNEL.GETVERSION", 0x10044 ) || !ne_test_label ( file, L"KERNEL.7", 0x10040 ) )
		return false;

	bool noted = false;

	for ( const base::text& line : file.notes ) {

		if ( base::starts_with ( line.get ( ), line.size ( ), L"Floating-point fixups 1 left unpatched: FIDRQQ 1." ) )
			noted = true;

	}

	return noted && file.modules.count ( ) == 1 && file.imports.count ( ) == 2;

}

bool loader::ne_test_exports ( ) {

	base::list < uint8_t > bytes;
	ne_test_layout layout;
	binary file;

	ne_test_sample ( bytes, layout );
	dos_view ( file, bytes.data ( ), bytes.size ( ), L"sample16.exe" );

	if ( !dos_parse ( file ) || file.exports.count ( ) != 5 )
		return false;

	const exported* fixed = ne_test_export ( file, 1 );
	const exported* bare = ne_test_export ( file, 2 );
	const exported* moved = ne_test_export ( file, 3 );
	const exported* constant = ne_test_export ( file, 4 );
	const exported* data = ne_test_export ( file, 5 );

	if ( !fixed || !bare || !moved || !constant || !data )
		return false;

	if ( !base::same_text ( fixed->name.get ( ), L"FIXEDPROC" ) || fixed->address != 0x10000 )
		return false;

	if ( !base::same_text ( bare->name.get ( ), L"Ordinal_2" ) || bare->address != 0x10010 )
		return false;

	if ( !base::same_text ( moved->name.get ( ), L"MOVEPROC" ) || moved->address != 0x10020 )
		return false;

	if ( !base::same_text ( constant->name.get ( ), L"MAXVALUE" ) || constant->address != 0 )
		return false;

	if ( !base::same_text ( data->name.get ( ), L"Ordinal_5" ) || data->address != 0x10034 )
		return false;

	int32_t code = 0;

	for ( const symbol& item : file.functions ) {

		if ( item.type == symbol_kind::EXPORT )
			code++;

		if ( item.type == symbol_kind::EXPORT && item.address == 0x10034 )
			return false;

	}

	return code == 3;

}

bool loader::ne_test_resources ( ) {

	base::list < uint8_t > bytes;
	ne_test_layout layout;
	binary file;

	ne_test_sample ( bytes, layout );
	dos_view ( file, bytes.data ( ), bytes.size ( ), L"sample16.exe" );

	if ( !dos_parse ( file ) )
		return false;

	ne_info info;
	base::list < ne_resource > items;

	if ( !ne_read ( file, info ) )
		return false;

	ne_read_resources ( file, info, items );

	if ( items.count ( ) != 3 || items [ 0 ].type != 8 || items [ 0 ].id != 1 || items [ 0 ].length != 16 || items [ 0 ].flags != 0x0030 )
		return false;

	if ( items [ 1 ].type != 8 || !base::same_text ( items [ 1 ].id_name.get ( ), L"HELLO" ) || !base::same_text ( items [ 2 ].type_name.get ( ), L"MY TYPE" ) || items [ 2 ].id != 5 )
		return false;

	if ( !ne_test_label ( file, L"RT_FONT_1", 0x10050 ) || !ne_test_label ( file, L"RT_FONT_HELLO", 0x10060 ) || !ne_test_label ( file, L"MY_TYPE_5", 0x10070 ) )
		return false;

	uint64_t offset = 0;

	if ( !file.offset_of ( 0x10061, offset ) || file.byte ( offset ) != 0x11 )
		return false;

	int32_t listed = 0;

	for ( const base::text& line : file.notes ) {

		if ( base::starts_with ( line.get ( ), line.size ( ), L"Resources 3: RT_FONT 2 MY_TYPE 1." ) || base::starts_with ( line.get ( ), line.size ( ), L"Resource RT_FONT_HELLO at 1005:0010, 16 bytes" ) )
			listed++;

	}

	return listed == 2;

}

int32_t loader::ne_test_real ( const wchar_t* path, bool fonts, int32_t& checked ) {

	binary file;
	base::writer problem;

	if ( !file.open ( path, problem ) )
		return 0;

	checked++;

	if ( file.type != format::NE )
		return 1;

	for ( const exported& item : file.exports ) {

		if ( item.name.empty ( ) || !item.ordinal )
			return 1;

		if ( item.address && file.section_at ( item.address ) < 0 )
			return 1;

	}

	ne_info info;
	base::list < ne_resource > items;

	ne_read ( file, info );
	ne_read_resources ( file, info, items );

	if ( fonts ) {

		int32_t font = 0;
		int32_t directory = 0;

		for ( const ne_resource& item : items ) {

			if ( item.type == 8 )
				font++;

			if ( item.type == 7 )
				directory++;

			if ( item.offset >= file.size )
				return 1;

			base::writer label;
			bool placed = false;

			ne_resource_label ( item, label );

			for ( const symbol& mark : file.labels ) {

				uint64_t offset = 0;

				if ( base::same_text ( mark.name.get ( ), label.text ( ) ) && file.offset_of ( mark.address, offset ) && offset == item.offset )
					placed = true;

			}

			if ( !placed )
				return 1;

		}

		return font && directory ? 0 : 1;

	}

	return file.exports.count ( ) ? 0 : 1;

}

int32_t loader::ne_self_test ( wchar_t* report, int32_t room ) {

	int32_t failures = 0;
	int32_t passed = 0;
	int32_t used = 0;
	int32_t real = 0;
	base::writer line;

	auto check = [ & ] ( bool ok, const wchar_t* name ) {

		if ( ok ) {

			passed++;

			return;

		}

		failures++;
		line.add ( L"FAIL ne " ).add ( name ).add ( L"\n" );

	};

	check ( ne_test_relocations ( ), L"relocations" );
	check ( ne_test_exports ( ), L"exports" );
	check ( ne_test_resources ( ), L"resources" );

	int32_t before = real;

	check ( ne_test_real ( L"C:\\Windows\\SysWOW64\\compobj.dll", false, real ) == 0, L"compobj.dll" );
	check ( ne_test_real ( L"C:\\Windows\\Fonts\\coure.fon", true, real ) == 0, L"coure.fon" );
	check ( ne_test_real ( L"C:\\Windows\\Fonts\\sserife.fon", true, real ) == 0, L"sserife.fon" );

	line.add ( L"ne: " ).number ( passed ).add ( L" passed, " ).number ( failures ).add ( L" failed, real files " ).number ( real - before );

	for ( const wchar_t* at = line.text ( ); *at && used < room - 1; at++ )
		report [ used++ ] = *at;

	if ( room > 0 )
		report [ used ] = 0;

	return failures;

}
