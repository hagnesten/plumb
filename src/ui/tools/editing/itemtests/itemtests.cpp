#ifdef PLUMB_HARNESS

#include "ui/tools/editing/itemtests/itemtests.h"
#include "ui/tools/editing/items/items.h"
#include "base/strings/strings.h"

int32_t ui::items_self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"items fail " ).add ( what ).add ( L"\n" );

	};

	item_shape shape;

	verify ( parse_item ( L"dword", shape ) && shape.kind == item_kind::DWORD && shape.count == 1, L"plain type" );
	verify ( parse_item ( L"qword 16", shape ) && shape.kind == item_kind::QWORD && shape.count == 16, L"array count" );
	verify ( parse_item ( L"func", shape ) && shape.kind == item_kind::FUNC, L"function marker" );
	verify ( !parse_item ( L"dwordx", shape ) && !parse_item ( L"byte 0", shape ) && !parse_item ( L"byte 4z", shape ) && !parse_item ( L"", shape ), L"bad items are refused" );

	base::writer text;

	parse_item ( L"word 3", shape );
	write_item ( shape, text );
	verify ( base::same_text ( text.text ( ), L"word 3" ), L"items write back the same way" );
	verify ( item_stride ( item_kind::DOUBLE ) == 8 && item_stride ( item_kind::WORD ) == 2 && item_stride ( item_kind::ASCII ) == 1, L"strides" );
	verify ( base::same_text ( item_directive ( item_kind::FLOAT ), L"dd" ) && base::same_text ( item_directive ( item_kind::UTF16 ), L"du" ), L"directives" );

	const uint8_t dword [ 4 ] = { 0x78, 0x56, 0x34, 0x12 };
	const uint8_t one [ 4 ] = { 0x00, 0x00, 0x80, 0x3F };
	const uint8_t words [ 10 ] = { 'h', 0, 'i', 0, '\n', 0, 0, 0, 'x', 0 };
	const uint8_t ascii [ 6 ] = { 'a', '"', 'b', 0, 'z', 'z' };
	base::writer value;

	item_value ( item_kind::DWORD, dword, 4, value );
	verify ( base::same_text ( value.text ( ), L"12345678h" ), L"dword value" );

	const uint8_t seven [ 2 ] = { 7, 0 };
	const uint8_t ten [ 2 ] = { 0x0A, 0 };
	const uint8_t raw_text [ 3 ] = { 'R', 0xC3, 0 };

	value.clear ( );
	item_value ( item_kind::WORD, seven, 2, value );
	verify ( base::same_text ( value.text ( ), L"7" ), L"small values print bare" );
	value.clear ( );
	item_value ( item_kind::ASCII, raw_text, 3, value );
	verify ( base::same_text ( value.text ( ), L"\"R\\xC3\", 0" ), L"bytes outside ASCII are escaped" );
	value.clear ( );
	item_value ( item_kind::WORD, ten, 2, value );
	verify ( base::same_text ( value.text ( ), L"0Ah" ), L"hex starting with a letter gets a zero" );
	value.clear ( );
	item_value ( item_kind::FLOAT, one, 4, value );
	verify ( base::same_text ( value.text ( ), L"1.000000" ), L"float value" );
	value.clear ( );
	item_value ( item_kind::UTF16, words, 10, value );
	verify ( base::same_text ( value.text ( ), L"\"hi\\n\", 0" ), L"utf-16 text stops at the zero" );
	value.clear ( );
	item_value ( item_kind::ASCII, ascii, 6, value );
	verify ( base::same_text ( value.text ( ), L"\"a\\\"b\", 0" ), L"quotes are escaped" );
	value.clear ( );
	item_value ( item_kind::QWORD, dword, 4, value );
	verify ( base::same_text ( value.text ( ), L"?" ), L"a value past the end shows as unknown" );
	verify ( text_item_size ( ascii, 6, false ) == 4 && text_item_size ( words, 10, true ) == 8, L"text sizes include the terminator" );

	base::writer line;

	line.add ( notes.text ( ) ).add ( L"items: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return failed;

}

#endif
