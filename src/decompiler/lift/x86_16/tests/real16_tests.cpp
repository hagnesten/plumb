#include "decompiler/lift/x86_16/tests/real16_tests.h"
#include "decompiler/decompile/decompile.h"
#include "loader/dos/detect/detect.h"
#include "loader/dos/tests/tests.h"
#include "x86/decoder/decoder.h"
#include "base/writer/writer.h"

const uint8_t decompiler::real16_sample [ 0x110 ] = {
	0xB4, 0x09, 0xBA, 0x6B, 0x01, 0xCD, 0x21, 0x6A, 0x07, 0x6A, 0x03, 0xE8, 0x2D, 0x00, 0x83, 0xC4,
	0x04, 0x6A, 0x05, 0xE8, 0x30, 0x00, 0xA1, 0x00, 0x02, 0xA3, 0x02, 0x02, 0x1E, 0x68, 0x00, 0x02,
	0x9A, 0x52, 0x01, 0x00, 0x10, 0x83, 0xC4, 0x04, 0x6A, 0x09, 0x6A, 0x00, 0x6A, 0x64, 0x9A, 0x5D,
	0x01, 0x00, 0x10, 0x83, 0xC4, 0x06, 0xB8, 0x00, 0x4C, 0xCD, 0x21, 0x55, 0x8B, 0xEC, 0x8B, 0x46,
	0x04, 0x03, 0x46, 0x06, 0x5D, 0xC3, 0x55, 0x8B, 0xEC, 0x8B, 0x46, 0x04, 0xD1, 0xE0, 0x5D, 0xC2,
	0x02, 0x00, 0x55, 0x8B, 0xEC, 0xC4, 0x5E, 0x06, 0x26, 0x8B, 0x07, 0x5D, 0xCB, 0x55, 0x8B, 0xEC,
	0x8B, 0x46, 0x06, 0x8B, 0x56, 0x08, 0xF7, 0x76, 0x0A, 0x5D, 0xCB, 'H', 'i', '$',
};

const int32_t decompiler::real16_sample_size = 0x110;

const decompiler::real16_case decompiler::real16_cases [ ] = {
	{ 0x10100, L"dos_write_string(&word_1016B)" },
	{ 0x10100, L"dos_terminate_with_return_code(0)" },
	{ 0x10100, L"word_10202 = word_10200" },
	{ 0x10100, L"sub_1013B(3, 7)" },
	{ 0x10100, L"sub_10146(5)" },
	{ 0x10100, L"sub_10152(&word_10200)" },
	{ 0x10100, L"sub_1015D(100, 0, 9)" },
	{ 0x1013B, L"__int16 __cdecl __near sub_1013B(" },
	{ 0x1013B, L"return a1 + a2;" },
	{ 0x10146, L"__int16 __pascal __near sub_10146(" },
	{ 0x10152, L"__int16 __cdecl __far sub_10152(" },
	{ 0x10152, L"MK_FP(a2, a1)" },
	{ 0x1015D, L"__cdecl __far sub_1015D(" },
	{ 0x1015D, L" / " },
};

const int32_t decompiler::real16_case_count = static_cast < int32_t > ( sizeof ( real16_cases ) / sizeof ( real16_cases [ 0 ] ) );

bool decompiler::real16_test_names::name ( uint64_t address, bool code, wchar_t* out, int32_t room ) {

	base::writer text;

	if ( db && db->function_starting ( address ) >= 0 )
		text.add ( L"sub_" ).hex ( address );
	else if ( !code )
		text.add ( L"word_" ).hex ( address );
	else
		return false;

	const wchar_t* made = text.text ( );
	int32_t at = 0;

	for ( ; made [ at ] && at < room - 1; at++ )
		out [ at ] = made [ at ];

	out [ at ] = 0;

	return true;

}

bool decompiler::real16_test_names::literal ( uint64_t, wchar_t*, int32_t ) {

	return false;

}

bool decompiler::real16_contains ( const base::list < wchar_t >& text, const wchar_t* wanted ) {

	int32_t length = 0;

	while ( wanted [ length ] )
		length++;

	for ( int32_t i = 0; i + length <= text.count ( ); i++ ) {

		int32_t k = 0;

		while ( k < length && text [ static_cast < size_t > ( i + k ) ] == wanted [ k ] )
			k++;

		if ( k == length )
			return true;

	}

	return false;

}

bool decompiler::real16_decompile_text ( const analysis::database& db, uint64_t function, base::list < wchar_t >& out ) {

	real16_test_names names;
	result made;

	names.db = &db;
	out.clear ( );

	if ( !decompile ( db, function, names, made ) || !made.ok )
		return false;

	int32_t at = 0;

	for ( const line& row : made.lines ) {

		for ( int32_t i = 0; i < row.length && at + i < made.text.count ( ); i++ )
			out.push ( made.text [ static_cast < size_t > ( at + i ) ] );

		out.push ( L'\n' );
		at += row.length;

	}

	return true;

}

int32_t decompiler::real16_self_test ( wchar_t* report, int32_t room ) {

	int32_t failures = 0;
	int32_t used = 0;
	base::writer line_text;
	loader::binary file;
	analysis::database db;

	x86::prepare ( );
	loader::dos_view ( file, real16_sample, static_cast < uint64_t > ( real16_sample_size ), L"REAL16.COM" );

	bool loaded = loader::dos_parse ( file ) && db.build ( file, nullptr ) && db.sixteen;

	if ( !loaded ) {

		failures = real16_case_count;
		line_text.add ( L"FAIL x86-16 decompiler sample did not load\n" );

	}

	for ( int32_t i = 0; i < real16_case_count && loaded; i++ ) {

		const real16_case& item = real16_cases [ i ];
		base::list < wchar_t > text;

		if ( real16_decompile_text ( db, item.function, text ) && real16_contains ( text, item.text ) )
			continue;

		failures++;
		line_text.add ( L"FAIL x86-16 decompiler " ).hex ( item.function ).add ( L" wants " ).add ( item.text ).add ( L"\n" );

		for ( int32_t k = 0; k < text.count ( ) && k < 600; k++ ) {

			wchar_t one [ 2 ] = { text [ static_cast < size_t > ( k ) ], 0 };

			line_text.add ( one );

		}

	}

	line_text.add ( L"x86-16 decompiler: " ).number ( real16_case_count - failures ).add ( L" passed, " ).number ( failures ).add ( L" failed" );

	for ( const wchar_t* at = line_text.text ( ); *at && used < room - 1; at++ )
		report [ used++ ] = *at;

	if ( room > 0 )
		report [ used ] = 0;

	return failures;

}
