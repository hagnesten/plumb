#include "loader/kernel/tests/tests.h"
#include "loader/kernel/unpack/unpack.h"
#include "loader/kernel/kallsyms/kallsyms.h"
#include "loader/kernel/modules/modules.h"
#include "base/inflate/inflate.h"
#include "base/strings/strings.h"

void loader::kernel_gzip ( crash_bytes& out, const uint8_t* data, uint32_t count, bool named ) {

	out.u8 ( 0x1F );
	out.u8 ( 0x8B );
	out.u8 ( 8 );
	out.u8 ( named ? 8 : 0 );
	out.u32 ( 0 );
	out.u8 ( 0 );
	out.u8 ( 3 );

	if ( named )
		out.ascii ( "inner.bin", true );

	out.u8 ( 1 );
	out.u16 ( count );
	out.u16 ( ~count & 0xFFFF );
	out.raw ( data, count );
	out.u32 ( base::crc32 ( data, count ) );
	out.u32 ( count );

}

void loader::kernel_symbol_text ( int32_t index, int32_t total, char* out, int32_t room ) {

	int32_t n = 0;

	auto put = [ & ] ( const char* text ) {

		for ( int32_t i = 0; text [ i ] && n < room - 1; i++ )
			out [ n++ ] = text [ i ];

	};

	if ( index == 0 )
		put ( "Tstartup_64" );
	else if ( index == 1 )
		put ( "tdo_one" );
	else if ( index == 2 )
		put ( "Tsys_read" );
	else if ( index == 3 ) {

		put ( "T" );

		for ( int32_t i = 0; i < 200; i++ )
			put ( "q" );

	} else {

		put ( index >= total - 5 ? "Ddata_" : "tfn_" );

		char digits [ 12 ];
		int32_t d = 0;

		for ( int32_t v = index; v || !d; v /= 10 )
			digits [ d++ ] = static_cast < char > ( '0' + v % 10 );

		while ( d && n < room - 1 )
			out [ n++ ] = digits [ --d ];

	}

	out [ n ] = 0;

}

uint64_t loader::kernel_symbol_address ( int32_t index, int32_t total ) {

	if ( index >= total - 5 )
		return 0xFFFFFFFF82000000ull + static_cast < uint64_t > ( index ) * 8;

	return 0xFFFFFFFF81000000ull + static_cast < uint64_t > ( index ) * 0x40;

}

void loader::kernel_kallsyms ( crash_bytes& out, int32_t layout, int32_t total ) {

	static const char* const packed [ 3 ] = { "do_", "sys_", "_64" };
	uint64_t base_address = 0xFFFFFFFF81000000ull;
	int32_t markers = ( total + 255 ) / 256;

	auto token_text = [ & ] ( int32_t i, char* text ) {

		if ( i >= 1 && i <= 3 ) {

			int32_t n = 0;

			for ( ; packed [ i - 1 ] [ n ]; n++ )
				text [ n ] = packed [ i - 1 ] [ n ];

			text [ n ] = 0;

			return;

		}

		text [ 0 ] = i >= 0x21 && i <= 0x7E ? static_cast < char > ( i ) : 'x';
		text [ 1 ] = 0;

	};

	auto offsets = [ & ] ( ) {

		out.align ( 8 );

		for ( int32_t i = 0; i < total; i++ )
			out.u32 ( kernel_symbol_address ( i, total ) - base_address );

		out.align ( 8 );
		out.u64 ( base_address );

	};

	out.ascii ( "junk 0", true );
	out.ascii ( "1", true );
	out.zeros ( 37 );

	if ( layout == 1 )
		offsets ( );

	if ( layout == 2 ) {

		out.align ( 8 );

		for ( int32_t i = 0; i < total; i++ )
			out.u64 ( kernel_symbol_address ( i, total ) );

	}

	out.align ( 8 );
	out.u32 ( total );
	out.align ( 8 );

	uint32_t names = out.at ( );
	base::list < uint32_t > marks;

	for ( int32_t i = 0; i < total; i++ ) {

		if ( i % 256 == 0 )
			marks.push ( out.at ( ) - names );

		char text [ 300 ];
		uint8_t encoded [ 300 ];
		int32_t length = 0;

		kernel_symbol_text ( i, total, text, 300 );

		for ( int32_t at = 0; text [ at ]; ) {

			int32_t used = 0;

			for ( int32_t p = 0; p < 3 && !used; p++ ) {

				int32_t k = 0;

				while ( packed [ p ] [ k ] && text [ at + k ] == packed [ p ] [ k ] )
					k++;

				if ( !packed [ p ] [ k ] ) {

					encoded [ length++ ] = static_cast < uint8_t > ( p + 1 );
					used = k;

				}

			}

			if ( !used ) {

				encoded [ length++ ] = static_cast < uint8_t > ( text [ at ] );
				used = 1;

			}

			at += used;

		}

		if ( length > 127 ) {

			out.u8 ( 0x80 | ( length & 0x7F ) );
			out.u8 ( length >> 7 );

		} else
			out.u8 ( length );

		out.raw ( encoded, length );

	}

	out.align ( 8 );

	for ( int32_t i = 0; i < markers; i++ ) {

		if ( layout == 2 )
			out.u64 ( marks [ static_cast < size_t > ( i ) ] );
		else
			out.u32 ( marks [ static_cast < size_t > ( i ) ] );

	}

	out.align ( 8 );

	uint32_t table = out.at ( );
	uint32_t offsets_of [ 256 ];

	for ( int32_t i = 0; i < 256; i++ ) {

		char text [ 8 ];

		token_text ( i, text );
		offsets_of [ i ] = out.at ( ) - table;
		out.ascii ( text, true );

	}

	out.align ( 8 );

	for ( int32_t i = 0; i < 256; i++ )
		out.u16 ( offsets_of [ i ] );

	if ( layout == 0 )
		offsets ( );

	out.zeros ( 64 );

}

void loader::kernel_test_unpack ( crash_report& report ) {

	uint8_t inner [ 300 ];

	for ( int32_t i = 0; i < 300; i++ )
		inner [ i ] = static_cast < uint8_t > ( i * 7 + 3 );

	crash_bytes plain;
	crash_bytes named;
	base::list < uint8_t > out;

	kernel_gzip ( plain, inner, 300, false );
	kernel_gzip ( named, inner, 300, true );

	bool same = gzip_member ( plain.bytes.data ( ), plain.bytes.size ( ), out ) && out.count ( ) == 300;

	for ( int32_t i = 0; same && i < 300; i++ )
		same = out [ static_cast < size_t > ( i ) ] == inner [ i ];

	report.check ( same, L"gzip stored block unpacks" );
	report.check ( gzip_member ( named.bytes.data ( ), named.bytes.size ( ), out ) && out.count ( ) == 300 && out [ 299 ] == inner [ 299 ], L"gzip with a file name field" );

	crash_bytes broken = plain;

	broken.put32 ( broken.bytes.size ( ) - 4, 301 );
	report.check ( !gzip_member ( broken.bytes.data ( ), broken.bytes.size ( ), out ), L"gzip size mismatch rejected" );

	crash_bytes kernel;

	kernel.zeros ( 0x1F1 );
	kernel.u8 ( 1 );
	kernel.zeros ( 0x1FE - 0x1F2 );
	kernel.u8 ( 0x55 );
	kernel.u8 ( 0xAA );
	kernel.zeros ( 2 );
	kernel.ascii ( "HdrS", false );
	kernel.u16 ( 0x20F );
	kernel.zeros ( 0x248 - 0x208 );
	kernel.u32 ( 0x10 );
	kernel.u32 ( plain.bytes.size ( ) );
	kernel.zeros ( 0x410 - 0x250 );
	kernel.raw ( plain.bytes.data ( ), plain.bytes.size ( ) );

	uint64_t offset = 0;
	uint64_t length = 0;
	base::writer what;

	report.check ( bzimage_payload ( kernel.bytes.data ( ), kernel.bytes.size ( ), offset, length ) && offset == 0x410 && length == plain.bytes.size ( ), L"bzImage payload located" );
	report.check ( unpack_file ( kernel.bytes.data ( ), kernel.bytes.size ( ), out, what ) && out.count ( ) == 300 && base::contains_folded ( what.text ( ), L"bzImage" ), L"bzImage payload unpacked" );

	what.clear ( );
	report.check ( !unpack_file ( inner, 300, out, what ) && !what.text ( ) [ 0 ], L"plain bytes left alone" );

}

void loader::kernel_test_kallsyms ( crash_report& report ) {

	static const wchar_t* const names [ 3 ] = { L"kallsyms after the token index", L"kallsyms before the names", L"kallsyms with absolute addresses" };

	for ( int32_t layout = 0; layout < 3; layout++ ) {

		int32_t total = layout == 1 ? 200 : 600;
		crash_bytes blob;
		kallsyms_reader r;
		kallsyms_layout found;
		base::list < kallsyms_symbol > symbols;

		kernel_kallsyms ( blob, layout, total );
		r.data = blob.bytes.data ( );
		r.size = blob.bytes.size ( );
		r.wide = true;

		bool ok = kallsyms_read ( r, symbols, found ) && symbols.count ( ) == total && found.absolute == ( layout == 2 ) && found.marker_size == ( layout == 2 ? 8 : 4 );

		for ( int32_t i = 0; ok && i < total; i++ ) {

			char text [ 300 ];
			wchar_t wide [ 300 ];
			int32_t n = 0;

			kernel_symbol_text ( i, total, text, 300 );

			for ( ; text [ n ]; n++ )
				wide [ n ] = static_cast < wchar_t > ( text [ n ] );

			wide [ n ] = 0;

			const kallsyms_symbol& item = symbols [ static_cast < size_t > ( i ) ];

			ok = item.kind == wide [ 0 ] && base::same_text ( item.name.get ( ), wide + 1 ) && item.address == kernel_symbol_address ( i, total );

		}

		report.check ( ok, names [ layout ] );

	}

	crash_bytes blob;
	kallsyms_reader r;
	kallsyms_layout found;
	base::list < kallsyms_symbol > symbols;

	kernel_kallsyms ( blob, 0, 600 );
	r.data = blob.bytes.data ( );
	r.size = blob.bytes.size ( );

	report.check ( kallsyms_read ( r, symbols, found ) && symbols [ 3 ].name.size ( ) == 200 && base::same_text ( symbols [ 1 ].name.get ( ), L"do_one" ) && symbols [ 599 ].kind == L'D', L"kallsyms long names and packed tokens" );

	blob.bytes [ static_cast < size_t > ( found.names + 3 ) ] ^= 0x40;
	symbols.clear ( );
	report.check ( !kallsyms_read ( r, symbols, found ) || !base::same_text ( symbols [ 0 ].name.get ( ), L"startup_64" ), L"kallsyms damage noticed" );

	uint8_t empty [ 64 ] = { };

	r.data = empty;
	r.size = 64;
	report.check ( !kallsyms_read ( r, symbols, found ), L"kallsyms absent" );

}

void loader::kernel_test_modinfo ( crash_report& report ) {

	static const char text [ ] = "license=GPL\0description=Test thing\0author=First\0author=Second\0\0\0depends=\0alias=pci:v*\0alias=usb:v1\0parm=debug:int\0vermagic=6.18.64-0-lts SMP mod_unload \0name=testmod\0";
	module_info info;

	report.check ( read_modinfo ( reinterpret_cast < const uint8_t* > ( text ), sizeof ( text ), info ) && base::same_text ( info.name.get ( ), L"testmod" ) && base::same_text ( info.license.get ( ), L"GPL" ) && base::same_text ( info.author.get ( ), L"First" ) && info.depends.empty ( ) && info.aliases == 2 && info.parameters == 1, L"modinfo fields" );
	report.check ( base::same_text ( info.vermagic.get ( ), L"6.18.64-0-lts SMP mod_unload" ) && base::same_text ( info.description.get ( ), L"Test thing" ), L"modinfo vermagic and description" );
	report.check ( !read_modinfo ( reinterpret_cast < const uint8_t* > ( "\0\0\0" ), 3, info ), L"empty modinfo" );

}

int32_t loader::kernel_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"kernel";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	kernel_test_unpack ( out );
	kernel_test_kallsyms ( out );
	kernel_test_modinfo ( out );
	out.finish ( );

	return out.failures;

}