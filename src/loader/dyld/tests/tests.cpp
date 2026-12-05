#include "loader/dyld/tests/tests.h"
#include "loader/dyld/cache/cache.h"
#include "base/strings/strings.h"

void loader::dyld_test_cache ( crash_bytes& out ) {

	out.ascii ( "dyld_v1  arm64e", true );
	out.u32 ( 0x200 );
	out.u32 ( 1 );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.zeros ( 0x1C0 - out.at ( ) );
	out.u32 ( 0x220 );
	out.u32 ( 1 );
	out.zeros ( 0x200 - out.at ( ) );
	out.u64 ( 0x180000000ull );
	out.u64 ( 0x2000 );
	out.u64 ( 0 );
	out.u32 ( 5 );
	out.u32 ( 5 );
	out.u64 ( 0x180001000ull );
	out.u64 ( 0 );
	out.u64 ( 0 );
	out.u32 ( 0x260 );
	out.u32 ( 0 );
	out.zeros ( 0x260 - out.at ( ) );
	out.ascii ( "/usr/lib/libdemo.dylib", true );
	out.zeros ( 0x1000 - out.at ( ) );
	out.u32 ( 0xFEEDFACF );
	out.u32 ( 0x0100000C );
	out.u32 ( 2 );
	out.u32 ( 6 );
	out.u32 ( 1 );
	out.u32 ( 16 );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.u32 ( 0x80000033 );
	out.u32 ( 16 );
	out.u32 ( 0x1800 );
	out.u32 ( 0x20 );
	out.zeros ( 0x1800 - out.at ( ) );
	out.u8 ( 0 );
	out.u8 ( 2 );
	out.ascii ( "_hello", true );
	out.u8 ( 0x12 );
	out.ascii ( "_world", true );
	out.u8 ( 0x17 );
	out.u8 ( 3 );
	out.u8 ( 0 );
	out.u8 ( 0x80 );
	out.u8 ( 0x01 );
	out.u8 ( 0 );
	out.u8 ( 3 );
	out.u8 ( 0 );
	out.u8 ( 0x80 );
	out.u8 ( 0x04 );
	out.u8 ( 0 );
	out.zeros ( 0x2000 - out.at ( ) );

}

int32_t loader::dyld_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"dyld";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	crash_bytes cache;
	dyld_layout layout;

	dyld_test_cache ( cache );

	out.check ( dyld_cache_file ( cache.bytes.data ( ), cache.bytes.size ( ) ), L"cache magic" );
	out.check ( dyld_header ( cache.bytes.data ( ), cache.bytes.size ( ), layout ) && layout.mappings.count ( ) == 1 && layout.images.count ( ) == 1 && layout.arch == machine::ARM64 && base::same_text ( layout.images [ 0 ].path.get ( ), L"/usr/lib/libdemo.dylib" ), L"cache header, mappings and images" );

	binary file;
	base::writer problem;

	file.open_memory ( cache.bytes.data ( ), cache.bytes.size ( ), L"cache", problem );

	bool named = file.functions.count ( ) == 2 && file.functions [ 0 ].address == 0x180001080ull && base::same_text ( file.functions [ 0 ].name.get ( ), L"hello" ) && file.functions [ 1 ].address == 0x180001200ull && base::same_text ( file.functions [ 1 ].name.get ( ), L"world" );

	out.check ( file.arch == machine::ARM64 && named, L"exports named from the image trie" );
	out.check ( file.sections.count ( ) == 2 && file.sections [ 1 ].execute && file.sections [ 1 ].address == 0x180000000ull, L"mappings become sections" );

	uint8_t plain [ 0x200 ] = { };

	out.check ( !dyld_cache_file ( plain, sizeof ( plain ) ), L"not a cache" );
	out.finish ( );

	return out.failures;

}