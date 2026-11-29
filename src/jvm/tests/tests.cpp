#include "jvm/tests/tests.h"
#include "jvm/decoder/decoder.h"
#include "jvm/printer/printer.h"
#include "loader/jvm/archive/archive.h"
#include "loader/jvm/classfile/classfile.h"
#include "loader/jvm/names/names.h"
#include "loader/jvm/image/image.h"
#include "base/inflate/inflate.h"
#include "base/strings/strings.h"

const jvm::text_case jvm::text_cases [ ] = {
	{ { 0x00 }, 1, 0, L"nop" },
	{ { 0x10, 0xF6 }, 2, 0, L"bipush -10" },
	{ { 0x11, 0x03, 0xE8 }, 3, 0, L"sipush 1000" },
	{ { 0x12, 0x07 }, 2, 0, L"ldc #7" },
	{ { 0x14, 0x00, 0x0A }, 3, 0, L"ldc2_w #10" },
	{ { 0x15, 0x04 }, 2, 0, L"iload 4" },
	{ { 0x2A }, 1, 0, L"aload_0" },
	{ { 0x84, 0x01, 0xFF }, 3, 0, L"iinc 1, -1" },
	{ { 0xA7, 0x00, 0x05 }, 3, 0, L"goto 5" },
	{ { 0x99, 0xFF, 0xFD }, 3, 4, L"ifeq 1" },
	{ { 0xC8, 0x00, 0x01, 0x00, 0x00 }, 5, 0, L"goto_w 65536" },
	{ { 0xC4, 0x84, 0x01, 0x00, 0x03, 0xE8 }, 6, 0, L"iinc 256, 1000" },
	{ { 0xC4, 0x19, 0x01, 0x2C }, 4, 0, L"aload 300" },
	{ { 0xBC, 0x0A }, 2, 0, L"newarray int" },
	{ { 0xBD, 0x00, 0x02 }, 3, 0, L"anewarray #2" },
	{ { 0xB6, 0x00, 0x01 }, 3, 0, L"invokevirtual #1" },
	{ { 0xB9, 0x00, 0x05, 0x02, 0x00 }, 5, 0, L"invokeinterface #5, 2" },
	{ { 0xBA, 0x00, 0x07, 0x00, 0x00 }, 5, 0, L"invokedynamic #7" },
	{ { 0xC5, 0x00, 0x03, 0x02 }, 4, 0, L"multianewarray #3, 2" },
	{ { 0xAA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x12 }, 24, 0, L"tableswitch { 0: 16, 1: 18, default: 20 }" },
	{ { 0xAB, 0x00, 0x00, 0x00, 0x0C, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x08 }, 17, 3, L"lookupswitch { 5: 11, default: 15 }" },
	{ { 0xB1 }, 1, 0, L"return" },
	{ { 0xBF }, 1, 0, L"athrow" },
	{ { 0xCB }, 1, 0, nullptr },
	{ { 0xC4, 0x60, 0x00, 0x00 }, 4, 0, nullptr },
	{ { 0xAA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x01 }, 16, 0, nullptr },
	{ { 0x11, 0x03 }, 2, 0, nullptr },
};

const int32_t jvm::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const uint8_t jvm::sample_class [ ] = {
	0xCA, 0xFE, 0xBA, 0xBE, 0x00, 0x00, 0x00, 0x34, 0x00, 0x0D,
	0x0A, 0x00, 0x02, 0x00, 0x03,
	0x07, 0x00, 0x04,
	0x0C, 0x00, 0x05, 0x00, 0x06,
	0x01, 0x00, 0x01, 0x54,
	0x01, 0x00, 0x01, 0x66,
	0x01, 0x00, 0x03, 0x28, 0x29, 0x56,
	0x01, 0x00, 0x04, 0x43, 0x6F, 0x64, 0x65,
	0x08, 0x00, 0x09,
	0x01, 0x00, 0x02, 0x68, 0x69,
	0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05,
	0x01, 0x00, 0x01, 0x78,
	0x00, 0x21, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
	0x00, 0x09, 0x00, 0x05, 0x00, 0x06, 0x00, 0x01,
	0x00, 0x07, 0x00, 0x00, 0x00, 0x1A,
	0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06,
	0x12, 0x08, 0xB8, 0x00, 0x01, 0xB1,
	0x00, 0x01, 0x00, 0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x00,
	0x00, 0x00,
	0x00, 0x00,
};

const int32_t jvm::sample_class_size = sizeof ( sample_class );

void jvm::test_put16 ( base::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value ) );
	out.push ( static_cast < uint8_t > ( value >> 8 ) );

}

void jvm::test_put32 ( base::list < uint8_t >& out, uint32_t value ) {

	test_put16 ( out, value & 0xFFFF );
	test_put16 ( out, value >> 16 );

}

void jvm::test_make_zip ( base::list < uint8_t >& out, const uint8_t* content, uint32_t size, bool deflated ) {

	const char* name = "T.class";
	uint32_t crc = base::crc32 ( content, size );
	uint32_t packed = deflated ? size + 5 : size;

	out.clear ( );
	test_put32 ( out, 0x04034B50u );
	test_put16 ( out, 20 );
	test_put16 ( out, 0 );
	test_put16 ( out, deflated ? 8 : 0 );
	test_put32 ( out, 0 );
	test_put32 ( out, crc );
	test_put32 ( out, packed );
	test_put32 ( out, size );
	test_put16 ( out, 7 );
	test_put16 ( out, 0 );

	for ( int32_t i = 0; i < 7; i++ )
		out.push ( static_cast < uint8_t > ( name [ i ] ) );

	if ( deflated ) {

		out.push ( 1 );
		test_put16 ( out, size );
		test_put16 ( out, ~size & 0xFFFF );

	}

	for ( uint32_t i = 0; i < size; i++ )
		out.push ( content [ i ] );

	uint32_t directory = static_cast < uint32_t > ( out.size ( ) );

	test_put32 ( out, 0x02014B50u );
	test_put16 ( out, 20 );
	test_put16 ( out, 20 );
	test_put16 ( out, 0 );
	test_put16 ( out, deflated ? 8 : 0 );
	test_put32 ( out, 0 );
	test_put32 ( out, crc );
	test_put32 ( out, packed );
	test_put32 ( out, size );
	test_put16 ( out, 7 );
	test_put16 ( out, 0 );
	test_put16 ( out, 0 );
	test_put16 ( out, 0 );
	test_put16 ( out, 0 );
	test_put32 ( out, 0 );
	test_put32 ( out, 0 );

	for ( int32_t i = 0; i < 7; i++ )
		out.push ( static_cast < uint8_t > ( name [ i ] ) );

	uint32_t length = static_cast < uint32_t > ( out.size ( ) ) - directory;

	test_put32 ( out, 0x06054B50u );
	test_put16 ( out, 0 );
	test_put16 ( out, 0 );
	test_put16 ( out, 1 );
	test_put16 ( out, 1 );
	test_put32 ( out, length );
	test_put32 ( out, directory );
	test_put16 ( out, 0 );

}

void jvm::test_put64 ( base::list < uint8_t >& out, uint64_t value ) {

	test_put32 ( out, static_cast < uint32_t > ( value ) );
	test_put32 ( out, static_cast < uint32_t > ( value >> 32 ) );

}

void jvm::test_make_zip64 ( base::list < uint8_t >& out, const uint8_t* content, uint32_t size ) {

	const char* names [ 2 ] = { "T.class", "L.class" };
	uint32_t crc = base::crc32 ( content, size );
	uint64_t locals [ 2 ] = { };

	out.clear ( );

	for ( int32_t k = 0; k < 2; k++ ) {

		locals [ k ] = out.size ( );
		test_put32 ( out, 0x04034B50u );
		test_put16 ( out, 45 );
		test_put16 ( out, k ? 1 : 8 );
		test_put16 ( out, 0 );
		test_put32 ( out, 0 );
		test_put32 ( out, k ? crc : 0 );
		test_put32 ( out, k ? size : 0 );
		test_put32 ( out, k ? size : 0 );
		test_put16 ( out, 7 );
		test_put16 ( out, 0 );

		for ( int32_t i = 0; i < 7; i++ )
			out.push ( static_cast < uint8_t > ( names [ k ] [ i ] ) );

		for ( uint32_t i = 0; i < size; i++ )
			out.push ( k ? static_cast < uint8_t > ( content [ i ] ^ 0x5A ) : content [ i ] );

		if ( !k ) {

			test_put32 ( out, 0x08074B50u );
			test_put32 ( out, crc );
			test_put32 ( out, size );
			test_put32 ( out, size );

		}

	}

	uint64_t directory = out.size ( );

	for ( int32_t k = 0; k < 2; k++ ) {

		test_put32 ( out, 0x02014B50u );
		test_put16 ( out, 45 );
		test_put16 ( out, 45 );
		test_put16 ( out, k ? 1 : 8 );
		test_put16 ( out, 0 );
		test_put32 ( out, 0 );
		test_put32 ( out, crc );
		test_put32 ( out, k ? size : 0xFFFFFFFFu );
		test_put32 ( out, k ? size : 0xFFFFFFFFu );
		test_put16 ( out, 7 );
		test_put16 ( out, k ? 0 : 28 );
		test_put16 ( out, 0 );
		test_put16 ( out, 0 );
		test_put16 ( out, 0 );
		test_put32 ( out, 0 );
		test_put32 ( out, k ? static_cast < uint32_t > ( locals [ k ] ) : 0xFFFFFFFFu );

		for ( int32_t i = 0; i < 7; i++ )
			out.push ( static_cast < uint8_t > ( names [ k ] [ i ] ) );

		if ( !k ) {

			test_put16 ( out, 0x0001 );
			test_put16 ( out, 24 );
			test_put64 ( out, size );
			test_put64 ( out, size );
			test_put64 ( out, locals [ k ] );

		}

	}

	uint64_t length = out.size ( ) - directory;
	uint64_t record = out.size ( );

	test_put32 ( out, 0x06064B50u );
	test_put64 ( out, 44 );
	test_put16 ( out, 45 );
	test_put16 ( out, 45 );
	test_put32 ( out, 0 );
	test_put32 ( out, 0 );
	test_put64 ( out, 2 );
	test_put64 ( out, 2 );
	test_put64 ( out, length );
	test_put64 ( out, directory );
	test_put32 ( out, 0x07064B50u );
	test_put32 ( out, 0 );
	test_put64 ( out, record );
	test_put32 ( out, 1 );
	test_put32 ( out, 0x06054B50u );
	test_put16 ( out, 0 );
	test_put16 ( out, 0 );
	test_put16 ( out, 0xFFFF );
	test_put16 ( out, 0xFFFF );
	test_put32 ( out, 0xFFFFFFFFu );
	test_put32 ( out, 0xFFFFFFFFu );
	test_put16 ( out, 0 );

}

int32_t jvm::self_test ( wchar_t* report, int32_t room ) {

	text_line out = { report, room, 0 };
	int32_t passed = 0;
	int32_t failures = 0;

	if ( report && room > 0 ) {

		while ( report [ out.length ] && out.length < room - 1 )
			out.length++;

	}

	auto check = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failures++;

		if ( report ) {

			out.put ( L"jvm fail: " );
			out.put ( what );
			out.put ( L"\n" );

		}

	};

	for ( int32_t i = 0; i < text_case_count; i++ ) {

		const text_case& item = text_cases [ i ];
		instruction ins;
		wchar_t text [ 200 ] = { };
		bool ok = decode ( item.bytes, item.length, test_base + item.at, test_base, ins ) && ins.length == item.length;

		if ( ok )
			format_text ( ins, text, 200 );

		if ( item.text ? ( ok && base::same_text ( text, item.text ) ) : !ok ) {

			passed++;

			continue;

		}

		failures++;

		if ( report ) {

			out.put ( L"jvm fail: got \"" );
			out.put ( ok ? text : L"(bad)" );
			out.put ( L"\" want \"" );
			out.put ( item.text ? item.text : L"(bad)" );
			out.put ( L"\"\n" );

		}

	}

	loader::jvm::model source;

	source.data = sample_class;
	source.size = static_cast < uint64_t > ( sample_class_size );
	source.base = test_base;

	bool parsed = source.add_class ( 0, static_cast < uint32_t > ( sample_class_size ) );

	source.finish ( );
	check ( parsed && source.classes.count ( ) == 1 && source.methods.count ( ) == 1 && source.bodies == 1, L"class file parse" );

	if ( parsed && source.methods.count ( ) == 1 ) {

		base::writer text;

		loader::jvm::pool_comment ( source, 0, 1, text );
		check ( base::same_text ( text.text ( ), L"Method f:()V" ), L"pool method comment" );
		text.clear ( );
		loader::jvm::pool_comment ( source, 0, 8, text );
		check ( base::same_text ( text.text ( ), L"String hi" ), L"pool string comment" );
		text.clear ( );
		loader::jvm::pool_comment ( source, 0, 10, text );
		check ( base::same_text ( text.text ( ), L"long 5l" ), L"pool long comment" );
		text.clear ( );
		loader::jvm::method_header ( source, 0, text );
		check ( base::same_text ( text.text ( ), L"public static void T::f()" ), L"method header" );
		check ( source.resolve ( 0, 1 ) == 0, L"method reference resolves" );
		check ( source.methods [ 0 ].code_size == 6 && source.methods [ 0 ].handler_count == 1 && source.handler_at ( 0, 0 ).target == 5, L"code attribute and handlers" );

	}

	base::list < uint8_t > zip;
	base::list < loader::jvm::zip_entry > entries;
	base::list < uint8_t > unpacked;

	test_make_zip64 ( zip, sample_class, static_cast < uint32_t > ( sample_class_size ) );

	bool wide = loader::jvm::zip_entries ( zip.data ( ), zip.size ( ), entries ) && entries.count ( ) == 2 && entries [ 0 ].size == static_cast < uint64_t > ( sample_class_size ) && entries [ 0 ].packed == static_cast < uint64_t > ( sample_class_size ) && entries [ 0 ].local == 0;

	check ( wide, L"zip64 end records and extra fields" );

	bool described = wide && ( entries [ 0 ].flags & 8 ) && loader::jvm::zip_extract ( zip.data ( ), zip.size ( ), entries [ 0 ], unpacked ) && unpacked.count ( ) == sample_class_size;

	for ( int32_t i = 0; described && i < sample_class_size; i++ )
		described = unpacked [ static_cast < size_t > ( i ) ] == sample_class [ i ];

	check ( described, L"zip data descriptor entry" );
	check ( wide && loader::jvm::zip_encrypted ( entries [ 1 ] ) && !loader::jvm::zip_extract ( zip.data ( ), zip.size ( ), entries [ 1 ], unpacked ), L"zip encrypted entry refused" );

	for ( int32_t round = 0; round < 2; round++ ) {

		test_make_zip ( zip, sample_class, static_cast < uint32_t > ( sample_class_size ), round == 1 );

		bool listed = loader::jvm::zip_entries ( zip.data ( ), zip.size ( ), entries ) && entries.count ( ) == 1 && loader::jvm::zip_name_ends ( zip.data ( ), entries [ 0 ], ".class" );
		bool extracted = listed && loader::jvm::zip_extract ( zip.data ( ), zip.size ( ), entries [ 0 ], unpacked ) && unpacked.count ( ) == sample_class_size;

		for ( int32_t i = 0; extracted && i < sample_class_size; i++ )
			extracted = unpacked [ static_cast < size_t > ( i ) ] == sample_class [ i ];

		check ( extracted, round ? L"zip deflate entry" : L"zip stored entry" );

		if ( round == 1 ) {

			loader::binary file;

			file.data = zip.data ( );
			file.size = zip.size ( );

			bool opened = loader::jvm::parse ( file );

			check ( opened && file.type == loader::format::JAVA_ARCHIVE && file.sections.count ( ) == 1 && file.functions.count ( ) == 1 && base::same_text ( file.functions [ 0 ].name.get ( ), L"T::f" ), L"jar image" );
			loader::jvm::release ( file );

		}

		zip [ zip.size ( ) / 2 ] ^= 0x40;
		check ( !loader::jvm::zip_entries ( zip.data ( ), zip.size ( ), entries ) || !loader::jvm::zip_extract ( zip.data ( ), zip.size ( ), entries [ 0 ], unpacked ), L"zip crc check" );

	}

	if ( report ) {

		out.put ( L"jvm: " );
		put_decimal ( out, passed );
		out.put ( L" passed, " );
		put_decimal ( out, failures );
		out.put ( L" failed\n" );

	}

	return failures;

}
