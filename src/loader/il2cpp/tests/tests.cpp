#include "loader/il2cpp/tests/tests.h"
#include "loader/il2cpp/binding/binding.h"
#include "base/strings/strings.h"

void loader::il2cpp_test_metadata ( crash_bytes& out, int32_t version ) {

	static const char strings [ ] = "\0Game.dll\0Player\0Game\0Update\0Jump\0hp";
	uint32_t method_size = version >= 31 ? 36 : 32;
	uint32_t strings_at = 0x100;
	uint32_t types_at = strings_at + 0x40;
	uint32_t methods_at = types_at + 88;
	uint32_t fields_at = methods_at + method_size * 2;
	uint32_t images_at = fields_at + 12;

	out.u32 ( 0xFAB11BAF );
	out.u32 ( version );
	out.zeros ( 0x100 - out.at ( ) );
	out.put32 ( 8 + 2 * 8, strings_at );
	out.put32 ( 12 + 2 * 8, sizeof ( strings ) );
	out.put32 ( 8 + 5 * 8, methods_at );
	out.put32 ( 12 + 5 * 8, method_size * 2 );
	out.put32 ( 8 + 11 * 8, fields_at );
	out.put32 ( 12 + 11 * 8, 12 );
	out.put32 ( 8 + 19 * 8, types_at );
	out.put32 ( 12 + 19 * 8, 88 );
	out.put32 ( 8 + 20 * 8, images_at );
	out.put32 ( 12 + 20 * 8, 40 );
	out.raw ( reinterpret_cast < const uint8_t* > ( strings ), sizeof ( strings ) );
	out.zeros ( types_at - out.at ( ) );
	out.u32 ( 10 );
	out.u32 ( 17 );
	out.zeros ( 24 );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.zeros ( 24 );
	out.u16 ( 2 );
	out.u16 ( 0 );
	out.u16 ( 1 );
	out.zeros ( 10 );
	out.u32 ( 0 );
	out.u32 ( 0x02000002 );

	const uint32_t names [ 2 ] = { 22, 29 };

	for ( int32_t i = 0; i < 2; i++ ) {

		out.u32 ( names [ i ] );
		out.u32 ( 0 );
		out.u32 ( 0 );

		if ( method_size == 36 )
			out.u32 ( 0 );

		out.u32 ( 0 );
		out.u32 ( 0xFFFFFFFF );
		out.u32 ( 0x06000001 + i );
		out.u16 ( 6 );
		out.u16 ( 0 );
		out.u16 ( 0 );
		out.u16 ( 0 );

	}

	out.u32 ( 34 );
	out.u32 ( 0 );
	out.u32 ( 0x04000001 );
	out.u32 ( 1 );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.u32 ( 1 );
	out.zeros ( 24 );

}

void loader::il2cpp_test_image ( crash_bytes& out ) {

	out.zeros ( 0x2300 );
	out.put32 ( 0x1010, 0xC3C03148 );
	out.put32 ( 0x1020, 0xC3C03148 );
	out.bytes [ 0x2000 ] = 0;

	const char* name = "Game.dll";

	for ( int32_t i = 0; name [ i ]; i++ )
		out.bytes [ 0x2001 + static_cast < size_t > ( i ) ] = static_cast < uint8_t > ( name [ i ] );

	out.put64 ( 0x2100, 0x180002001ull );
	out.put32 ( 0x2108, 2 );
	out.put64 ( 0x2110, 0x180002200ull );
	out.put64 ( 0x2200, 0x180001010ull );
	out.put64 ( 0x2208, 0x180001020ull );

}

int32_t loader::il2cpp_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"il2cpp";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	for ( int32_t version = 27; version <= 31; version += 4 ) {

		crash_bytes blob;
		il2cpp_metadata m;
		il2cpp_type_view type;
		il2cpp_method_view method;

		il2cpp_test_metadata ( blob, version );

		bool opened = il2cpp_open ( blob.bytes.data ( ), blob.bytes.size ( ), m ) && il2cpp_type_count ( m ) == 1 && il2cpp_method_count ( m ) == 2 && il2cpp_image_count ( m ) == 1 && il2cpp_field_count ( m ) == 1;
		bool typed = opened && il2cpp_type ( m, 0, type ) && base::same_text ( il2cpp_string ( m, type.name ), "Player" ) && base::same_text ( il2cpp_string ( m, type.space ), "Game" ) && type.method_count == 2;
		bool method_ok = typed && il2cpp_method ( m, 1, method ) && method.token == 0x06000002 && base::same_text ( il2cpp_string ( m, method.name ), "Jump" );

		out.check ( opened && typed && method_ok && base::same_text ( il2cpp_string ( m, il2cpp_field_name ( m, 0 ) ), "hp" ), version == 27 ? L"metadata v27 tables" : L"metadata v31 tables" );

	}

	crash_bytes blob;
	crash_bytes image;
	il2cpp_metadata m;
	binary file;

	il2cpp_test_metadata ( blob, 27 );
	il2cpp_open ( blob.bytes.data ( ), blob.bytes.size ( ), m );
	il2cpp_test_image ( image );
	file.data = image.bytes.data ( );
	file.size = image.bytes.size ( );
	file.type = format::PE64;
	file.arch = machine::X64;
	file.base = 0x180000000ull;

	section& head = file.sections.emplace ( );

	head.type = kind::HEADER;
	head.address = file.base;

	const wchar_t* names [ 2 ] = { L".text", L".rdata" };

	for ( int32_t i = 0; i < 2; i++ ) {

		section& made = file.sections.emplace ( );

		base::copy_text ( names [ i ], made.name, 32 );
		made.address = file.base + 0x1000 + static_cast < uint64_t > ( i ) * 0x1000;
		made.offset = 0x1000 + static_cast < uint64_t > ( i ) * 0x1000;
		made.size = i ? 0x300 : 0x1000;
		made.raw = made.size;
		made.read = true;
		made.execute = i == 0;
		made.type = i ? kind::CONSTANT : kind::CODE;

	}

	base::list < il2cpp_module > modules;
	base::list < il2cpp_named > named;

	out.check ( il2cpp_find_modules ( file, m, modules ) == 1 && modules [ 0 ].count == 2 && modules [ 0 ].pointers == 0x180002200ull, L"code gen module found from the image name" );
	out.check ( il2cpp_collect ( file, m, modules, named ) == 2 && named [ 0 ].address == 0x180001010ull && base::same_text ( named [ 0 ].name.get ( ), L"Game.Player$$Update" ) && base::same_text ( named [ 1 ].name.get ( ), L"Game.Player$$Jump" ), L"methods named by token" );

	blob.bytes [ 0 ] = 0;
	out.check ( !il2cpp_open ( blob.bytes.data ( ), blob.bytes.size ( ), m ), L"bad sanity value" );

	file.data = nullptr;
	file.size = 0;
	out.finish ( );

	return out.failures;

}