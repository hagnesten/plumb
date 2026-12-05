#include "decompiler/lift/mips/tests/mips_tests.h"
#include "decompiler/lift/x86_16/tests/real16_tests.h"
#include "decompiler/decompile/decompile.h"
#include "loader/firmware/options/options.h"
#include "loader/firmware/vectors/vectors.h"
#include "loader/binary/binary.h"
#include "analysis/database/database.h"
#include "base/writer/writer.h"

const uint8_t decompiler::mips_abs_bytes [ ] = {
	0x04, 0x80, 0x00, 0x03, 0x00, 0x80, 0x10, 0x25, 0x03, 0xE0, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00,
	0x03, 0xE0, 0x00, 0x08, 0x00, 0x04, 0x10, 0x23
};

const uint8_t decompiler::mips_search_bytes [ ] = {
	0x27, 0xBD, 0xFF, 0xC8, 0xAF, 0xB4, 0x00, 0x28, 0xAF, 0xBF, 0x00, 0x34, 0xAF, 0xB6, 0x00, 0x30,
	0xAF, 0xB5, 0x00, 0x2C, 0xAF, 0xB3, 0x00, 0x24, 0xAF, 0xB2, 0x00, 0x20, 0xAF, 0xB1, 0x00, 0x1C,
	0xAF, 0xB0, 0x00, 0x18, 0x10, 0xC0, 0x00, 0x17, 0x8F, 0xB4, 0x00, 0x48, 0x00, 0xC0, 0x80, 0x25,
	0x00, 0x80, 0xA8, 0x25, 0x00, 0xA0, 0x98, 0x25, 0x10, 0x00, 0x00, 0x03, 0x00, 0xE0, 0x90, 0x25,
	0x12, 0x00, 0x00, 0x10, 0x02, 0x32, 0x98, 0x21, 0x00, 0x10, 0xB0, 0x42, 0x02, 0xA0, 0x20, 0x25,
	0x72, 0xD2, 0x10, 0x02, 0x02, 0x80, 0xC8, 0x25, 0x26, 0x10, 0xFF, 0xFF, 0x00, 0x53, 0x88, 0x21,
	0x03, 0x20, 0xF8, 0x09, 0x02, 0x20, 0x28, 0x25, 0x10, 0x40, 0x00, 0x08, 0x8F, 0xBF, 0x00, 0x34,
	0x1C, 0x40, 0xFF, 0xF3, 0x00, 0x10, 0x80, 0x42, 0x02, 0xC0, 0x80, 0x25, 0x16, 0x00, 0xFF, 0xF3,
	0x00, 0x10, 0xB0, 0x42, 0x00, 0x00, 0x88, 0x25, 0x8F, 0xBF, 0x00, 0x34, 0x02, 0x20, 0x10, 0x25,
	0x8F, 0xB6, 0x00, 0x30, 0x8F, 0xB5, 0x00, 0x2C, 0x8F, 0xB4, 0x00, 0x28, 0x8F, 0xB3, 0x00, 0x24,
	0x8F, 0xB2, 0x00, 0x20, 0x8F, 0xB1, 0x00, 0x1C, 0x8F, 0xB0, 0x00, 0x18, 0x03, 0xE0, 0x00, 0x08,
	0x27, 0xBD, 0x00, 0x38
};

const uint64_t decompiler::mips_abs_functions [ ] = { 0x40020 };

const uint64_t decompiler::mips_search_functions [ ] = { 0x405A0 };

const decompiler::arm32_case decompiler::mips_abs_cases [ ] = {
	{ 0x40020, L"if ( a1 < 0 )" },
	{ 0x40020, L"return -a1;" },
};

const decompiler::arm32_case decompiler::mips_search_cases [ ] = {
	{ 0x405A0, L"int sub_405A0(int a1, int a2, int a3, int a4, int a5)" },
	{ 0x405A0, L"if ( !a3 ){return 0;}" },
	{ 0x405A0, L"a5(a1, " },
};

int32_t decompiler::mips_self_test ( wchar_t* report, int32_t room ) {

	const arm32_sample samples [ 2 ] = {
		{ mips_abs_bytes, 24, L"mips 0x40020", mips_abs_functions, 1, mips_abs_cases, 2, L"abs" },
		{ mips_search_bytes, 180, L"mips 0x405A0", mips_search_functions, 1, mips_search_cases, 3, L"bsearch" },
	};

	int32_t failures = 0;
	int32_t total = 0;
	int32_t used = 0;
	base::writer line_text;

	for ( const arm32_sample& sample : samples ) {

		loader::binary file;
		base::writer problem;
		loader::raw_options options;

		total += sample.case_count;

		bool ready = file.open_memory ( sample.bytes, static_cast < size_t > ( sample.size ), L"mips.bin", problem ) && loader::raw_options_parse ( sample.options, options, problem ) && file.reload_raw ( options );

		for ( int32_t i = 0; i < sample.function_count && ready; i++ )
			loader::raw_add_function ( file, L"routine", sample.functions [ i ], false );

		analysis::database* db = new analysis::database ( );

		ready = ready && db->build ( file, nullptr );

		if ( !ready ) {

			failures += sample.case_count;
			line_text.add ( L"FAIL MIPS decompiler " ).add ( sample.label ).add ( L" sample did not load\n" );
			delete db;
			file.close ( );

			continue;

		}

		for ( int32_t i = 0; i < sample.case_count; i++ ) {

			const arm32_case& item = sample.cases [ i ];
			base::list < wchar_t > text;
			real16_test_names names;
			result made;

			names.db = db;

			if ( decompile ( *db, item.function, names, made ) && made.ok ) {

				for ( wchar_t one : made.text )
					text.push ( one );

			}

			if ( real16_contains ( text, item.text ) )
				continue;

			failures++;
			line_text.add ( L"FAIL MIPS decompiler " ).add ( sample.label ).add ( L" wants " ).add ( item.text ).add ( L"\n" );

			for ( int32_t k = 0; k < text.count ( ) && k < 600; k++ ) {

				wchar_t one [ 2 ] = { text [ static_cast < size_t > ( k ) ], 0 };

				line_text.add ( one );

			}

		}

		delete db;
		file.close ( );

	}

	line_text.add ( L"MIPS decompiler: " ).number ( total - failures ).add ( L" passed, " ).number ( failures ).add ( L" failed" );

	for ( const wchar_t* at = line_text.text ( ); *at && used < room - 1; at++ )
		report [ used++ ] = *at;

	if ( room > 0 )
		report [ used ] = 0;

	return failures;

}