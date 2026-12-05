#include "loader/dos/tests/tests.h"
#include "loader/dos/detect/detect.h"
#include "loader/dos/segments/segments.h"
#include "loader/dos/mz/mz.h"
#include "loader/dos/com/com.h"
#include "loader/dos/boot/boot.h"

const uint8_t loader::dos_mz_sample [ ] = {
	0x4D, 0x5A, 0x50, 0x00, 0x01, 0x00, 0x02, 0x00, 0x03, 0x00, 0x10, 0x00, 0xFF, 0xFF, 0x02, 0x00,
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1C, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
	0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xB8, 0x01, 0x00, 0x8E, 0xD8, 0x9A, 0x00, 0x00, 0x01, 0x00, 0xB4, 0x4C, 0xCD, 0x21, 0x90, 0x90,
	0xCB, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

const int32_t loader::dos_mz_sample_size = static_cast < int32_t > ( sizeof ( dos_mz_sample ) );

const uint8_t loader::dos_mz_data_sample [ ] = {
	0x4D, 0x5A, 0x4F, 0x00, 0x01, 0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x03, 0x00,
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1C, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
	0xB8, 0x02, 0x00, 0x8E, 0xD8, 0xBA, 0x00, 0x00, 0xB4, 0x09, 0xCD, 0x21, 0xE8, 0x05, 0x00, 0xB8,
	0x00, 0x4C, 0xCD, 0x21, 0xB4, 0x02, 0xB2, 0x21, 0xCD, 0x21, 0xC3, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x20, 0x66, 0x72, 0x6F, 0x6D, 0x20, 0x44, 0x4F, 0x53, 0x24,
};

const int32_t loader::dos_mz_data_sample_size = static_cast < int32_t > ( sizeof ( dos_mz_data_sample ) );

const uint8_t loader::dos_com_sample [ ] = { 0xB4, 0x09, 0xBA, 0x08, 0x01, 0xCD, 0x21, 0xC3, 'H', 'i', '$' };

const int32_t loader::dos_com_sample_size = static_cast < int32_t > ( sizeof ( dos_com_sample ) );

void loader::dos_view ( binary& file, const uint8_t* bytes, uint64_t size, const wchar_t* name ) {

	file.data = bytes;
	file.size = size;
	file.name.set ( name );

}

bool loader::dos_split_is ( const binary& file, uint64_t linear, const wchar_t* text ) {

	wchar_t got [ 16 ];

	if ( real_text ( file, linear, got, 16 ) <= 0 )
		return false;

	int32_t i = 0;

	while ( got [ i ] && got [ i ] == text [ i ] )
		i++;

	return got [ i ] == text [ i ];

}

void loader::dos_boot_sample ( base::list < uint8_t >& out, bool volume ) {

	out.clear ( );
	out.resize ( 512 );

	static const uint8_t code [ ] = { 0xFA, 0x31, 0xC0, 0x8E, 0xD8, 0x8E, 0xD0, 0xBC, 0x00, 0x7C, 0xFB, 0xB4, 0x0E, 0xB0, 0x41, 0xCD, 0x10, 0xF4, 0xEB, 0xFD };
	uint64_t start = volume ? 0x3E : 0;

	if ( volume ) {

		static const uint8_t head [ ] = { 0xEB, 0x3C, 0x90, 'M', 'S', 'D', 'O', 'S', '5', '.', '0', 0x00, 0x02, 0x01, 0x01, 0x00, 0x02, 0xE0, 0x00, 0x40, 0x0B, 0xF0, 0x09, 0x00, 0x12, 0x00, 0x02, 0x00 };

		for ( uint64_t i = 0; i < sizeof ( head ); i++ )
			out [ static_cast < size_t > ( i ) ] = head [ i ];

	} else {

		out [ 0x1BE ] = 0x80;
		out [ 0x1C2 ] = 0x0C;
		out [ 0x1C7 ] = 0x08;
		out [ 0x1CC ] = 0x10;

	}

	for ( uint64_t i = 0; i < sizeof ( code ); i++ )
		out [ static_cast < size_t > ( start + i ) ] = code [ i ];

	out [ 510 ] = 0x55;
	out [ 511 ] = 0xAA;

}

bool loader::dos_check_mz ( ) {

	binary file;

	dos_view ( file, dos_mz_sample, static_cast < uint64_t > ( dos_mz_sample_size ), L"sample.exe" );

	if ( !dos_parse ( file ) || file.type != format::MZ || file.code_bits != 16 || file.entry != 0x10000 )
		return false;

	if ( file.data [ 0x31 ] != 0x01 || file.data [ 0x32 ] != 0x10 || file.data [ 0x38 ] != 0x01 || file.data [ 0x39 ] != 0x10 )
		return false;

	if ( file.sections.count ( ) != 4 || file.sections [ 1 ].address != 0x10000 || file.sections [ 2 ].address != 0x10010 || file.sections [ 3 ].type != kind::EMPTY )
		return false;

	uint64_t offset = 0;

	if ( !file.offset_of ( 0x10010, offset ) || offset != 0x40 || file.data [ offset ] != 0xCB )
		return false;

	return dos_split_is ( file, 0x10000, L"1000:0000" ) && dos_split_is ( file, 0x10010, L"1001:0000" ) && dos_split_is ( file, 0x1000C, L"1000:000C" ) && dos_split_is ( file, 0x10120, L"1002:0100" );

}

bool loader::dos_check_mz_data ( ) {

	binary file;

	dos_view ( file, dos_mz_data_sample, static_cast < uint64_t > ( dos_mz_data_sample_size ), L"hello.exe" );

	if ( !dos_parse ( file ) || file.sections.count ( ) < 3 )
		return false;

	int32_t code = file.section_at ( 0x10000 );
	int32_t data = file.section_at ( 0x10020 );

	return code > 0 && data > 0 && code != data && file.sections [ static_cast < size_t > ( code ) ].type == kind::CODE && file.sections [ static_cast < size_t > ( data ) ].type == kind::DATA && !file.sections [ static_cast < size_t > ( data ) ].execute && dos_check_mz ( );

}

bool loader::dos_check_com ( ) {

	binary file;

	dos_view ( file, dos_com_sample, static_cast < uint64_t > ( dos_com_sample_size ), L"HELLO.COM" );

	if ( !dos_parse ( file ) || file.type != format::COM || file.entry != 0x10100 || file.sections.count ( ) < 2 || file.sections [ 1 ].address != 0x10100 )
		return false;

	uint64_t offset = 0;

	if ( !file.offset_of ( 0x10108, offset ) || offset != 8 || !dos_split_is ( file, 0x10100, L"1000:0100" ) )
		return false;

	binary other;

	dos_view ( other, dos_com_sample, static_cast < uint64_t > ( dos_com_sample_size ), L"hello.bin" );

	return !dos_parse ( other );

}

bool loader::dos_check_boot ( bool volume ) {

	base::list < uint8_t > bytes;
	binary file;

	dos_boot_sample ( bytes, volume );
	dos_view ( file, bytes.data ( ), bytes.size ( ), L"sector.bin" );

	if ( !dos_parse ( file ) || file.type != format::BOOT || file.entry != 0x7C00 || !dos_split_is ( file, 0x7C00, L"0000:7C00" ) )
		return false;

	int32_t code = -1;

	for ( int32_t i = 0; i < file.sections.count ( ); i++ ) {

		if ( file.sections [ static_cast < size_t > ( i ) ].type == kind::CODE && code < 0 )
			code = i;

	}

	if ( volume )
		return file.sections.count ( ) == 5 && file.sections [ 2 ].type == kind::DATA && file.sections [ 2 ].address == 0x7C03 && file.sections [ 3 ].address == 0x7C3E;

	uint64_t offset = 0;

	return file.sections.count ( ) == 4 && code == 1 && file.sections [ 2 ].address == 0x7DBE && file.sections [ 2 ].type == kind::DATA && file.offset_of ( 0x7DBE, offset ) && offset == 0x1BE && file.labels.count ( ) >= 5;

}

int32_t loader::dos_self_test ( wchar_t* report, int32_t room ) {

	int32_t failures = 0;
	int32_t used = 0;
	base::writer line;

	auto check = [ & ] ( bool ok, const wchar_t* name ) {

		if ( ok )
			return;

		failures++;
		line.add ( L"FAIL dos loader " ).add ( name ).add ( L"\n" );

	};

	check ( dos_check_mz ( ), L"mz" );
	check ( dos_check_mz_data ( ), L"mz data segment" );
	check ( dos_check_com ( ), L"com" );
	check ( dos_check_boot ( false ), L"mbr" );
	check ( dos_check_boot ( true ), L"vbr" );

	line.add ( L"dos loaders: " ).number ( 5 - failures ).add ( L" passed, " ).number ( failures ).add ( L" failed" );

	for ( const wchar_t* at = line.text ( ); *at && used < room - 1; at++ )
		report [ used++ ] = *at;

	if ( room > 0 )
		report [ used ] = 0;

	return failures;

}
