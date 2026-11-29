#include "decompiler/managed/tests/tests.h"
#include "decompiler/managed/sample/sample.h"
#include "decompiler/managed/corpus/corpus.h"
#include "base/reals/reals.h"
#include "decompiler/managed/entry/entry.h"
#include "decompiler/managed/types/types.h"
#include "loader/binary/binary.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"

const decompiler::managed::sample_case decompiler::managed::sample_cases [ 25 ] = {
	{ "Shape", ".ctor", L"{\n\tthis.width = width;\n}\n" },
	{ "Shape", "Area", L"{\n\treturn this.width * this.width;\n}\n" },
	{ "Shape", "Sum", L"{\n\tint V_0 = 0;\n\tfor (int V_1 = 0; V_1 < items.Length; V_1++)\n\t{\n\t\tV_0 += items[V_1];\n\t}\n\treturn V_0;\n}\n" },
	{ "Shape", "Count", L"{\n\tint V_0 = 0;\n\twhile (n > 1)\n\t{\n\t\tif ((n & 1) == 0)\n\t\t{\n\t\t\tn /= 2;\n\t\t}\n\t\telse\n\t\t{\n\t\t\tn = 3 * n + 1;\n\t\t}\n\t\tV_0++;\n\t}\n\treturn V_0;\n}\n" },
	{ "Shape", "Name", L"{\n\tint V_0 = day;\n\tswitch (V_0)\n\t{\n\t\tcase 0:\n\t\t\treturn \"zero\";\n\t\tcase 1:\n\t\t\treturn \"one\";\n\t\tcase 2:\n\t\t\treturn \"two\";\n\t\tcase 3:\n\t\t\treturn \"three\";\n\t\tdefault:\n\t\t\treturn \"many\";\n\t}\n}\n" },
	{ "Shape", "Parse", L"{\n\tint V_0;\n\t\n\ttry\n\t{\n\t\tV_0 = int.Parse(text);\n\t}\n\tcatch (FormatException V_1)\n\t{\n\t\tConsole.WriteLine(V_1.Message);\n\t\tV_0 = -1;\n\t}\n\tfinally\n\t{\n\t\tConsole.WriteLine(\"done\");\n\t}\n\treturn V_0;\n}\n" },
	{ "Shape", "Both", L"{\n\treturn a > 0 && b > 0;\n}\n" },
	{ "Shape", "Pick", L"{\n\treturn flag ? a : b;\n}\n" },
	{ "Shape", "Kind", L"{\n\tstring V_0 = item as string;\n\tif (V_0 != null)\n\t{\n\t\treturn V_0;\n\t}\n\tif (item is int)\n\t{\n\t\treturn \"int\";\n\t}\n\treturn ((Shape)item).label;\n}\n" },
	{ "Shape", "Touch", L"{\n\tif (this.Moved != null)\n\t{\n\t\tthis.Moved(this, EventArgs.Empty);\n\t}\n}\n" },
	{ "Shape", "Digits", L"{\n\tint V_0 = 0;\n\tdo\n\t{\n\t\tn /= 10;\n\t\tV_0++;\n\t}\n\twhile (n != 0);\n\treturn V_0;\n}\n" },
	{ "Shape", "Make", L"{\n\tList<int> V_0 = new List<int>();\n\tV_0.Add(1);\n\tV_0.Add(2);\n\treturn V_0;\n}\n" },
	{ "Shape", "Either", L"{\n\treturn a ?? b;\n}\n" },
	{ "Shape", "Find", L"{\n\tfor (int V_0 = 0; V_0 < items.Length; V_0++)\n\t{\n\t\tif (items[V_0] == wanted)\n\t\t{\n\t\t\treturn V_0;\n\t\t}\n\t}\n\treturn -1;\n}\n" },
	{ "Shape", "Total", L"{\n\tint V_1;\n\t\n\tint V_0 = 0;\n\tList<int>.Enumerator V_2 = items.GetEnumerator();\n\ttry\n\t{\n\t\twhile (V_2.MoveNext())\n\t\t{\n\t\t\tV_1 = V_2.Current;\n\t\t\tV_0 += V_1;\n\t\t}\n\t}\n\tfinally\n\t{\n\t\tV_2.Dispose();\n\t}\n\treturn V_0;\n}\n" },
	{ "Shape", "Table", L"{\n\treturn new int[] { 1, 2, 3, 4 };\n}\n" },
	{ "Shape", "Join", L"{\n\treturn a + \":\" + b;\n}\n" },
	{ "Shape", "Vowel", L"{\n\treturn c == 'a' || c == 'e';\n}\n" },
	{ "Shape", "Grade", L"{\n\tif (s == Shade.Dark)\n\t{\n\t\treturn 1;\n\t}\n\treturn 0;\n}\n" },
	{ "Shape", "Grow", L"{\n\tthis.width += by;\n\tthis.width++;\n}\n" },
	{ "Shape", "Positives", L"{\n\tint V_0 = 0;\n\tint V_1 = 0;\n\twhile (V_1 < items.Length)\n\t{\n\t\tV_1++;\n\t\tif (items[V_1 - 1] >= 0)\n\t\t{\n\t\t\tV_0++;\n\t\t}\n\t}\n\treturn V_0;\n}\n" },
	{ "Shape", "Mix", L"{\n\tif (a < 0 || b < 0L)\n\t{\n\t\tthrow new ArgumentException(\"negative\");\n\t}\n\treturn a + b + (long)c;\n}\n" },
	{ "Shade", nullptr, L"namespace Cases\n{\n\tpublic enum Shade\n\t{\n\t\tLight,\n\t\tDark = 5,\n\t}\n}\n" },
	{ "Point", nullptr, L"namespace Cases\n{\n\tpublic struct Point\n\t{\n\t\tpublic int X;\n\t\tpublic int Y;\n\t}\n}\n" },
	{ "IShape", nullptr, L"namespace Cases\n{\n\tpublic interface IShape\n\t{\n\t\tint Area();\n\t}\n}\n" },
};

const decompiler::managed::sample_case decompiler::managed::corpus_cases [ ] = {
	{ "Derived", "SumArray", L"" },
	{ "Derived", "SumList", L"" },
	{ "Derived", "SumEnum", L"" },
	{ "Derived", "SumPlain", L"" },
	{ "Derived", "ReadAll", L"" },
	{ "Derived", "Twice", L"" },
	{ "Derived", "Locked", L"" },
	{ "Derived", "Adder", L"" },
	{ "Derived", "Count", L"" },
	{ "Derived", "Static", L"" },
	{ "Derived", "CallBack", L"" },
	{ "Derived", "Fetch", L"" },
	{ "Derived", "Pause", L"" },
	{ "Derived", "Range", L"" },
	{ "Derived", "Words", L"" },
	{ "Derived", "Lookup", L"" },
	{ "Derived", "Small", L"" },
	{ "Derived", "TryGet", L"" },
	{ "Derived", "UseSwap", L"" },
	{ "Derived", "Checked", L"" },
	{ "Derived", "Unsigned", L"" },
	{ "Derived", "Filtered", L"" },
	{ "Derived", "Pick", L"" },
	{ "Derived", nullptr, L"" },
	{ "Box`1", nullptr, L"" },
	{ "NoteAttribute", nullptr, L"" },
};

const int32_t decompiler::managed::corpus_case_count = sizeof ( corpus_cases ) / sizeof ( corpus_cases [ 0 ] );

const decompiler::managed::real_case decompiler::managed::real_cases [ 12 ] = {
	{ 0x3FB999999999999Aull, false, L"0.1" },
	{ 0x44B52D02C7E14AF6ull, false, L"1.0E23" },
	{ 0x0000000000000001ull, false, L"5.0E-324" },
	{ 0x7FEFFFFFFFFFFFFFull, false, L"1.7976931348623157E308" },
	{ 0x0010000000000000ull, false, L"2.2250738585072014E-308" },
	{ 0x3FD5555555555555ull, false, L"0.3333333333333333" },
	{ 0x4340000000000000ull, false, L"9.007199254740992E15" },
	{ 0x4059000000000000ull, false, L"100.0" },
	{ 0x3EE4F8B588E368F1ull, false, L"1.0E-5" },
	{ 0x3FD3333340000000ull, true, L"0.3" },
	{ 0x47EFFFFFE0000000ull, true, L"3.4028235E38" },
	{ 0x405EDD2F1A9FBE77ull, false, L"123.456" },
};

bool decompiler::managed::write_bytes ( wchar_t* path, int32_t room, const wchar_t* name, const uint8_t* bytes, uint64_t size ) {

	int32_t length = platform::environment ( L"TEMP", path, room - 40 );

	if ( length <= 0 )
		length = platform::environment ( L"TMPDIR", path, room - 40 );

	if ( length <= 0 ) {

		const wchar_t* fallback = L"/tmp";

		for ( length = 0; fallback [ length ]; length++ )
			path [ length ] = fallback [ length ];

	}

	path [ length++ ] = platform::path_separator ( );

	for ( int32_t i = 0; name [ i ] && length < room - 1; i++ )
		path [ length++ ] = name [ i ];

	path [ length ] = 0;

	int64_t handle = platform::open_write ( path );

	if ( handle == platform::no_file )
		return false;

	int64_t written = platform::write ( handle, bytes, size );

	platform::close ( handle );

	return written == static_cast < int64_t > ( size );

}

bool decompiler::managed::write_sample ( wchar_t* path, int32_t room ) {

	int32_t length = platform::environment ( L"TEMP", path, room - 40 );

	if ( length <= 0 )
		length = platform::environment ( L"TMPDIR", path, room - 40 );

	if ( length <= 0 ) {

		const wchar_t* fallback = L"/tmp";

		for ( length = 0; fallback [ length ]; length++ )
			path [ length ] = fallback [ length ];

	}

	const wchar_t* name = L"plumb_manifold_sample.dll";

	path [ length++ ] = platform::path_separator ( );

	for ( int32_t i = 0; name [ i ] && length < room - 1; i++ )
		path [ length++ ] = name [ i ];

	path [ length ] = 0;

	int64_t handle = platform::open_write ( path );

	if ( handle == platform::no_file )
		return false;

	int64_t written = platform::write ( handle, sample_assembly, sizeof ( sample_assembly ) );

	platform::close ( handle );

	return written == static_cast < int64_t > ( sizeof ( sample_assembly ) );

}

int32_t decompiler::managed::find_method ( const loader::clr::model& source, const char* type, const char* method ) {

	for ( int32_t m = 0; m < source.methods.count ( ); m++ ) {

		const loader::clr::method_info& item = source.methods [ static_cast < size_t > ( m ) ];

		if ( item.owner < 0 || !same_text_utf8 ( source.string ( item.name ), method ) )
			continue;

		if ( same_text_utf8 ( source.string ( source.types [ static_cast < size_t > ( item.owner ) ].name ), type ) )
			return m;

	}

	return -1;

}

int32_t decompiler::managed::find_type ( const loader::clr::model& source, const char* type ) {

	for ( int32_t t = 0; t < source.types.count ( ); t++ ) {

		if ( same_text_utf8 ( source.string ( source.types [ static_cast < size_t > ( t ) ].name ), type ) )
			return t;

	}

	return -1;

}

void decompiler::managed::flatten ( const result& code, base::list < wchar_t >& out ) {

	out.clear ( );

	for ( const line& item : code.lines ) {

		for ( int32_t k = 0; k < item.indent; k++ )
			out.push ( L'\t' );

		for ( int32_t k = 0; k < item.length; k++ )
			out.push ( code.text [ static_cast < size_t > ( item.text + k ) ] );

		out.push ( L'\n' );

	}

	out.push ( 0 );

}

int32_t decompiler::managed::self_test ( wchar_t* report, int32_t room ) {

	int32_t length = 0;
	int32_t passed = 0;
	int32_t failures = 0;

	while ( report && report [ length ] && length < room - 1 )
		length++;

	auto put = [ & ] ( const wchar_t* text ) {

		for ( int32_t i = 0; report && text [ i ] && length < room - 1; i++ )
			report [ length++ ] = text [ i ];

		if ( report )
			report [ length ] = 0;

	};

	auto put_utf8 = [ & ] ( const char* text ) {

		for ( int32_t i = 0; report && text [ i ] && length < room - 1; i++ )
			report [ length++ ] = static_cast < wchar_t > ( text [ i ] );

		if ( report )
			report [ length ] = 0;

	};

	wchar_t path [ 600 ];
	loader::binary file;
	base::writer problem;

	if ( !write_sample ( path, 600 ) || !file.open ( path, problem ) || !file.dotnet ) {

		put ( L"managed fail: couldn't load the sample assembly\n" );

		return 1;

	}

	auto run_case = [ & ] ( loader::binary& image, const sample_case& item ) {

		int32_t method = item.method ? find_method ( *image.dotnet, item.type, item.method ) : find_type ( *image.dotnet, item.type );
		result code;
		text_sink sink;
		base::list < wchar_t > text;

		if ( method < 0 ) {

			failures++;
			put ( L"managed fail: no member " );
			put_utf8 ( item.method ? item.method : item.type );
			put ( L"\n" );

			return;

		}

		sink.out = &code;

		if ( item.method )
			print_method_body ( *image.dotnet, image, method, sink, nullptr );
		else
			decompile_type ( *image.dotnet, image, method, nullptr, code );

		flatten ( code, text );

		if ( base::same_text ( text.data ( ), item.expected ) ) {

			passed++;

			return;

		}

		failures++;
		put ( L"managed fail " );
		put_utf8 ( item.type );
		put ( L"::" );
		put_utf8 ( item.method ? item.method : "(type)" );
		put ( L"\n" );
		put ( text.data ( ) );

	};

	for ( const sample_case& item : sample_cases )
		run_case ( file, item );

	file.close ( );
	platform::remove_file ( path );

	loader::binary corpus;

	if ( !write_bytes ( path, 600, L"plumb_manifold_corpus.dll", corpus_assembly, sizeof ( corpus_assembly ) ) || !corpus.open ( path, problem ) || !corpus.dotnet ) {

		failures++;
		put ( L"managed fail: couldn't load the corpus assembly\n" );

	} else {

		for ( int32_t i = 0; i < corpus_case_count; i++ )
			run_case ( corpus, corpus_cases [ i ] );

		corpus.close ( );

	}

	platform::remove_file ( path );

	for ( const real_case& item : real_cases ) {

		wchar_t digits [ 64 ];

		base::real_text ( __builtin_bit_cast ( double, item.bits ), item.single, digits, 64 );

		if ( base::same_text ( digits, item.text ) ) {

			passed++;

			continue;

		}

		failures++;
		put ( L"managed fail: real " );
		put ( item.text );
		put ( L" printed as " );
		put ( digits );
		put ( L"\n" );

	}

	base::writer summary;

	summary.add ( L"managed: " ).number ( passed ).add ( L" passed, " ).number ( failures ).add ( L" failed\n" );
	put ( summary.text ( ) );

	return failures;

}
