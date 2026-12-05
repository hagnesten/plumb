#include "loader/unreal/tests/tests.h"
#include "loader/unreal/detect/detect.h"
#include "loader/unreal/objects/objects.h"
#include "base/strings/strings.h"

void loader::unreal_test_memory ( crash_bytes& out ) {

	static const char* const names [ 5 ] = { "None", "ByteProperty", "Class", "Package", "MyActor" };

	out.zeros ( 0x51000 );
	out.put32 ( 0x10008, 0 );
	out.put32 ( 0x1000C, 48 );
	out.put64 ( 0x10010, 0x20000 );

	uint32_t at = 0x20000;

	for ( const char* name : names ) {

		uint32_t length = static_cast < uint32_t > ( base::text_length ( name ) );

		out.bytes [ at ] = static_cast < uint8_t > ( ( length << 6 ) & 0xFF );
		out.bytes [ at + 1 ] = static_cast < uint8_t > ( length >> 2 );

		for ( uint32_t k = 0; k < length; k++ )
			out.bytes [ at + 2 + k ] = static_cast < uint8_t > ( name [ k ] );

		at += ( 2 + length + 1 ) & ~1u;

	}

	out.put64 ( 0x30010, 0x31000 );
	out.put32 ( 0x30020, 2 );
	out.put32 ( 0x30024, 2 );
	out.put64 ( 0x31000, 0x32000 );
	out.put64 ( 0x32000, 0x40000 );
	out.put64 ( 0x32018, 0x41000 );
	out.put64 ( 0x40010, 0x41000 );
	out.put32 ( 0x40018, 19 );
	out.put64 ( 0x41010, 0x41000 );
	out.put32 ( 0x41018, 10 );

	static const uint8_t code [ 15 ] = { 0x48, 0x8B, 0x05, 0, 0, 0, 0, 0x48, 0x8B, 0x0C, 0xC8, 0x48, 0x8D, 0x04, 0xD1 };

	for ( int32_t k = 0; k < 15; k++ )
		out.bytes [ 0x50000 + static_cast < size_t > ( k ) ] = code [ k ];

	out.put32 ( 0x50003, static_cast < uint32_t > ( 0x30010 - ( 0x50000 + 7 ) ) );

	static const char version [ ] = "++UE5+Release-5.3";

	for ( int32_t k = 0; version [ k ]; k++ )
		out.bytes [ 0x42000 + static_cast < size_t > ( k ) * 2 ] = static_cast < uint8_t > ( version [ k ] );

}

void loader::unreal_test_sections ( binary& file, crash_bytes& memory ) {

	file.data = memory.bytes.data ( );
	file.size = memory.bytes.size ( );
	file.type = format::MINIDUMP;
	file.arch = machine::X64;

	section& head = file.sections.emplace ( );

	head.type = kind::HEADER;

	const uint64_t starts [ 2 ] = { 0x10000, 0x50000 };
	const uint64_t sizes [ 2 ] = { 0x33000, 0x100 };

	for ( int32_t i = 0; i < 2; i++ ) {

		section& made = file.sections.emplace ( );

		made.address = starts [ i ];
		made.offset = starts [ i ];
		made.size = sizes [ i ];
		made.raw = sizes [ i ];
		made.read = true;
		made.execute = i == 1;
		made.type = i ? kind::CODE : kind::DATA;

	}

}

int32_t loader::unreal_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"unreal";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	crash_bytes memory;
	binary file;

	unreal_test_memory ( memory );
	unreal_test_sections ( file, memory );

	uint64_t pool = unreal_find_pool ( file );
	base::list < unreal_name > names;

	out.check ( pool == 0x10000 && unreal_walk_names ( file, pool, 100, names ) == 5, L"name pool found and walked" );
	out.check ( names.count ( ) == 5 && names [ 3 ].index == 14 && base::same_text ( unreal_name_of ( names, 19 ), L"MyActor" ) && !unreal_name_of ( names, 20 ), L"name indices" );

	uint64_t array = unreal_find_objects ( file );
	base::list < unreal_object > objects;

	out.check ( array == 0x30000 && unreal_walk_objects ( file, array, 100, objects ) == 2 && objects [ 0 ].name == 19 && objects [ 0 ].class_name == 10, L"object array found and walked" );

	wchar_t version [ 32 ];

	out.check ( unreal_version ( file, version, 32 ) && base::same_text ( version, L"5.3" ), L"engine version string" );
	out.check ( unreal_dump_apply ( file ) && file.labels.count ( ) == 4 && !file.notes.empty ( ) && base::contains_folded ( file.notes [ 0 ].get ( ), L"5 FName entries" ), L"dump names and objects labelled" );

	memory.bytes [ 0x20002 ] = 'X';
	out.check ( !unreal_find_pool ( file ), L"no pool without the first entries" );

	file.data = nullptr;
	file.size = 0;
	out.finish ( );

	return out.failures;

}