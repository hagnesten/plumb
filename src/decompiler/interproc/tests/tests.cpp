#ifdef PLUMB_HARNESS

#include "decompiler/interproc/tests/tests.h"
#include "decompiler/interproc/store/store.h"
#include "base/strings/strings.h"

void decompiler::interproc_verify ( gauge::test_tally& tally, bool ok, const wchar_t* what ) {

	if ( ok ) {

		tally.passed++;

		return;

	}

	tally.failed++;
	tally.notes.add ( L"interproc fail " ).add ( what ).add ( L"\n" );

}

void decompiler::add_result_line ( result& code, const wchar_t* text ) {

	line& item = code.lines.emplace ( );

	item.text = code.text.count ( );

	for ( const wchar_t* at = text; *at; at++ )
		code.text.push ( *at );

	item.length = code.text.count ( ) - item.text;

}

int32_t decompiler::interproc_self_test ( wchar_t* report, int32_t room ) {

	gauge::test_tally tally;
	derived_store store;

	interproc_verify ( tally, store.find ( 0x1000 ) == nullptr && store.count ( ) == 0, L"empty store" );
	interproc_verify ( tally, store.record_text ( 0x1000, L"int __fastcall a(int)" ) && store.find ( 0x1000 ) && base::same_text ( store.find ( 0x1000 ), L"int __fastcall a(int)" ), L"record and find" );
	interproc_verify ( tally, !store.record_text ( 0x1000, L"int __fastcall a(int)" ), L"same prototype is no change" );
	interproc_verify ( tally, store.record_text ( 0x1000, L"char *__fastcall a(int)" ) && base::same_text ( store.find ( 0x1000 ), L"char *__fastcall a(int)" ) && store.count ( ) == 1, L"changed prototype replaces the old one" );

	for ( uint64_t i = 0; i < 5000; i++ ) {

		base::writer text;

		text.add ( L"void __fastcall f" ).number ( static_cast < int64_t > ( i ) ).add ( L"()" );
		store.record_text ( 0x140001000 + i * 16, text.text ( ) );

	}

	bool all = store.count ( ) == 5001;

	for ( uint64_t i = 0; i < 5000 && all; i += 97 ) {

		base::writer text;

		text.add ( L"void __fastcall f" ).number ( static_cast < int64_t > ( i ) ).add ( L"()" );
		all = store.find ( 0x140001000 + i * 16 ) && base::same_text ( store.find ( 0x140001000 + i * 16 ), text.text ( ) );

	}

	interproc_verify ( tally, all, L"store grows and keeps every entry" );

	result code;

	add_result_line ( code, L"__int64 __fastcall fn_140001000(" );
	add_result_line ( code, L"        int a1," );
	add_result_line ( code, L"        char *a2)" );
	add_result_line ( code, L"{" );
	add_result_line ( code, L"  return 0;" );

	base::list < wchar_t > prototype;
	bool parsed = header_prototype ( code, prototype );

	interproc_verify ( tally, parsed && base::same_text ( prototype.data ( ), L"__int64 __fastcall fn_140001000(int, char *)" ), L"wrapped header becomes a prototype" );

	result empty;

	interproc_verify ( tally, !header_prototype ( empty, prototype ) && !store.record ( 0x2000, empty ), L"no header, no prototype" );

	store.clear ( );
	interproc_verify ( tally, store.count ( ) == 0 && store.find ( 0x1000 ) == nullptr, L"clear" );

	base::writer line_text;

	line_text.add ( tally.notes.text ( ) ).add ( L"interproc: " ).number ( tally.passed ).add ( L" passed, " ).number ( tally.failed ).add ( L" failed" );
	base::copy_text ( line_text.text ( ), report, room );

	return tally.failed;

}

#endif
