#include "ui/tools/analysis/idatests/idatests.h"
#include "ui/tools/analysis/idadb/idadb.h"
#include "ui/listing/rows/rows.h"
#include "ui/core/app/app.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t ui::app::ida_checks ( base::writer& report ) {

	int32_t failures = 0;
	int32_t passed = 0;

	auto check = [ & ] ( bool good, const wchar_t* what ) {

		if ( good ) {

			passed++;

			return;

		}

		failures++;
		report.add ( L"FAIL ida apply: " ).add ( what ).add ( L"\n" );

	};

	wchar_t text [ 200 ];

	user_enum& plain = enums.emplace ( );

	plain.name.set ( L"test_enum" );
	plain.width = 4;
	plain.members.emplace ( ).name.set ( L"TE_ONE" );
	plain.members.back ( ).value = 1;
	plain.members.emplace ( ).name.set ( L"TE_BIG" );
	plain.members.back ( ).value = 0x2714;

	user_enum& bits = enums.emplace ( );

	bits.name.set ( L"test_bits" );
	bits.width = 4;
	bits.bitfield = true;
	bits.members.emplace ( ).name.set ( L"TB_A" );
	bits.members.back ( ).value = 1;
	bits.members.back ( ).mask = 1;
	bits.members.emplace ( ).name.set ( L"TB_B" );
	bits.members.back ( ).value = 2;
	bits.members.back ( ).mask = 2;

	check ( enum_constant_text ( L"test_enum", 1, text, 200 ) && base::same_text ( text, L"TE_ONE" ), L"enum constant by value" );
	check ( enum_constant_text ( L"enum test_enum", 0x2714, text, 200 ) && base::same_text ( text, L"TE_BIG" ), L"enum keyword is ignored" );
	check ( !enum_constant_text ( L"test_enum *", 1, text, 200 ) && !enum_constant_text ( L"test_enum", 5, text, 200 ) && !enum_constant_text ( L"DWORD", 1, text, 200 ), L"pointers, unknown values and other types stay numbers" );
	check ( enum_constant_text ( L"test_bits", 3, text, 200 ) && base::same_text ( text, L"TB_A | TB_B" ), L"bitfield enum joins members" );
	check ( enum_constant_text ( L"test_bits", 7, text, 200 ) && base::same_text ( text, L"TB_A | TB_B | 0x4" ), L"bitfield enum keeps leftover bits" );
	check ( enum_named ( L"test_bits" ) == 1 && enum_named ( L"none" ) < 0, L"enum lookup by name" );

	set_user_text ( comments, 0x1000, L"line one\nline two\nline three" );
	set_user_text ( above, 0x1000, L"; anterior one\n; anterior two" );
	set_user_text ( below, 0x1000, L"; posterior one" );
	set_user_text ( notes, 0x2000, L"block one\nblock two" );
	set_user_text ( comments, 0x3000, L"single" );

	base::writer line;
	bool aside = false;

	check ( remark_rows ( 0x1000, 0 ) == 2 && remark_rows ( 0x1000, 1 ) == 3 && remark_rows ( 0x3000, 1 ) == 0, L"remark row counts" );
	check ( remark_line ( 0x1000, 1, 0, line, aside ) && aside && base::same_text ( line.text ( ), L"; line two" ), L"comment continuation row" );
	line.clear ( );
	check ( remark_line ( 0x1000, 1, 2, line, aside ) && !aside && base::same_text ( line.text ( ), L"; posterior one" ), L"posterior row after the comment" );
	line.clear ( );
	check ( remark_line ( 0x1000, 0, 1, line, aside ) && !aside && base::same_text ( line.text ( ), L"; anterior two" ), L"anterior row" );
	line.clear ( );
	check ( remark_rows ( 0x2000, 0 ) == 2 && remark_line ( 0x2000, 0, 1, line, aside ) && base::same_text ( line.text ( ), L"; block two" ), L"block notes away from functions show as rows" );
	line.clear ( );
	first_line ( line, L"head\ntail" );
	check ( base::same_text ( line.text ( ), L"head" ) && line_count ( L"a\nb\n" ) == 3 && line_count ( L"" ) == 0, L"first line and line counts" );

	base::list < uint64_t > spots;

	remark_addresses ( 0, ~0ull, spots );
	check ( spots.count ( ) == 2 && spots [ 0 ] == 0x1000 && spots [ 1 ] == 0x2000, L"remark addresses skip single-line comments" );
	check ( remarks_dirty, L"multi-line edits rebuild the listing" );

	loader::import& named = file.imports.emplace ( );

	named.slot = 0x5000;
	named.name.set ( L"CreateFileW" );

	loader::import& numbered = file.imports.emplace ( );

	numbered.slot = 0x5008;
	numbered.by_ordinal = true;
	numbered.ordinal = 381;

	check ( ida_slot_default ( file, 0x5000, L"CreateFileW" ) && ida_slot_default ( file, 0x5000, L"__imp_CreateFileW" ) && ida_slot_default ( file, 0x5008, L"COMCTL32_381" ), L"loader slot names are recognized" );
	check ( !ida_slot_default ( file, 0x5000, L"open_file" ) && !ida_slot_default ( file, 0x5008, L"COMCTL32_382" ), L"renamed slots are user names" );

	loader::idb::comment_entry typed;

	typed.automatic = true;
	check ( ida_auto_comment ( typed, 0 ), L"automatic comments are recognized" );
	typed.automatic = false;
	check ( !ida_auto_comment ( typed, 0 ), L"user comments are kept" );

	user_type& local = local_types.emplace ( );

	local.ordinal = 7;
	local.name.set ( L"DWORD" );
	local.text.set ( L"typedef unsigned int DWORD" );

	base::list < char > saved;

	serialize_project ( saved );
	saved.push ( 0 );
	apply_project ( saved.data ( ) );

	check ( enums.count ( ) == 2 && enums [ 1 ].bitfield && enums [ 1 ].members.count ( ) == 2 && enums [ 1 ].members [ 1 ].mask == 2 && base::same_text ( enums [ 0 ].members [ 1 ].name.get ( ), L"TE_BIG" ), L"enums survive the project file" );
	check ( local_types.count ( ) == 1 && local_types [ 0 ].ordinal == 7 && base::same_text ( local_types [ 0 ].text.get ( ), L"typedef unsigned int DWORD" ), L"local types survive the project file" );
	check ( user_text ( above, 0x1000 ) && base::same_text ( user_text ( above, 0x1000 ), L"; anterior one\n; anterior two" ) && user_text ( below, 0x1000 ), L"extra lines survive the project file" );

	report.add ( L"ida apply: " ).number ( passed ).add ( L" passed, " ).number ( failures ).add ( L" failed" );

	return failures;

}

int32_t ui::ida_self_test ( wchar_t* report, int32_t room ) {

	app* checker = new app ( );
	base::writer text;

	checker->persist = false;
	checker->settings_frozen = true;

	int32_t failures = checker->ida_checks ( text );

	for ( int32_t i = 0; i < room - 1 && i < text.size ( ); i++ ) {

		report [ i ] = text.text ( ) [ i ];
		report [ i + 1 ] = 0;

	}

	return failures;

}
