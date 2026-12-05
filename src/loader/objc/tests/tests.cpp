#include "loader/objc/tests/tests.h"
#include "loader/objc/runtime/runtime.h"
#include "base/strings/strings.h"

void loader::objc_test_image ( crash_bytes& out ) {

	out.zeros ( 0x500 );
	out.put32 ( 0x200, 0x006E7572 );
	out.put32 ( 0x204, 0x706F7473 );
	out.put32 ( 0x208, 0x6B616D00 );
	out.put32 ( 0x20C, 0x00000065 );
	out.put32 ( 0x20E, 0x65736572 );
	out.put32 ( 0x212, 0x00000074 );
	out.put64 ( 0x240, 0x200 );
	out.put64 ( 0x248, 0x204 );
	out.put64 ( 0x250, 0x209 );
	out.put64 ( 0x260, 0x300 );
	out.put64 ( 0x270, 0x3C0 );
	out.put64 ( 0x300, 0x328 );
	out.put64 ( 0x320, 0x350 );
	out.put64 ( 0x348, 0x398 );
	out.put32 ( 0x350, 0 );
	out.put64 ( 0x350 + 24, 0x3F0 );
	out.put64 ( 0x350 + 32, 0x420 );
	out.put32 ( 0x398, 1 );
	out.put64 ( 0x398 + 24, 0x3F0 );
	out.put64 ( 0x398 + 32, 0x460 );
	out.put64 ( 0x3C0, 0x3F8 );
	out.put64 ( 0x3C8, 0x300 );
	out.put64 ( 0x3D0, 0x480 );
	out.put32 ( 0x3F0, 0x67646957 );
	out.put32 ( 0x3F4, 0x00007465 );
	out.put32 ( 0x3F8, 0x6C6F6F54 );
	out.put32 ( 0x3FC, 0x00000073 );
	out.put32 ( 0x420, 24 );
	out.put32 ( 0x424, 2 );
	out.put64 ( 0x428, 0x200 );
	out.put64 ( 0x438, 0x100 );
	out.put64 ( 0x440, 0x204 );
	out.put64 ( 0x450, 0x110 );
	out.put32 ( 0x460, 0x8000000C );
	out.put32 ( 0x464, 1 );
	out.put32 ( 0x468, static_cast < uint32_t > ( 0x250 - 0x468 ) );
	out.put32 ( 0x470, static_cast < uint32_t > ( 0x120 - 0x470 ) );
	out.put32 ( 0x480, 24 );
	out.put32 ( 0x484, 1 );
	out.put64 ( 0x488, 0x20E );
	out.put64 ( 0x498, 0x130 );

}

void loader::objc_test_section ( binary& file, const wchar_t* name, uint64_t address, uint64_t size, bool code ) {

	section& item = file.sections.emplace ( );

	base::copy_text ( name, item.name, 32 );
	item.address = address;
	item.size = size;
	item.raw = size;
	item.offset = address;
	item.read = true;
	item.execute = code;
	item.type = code ? kind::CODE : kind::DATA;

}

void loader::objc_test_names ( crash_report& report ) {

	crash_bytes image;
	binary file;
	objc_counts counts;

	objc_test_image ( image );
	file.data = image.bytes.data ( );
	file.size = image.bytes.size ( );
	file.type = format::MACHO64;
	file.arch = machine::ARM64;
	objc_test_section ( file, L"HEADER", 0, 0x100, false );
	objc_test_section ( file, L"__TEXT,__text", 0x100, 0x100, true );
	objc_test_section ( file, L"__TEXT,__objc_methname", 0x200, 0x40, false );
	objc_test_section ( file, L"__DATA,__objc_selrefs", 0x240, 0x18, false );
	objc_test_section ( file, L"__DATA,__objc_classlist", 0x260, 8, false );
	objc_test_section ( file, L"__DATA,__objc_catlist", 0x270, 8, false );
	objc_test_section ( file, L"__DATA,__objc_data", 0x300, 0x200, false );

	int32_t named = objc_apply ( file, counts );
	bool order = file.functions.count ( ) == 4;
	static const wchar_t* const expected [ 4 ] = { L"-[Widget run]", L"-[Widget stop]", L"+[Widget make]", L"-[Widget(Tools) reset]" };

	for ( int32_t i = 0; order && i < 4; i++ )
		order = file.functions [ static_cast < size_t > ( i ) ].address == 0x100u + i * 0x10u && base::same_text ( file.functions [ static_cast < size_t > ( i ) ].name.get ( ), expected [ i ] );

	report.check ( named == 4 && counts.classes == 1 && counts.categories == 1, L"objc classes and categories" );
	report.check ( order, L"objc method names, relative and absolute lists" );

	const symbol* first = file.label_at ( 0x248 );

	report.check ( counts.selectors == 3 && first && base::same_text ( first->name.get ( ), L"selRef_stop" ), L"objc selector references" );

	file.data = nullptr;
	file.size = 0;

}

void loader::objc_test_pointers ( crash_report& report ) {

	binary file;
	objc_reader r;

	r.file = &file;
	r.low = 0x100000000ull;
	r.high = 0x100010000ull;
	r.base = 0x100000000ull;

	report.check ( r.decode ( 0x100004000ull ) == 0x100004000ull, L"plain pointer" );
	report.check ( r.decode ( 0x0010000000004000ull ) == 0x100004000ull, L"chained 64 offset rebase" );
	report.check ( r.decode ( 0x8000000000000010ull ) == 0, L"chained 64 bind" );

	r.arm64e = true;

	report.check ( r.decode ( 0x8001000000004000ull ) == 0x100004000ull, L"arm64e authenticated rebase" );
	report.check ( r.decode ( 0x4000000000000002ull ) == 0, L"arm64e bind" );
	report.check ( r.decode ( 0x0000000000020000ull ) == 0, L"pointer outside the image" );

}

int32_t loader::objc_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"objc";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	objc_test_names ( out );
	objc_test_pointers ( out );
	out.finish ( );

	return out.failures;

}