#ifdef PLUMB_HARNESS

#include "loader/lines/tests/tests.h"
#include "loader/lines/table/table.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/sort/sort.h"

void loader::put32 ( base::list < uint8_t >& bytes, uint32_t value ) {

	for ( int32_t k = 0; k < 4; k++ )
		bytes.push ( static_cast < uint8_t > ( value >> ( k * 8 ) ) );

}

void loader::put_text ( base::list < uint8_t >& bytes, const char* text ) {

	for ( const char* at = text; *at; at++ )
		bytes.push ( static_cast < uint8_t > ( *at ) );

	bytes.push ( 0 );

}

int32_t loader::lines_self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"lines fail " ).add ( what ).add ( L"\n" );

	};

	base::list < uint8_t > info;

	info.fill ( 28, 0 );
	put32 ( info, 17 );
	put_text ( info, "/LinkInfo" );
	put_text ( info, "/names" );
	put32 ( info, 2 );
	put32 ( info, 4 );
	put32 ( info, 1 );
	put32 ( info, 0xA );
	put32 ( info, 0 );
	put32 ( info, 0 );
	put32 ( info, 5 );
	put32 ( info, 10 );
	put32 ( info, 9 );

	uint32_t stream = 0;

	verify ( named_stream ( info, "/names", stream ) && stream == 9, L"named stream map finds /names" );
	verify ( named_stream ( info, "/LinkInfo", stream ) && stream == 5 && !named_stream ( info, "/src", stream ), L"named stream map lookups" );

	base::list < uint8_t > names;

	put32 ( names, 0xEFFEEFFE );
	put32 ( names, 1 );
	put32 ( names, 25 );
	names.push ( 0 );
	put_text ( names, "c:\\src\\a.cpp" );
	put_text ( names, "c:\\src\\b.h" );

	base::list < uint8_t > module;

	put32 ( module, 0xF4 );
	put32 ( module, 16 );
	put32 ( module, 1 );
	put32 ( module, 0 );
	put32 ( module, 14 );
	put32 ( module, 0 );
	put32 ( module, 0xF2 );
	put32 ( module, 12 + 28 + 20 );
	put32 ( module, 0x100 );
	put32 ( module, 1 );
	put32 ( module, 0x40 );
	put32 ( module, 0 );
	put32 ( module, 2 );
	put32 ( module, 28 );
	put32 ( module, 0 );
	put32 ( module, 10 | 0x80000000u );
	put32 ( module, 8 );
	put32 ( module, 11 );
	put32 ( module, 8 );
	put32 ( module, 1 );
	put32 ( module, 20 );
	put32 ( module, 0x20 );
	put32 ( module, 42 );

	base::list < uint32_t > bases;
	line_table table;

	bases.push ( 0x1000 );
	read_module_lines ( module, 0, module.size ( ), bases, names, table );
	base::sort ( table.rows.data ( ), table.rows.count ( ), [ ] ( const source_row& a, const source_row& b ) { return a.rva < b.rva; } );

	verify ( table.rows.count ( ) == 3 && table.files.count ( ) == 2, L"line blocks read" );
	verify ( table.files.count ( ) == 2 && base::same_text ( table.files [ 0 ].get ( ), L"c:\\src\\a.cpp" ) && base::same_text ( table.files [ 1 ].get ( ), L"c:\\src\\b.h" ), L"file names come from the checksum table" );

	const source_row* inside = find_source_row ( table, 0x1105 );
	const source_row* later = find_source_row ( table, 0x1130 );

	verify ( inside && inside->line == 10 && inside->file == 0, L"an address inside a line maps to it" );
	verify ( later && later->line == 42 && later->file == 1, L"a second block keeps its own file" );
	verify ( !find_source_row ( table, 0x10FF ), L"an address before every line has none" );

	base::writer line;

	line.add ( notes.text ( ) ).add ( L"lines: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return failed;

}

#endif
