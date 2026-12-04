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
	{ "Shape", "Parse", L"{\n\ttry\n\t{\n\t\treturn int.Parse(text);\n\t}\n\tcatch (FormatException V_1)\n\t{\n\t\tConsole.WriteLine(V_1.Message);\n\t\treturn -1;\n\t}\n\tfinally\n\t{\n\t\tConsole.WriteLine(\"done\");\n\t}\n}\n" },
	{ "Shape", "Both", L"{\n\treturn a > 0 && b > 0;\n}\n" },
	{ "Shape", "Pick", L"{\n\treturn flag ? a : b;\n}\n" },
	{ "Shape", "Kind", L"{\n\tstring V_0 = item as string;\n\tif (V_0 != null)\n\t{\n\t\treturn V_0;\n\t}\n\tif (item is int)\n\t{\n\t\treturn \"int\";\n\t}\n\treturn ((Shape)item).label;\n}\n" },
	{ "Shape", "Touch", L"{\n\tif (this.Moved != null)\n\t{\n\t\tthis.Moved(this, EventArgs.Empty);\n\t}\n}\n" },
	{ "Shape", "Digits", L"{\n\tint V_0 = 0;\n\tdo\n\t{\n\t\tn /= 10;\n\t\tV_0++;\n\t}\n\twhile (n != 0);\n\treturn V_0;\n}\n" },
	{ "Shape", "Make", L"{\n\tList<int> V_0 = new List<int>();\n\tV_0.Add(1);\n\tV_0.Add(2);\n\treturn V_0;\n}\n" },
	{ "Shape", "Either", L"{\n\treturn a ?? b;\n}\n" },
	{ "Shape", "Find", L"{\n\tfor (int V_0 = 0; V_0 < items.Length; V_0++)\n\t{\n\t\tif (items[V_0] == wanted)\n\t\t{\n\t\t\treturn V_0;\n\t\t}\n\t}\n\treturn -1;\n}\n" },
	{ "Shape", "Total", L"{\n\tint V_0 = 0;\n\tforeach (int V_1 in items)\n\t{\n\t\tV_0 += V_1;\n\t}\n\treturn V_0;\n}\n" },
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
	{ "Derived", "SumArray", L"{\n\tint total = 0;\n\tforeach (int x in data)\n\t{\n\t\ttotal += x;\n\t}\n\treturn total;\n}\n" },
	{ "Derived", "SumList", L"{\n\tint total = 0;\n\tforeach (int x in data)\n\t{\n\t\ttotal += x;\n\t}\n\treturn total;\n}\n" },
	{ "Derived", "SumEnum", L"{\n\tint total = 0;\n\tforeach (int x in data)\n\t{\n\t\ttotal += x;\n\t}\n\treturn total;\n}\n" },
	{ "Derived", "SumPlain", L"{\n\tint total = 0;\n\tforeach (object x in data)\n\t{\n\t\ttotal += (int)x;\n\t}\n\treturn total;\n}\n" },
	{ "Derived", "ReadAll", L"{\n\tusing (StreamReader reader = new StreamReader(path))\n\t{\n\t\treturn reader.ReadToEnd();\n\t}\n}\n" },
	{ "Derived", "Twice", L"{\n\tusing (StreamReader a = new StreamReader(path))\n\tusing (StringReader b = new StringReader(\"x\"))\n\t{\n\t\tConsole.WriteLine(a.Peek() + b.Peek());\n\t}\n}\n" },
	{ "Derived", "Locked", L"{\n\tlock (this.gate)\n\t{\n\t\tthis.Hits++;\n\t}\n}\n" },
	{ "Derived", "Adder", L"{\n\treturn x => x + k;\n}\n" },
	{ "Derived", "Count", L"{\n\treturn data.FindAll(x => x > limit).Count;\n}\n" },
	{ "Derived", "Static", L"{\n\treturn x => x > 3;\n}\n" },
	{ "Derived", "CallBack", L"{\n\treturn f(3) + f(4);\n}\n" },
	{ "Derived", "Fetch", L"{\n\tint a = await source;\n\treturn a + await source;\n}\n" },
	{ "Derived", "Pause", L"{\n\tawait Task.Delay(10);\n\tConsole.WriteLine(\"done\");\n}\n" },
	{ "Derived", "Range", L"{\n\tfor (int i = 0; i < n; i++)\n\t{\n\t\tyield return i * 2;\n\t}\n}\n" },
	{ "Derived", "Words", L"{\n\tyield return \"a\";\n\tyield return \"b\";\n}\n" },
	{ "Derived", "Lookup", L"{\n\tswitch (key)\n\t{\n\t\tcase \"alpha\":\n\t\t\treturn 1;\n\t\tcase \"beta\":\n\t\t\treturn 2;\n\t\tcase \"gamma\":\n\t\t\treturn 3;\n\t\tcase \"delta\":\n\t\t\treturn 4;\n\t\tcase \"epsilon\":\n\t\t\treturn 5;\n\t\tcase \"zeta\":\n\t\t\treturn 6;\n\t\tcase \"eta\":\n\t\t\treturn 7;\n\t\tdefault:\n\t\t\treturn 0;\n\t}\n}\n" },
	{ "Derived", "Small", L"{\n\tswitch (key)\n\t{\n\t\tcase \"on\":\n\t\t\treturn 1;\n\t\tcase \"off\":\n\t\t\treturn 0;\n\t\tdefault:\n\t\t\treturn -1;\n\t}\n}\n" },
	{ "Derived", "TryGet", L"{\n\tint value;\n\t\n\treturn map.TryGetValue(key, out value) && value > 0;\n}\n" },
	{ "Derived", "UseSwap", L"{\n\tint y;\n\t\n\tint x = 3;\n\tthis.Swap(ref x, out y);\n\treturn x + y;\n}\n" },
	{ "Derived", "Checked", L"{\n\treturn checked(a * b + 1);\n}\n" },
	{ "Derived", "Unsigned", L"{\n\treturn (uint)a >> 3;\n}\n" },
	{ "Derived", "Filtered", L"{\n\ttry\n\t{\n\t\treturn int.Parse(s);\n\t}\n\tcatch (FormatException ex) when (ex.Message.Length > 3 && s != null)\n\t{\n\t\treturn -1;\n\t}\n}\n" },
	{ "Derived", "Pick", L"{\n\treturn a.CompareTo(b) <= 0 ? b : a;\n}\n" },
	{ "Derived", nullptr, L"namespace Patterns\n{\n\t[Serializable]\n\t[Note(\"derived\", 2, Tag = \"x\")]\n\tpublic class Derived : Base\n\t{\n\t\tprivate readonly object gate = new object();\n\t\tprivate List<int> items = new List<int>();\n\t\tpublic int Hits;\n\t\t\n\t\tpublic Derived(int seed) : base(seed * 2)\n\t\t{\n\t\t\tthis.Hits = 1;\n\t\t}\n\t\t\n\t\tpublic Derived() : this(7)\n\t\t{\n\t\t}\n\t\t\n\t\tpublic int SumArray(int[] data)\n\t\t{\n\t\t\tint total = 0;\n\t\t\tforeach (int x in data)\n\t\t\t{\n\t\t\t\ttotal += x;\n\t\t\t}\n\t\t\treturn total;\n\t\t}\n\t\t\n\t\tpublic int SumList(List<int> data)\n\t\t{\n\t\t\tint total = 0;\n\t\t\tforeach (int x in data)\n\t\t\t{\n\t\t\t\ttotal += x;\n\t\t\t}\n\t\t\treturn total;\n\t\t}\n\t\t\n\t\tpublic int SumEnum(IEnumerable<int> data)\n\t\t{\n\t\t\tint total = 0;\n\t\t\tforeach (int x in data)\n\t\t\t{\n\t\t\t\ttotal += x;\n\t\t\t}\n\t\t\treturn total;\n\t\t}\n\t\t\n\t\tpublic int SumPlain(IEnumerable data)\n\t\t{\n\t\t\tint total = 0;\n\t\t\tforeach (object x in data)\n\t\t\t{\n\t\t\t\ttotal += (int)x;\n\t\t\t}\n\t\t\treturn total;\n\t\t}\n\t\t\n\t\tpublic string ReadAll(string path)\n\t\t{\n\t\t\tusing (StreamReader reader = new StreamReader(path))\n\t\t\t{\n\t\t\t\treturn reader.ReadToEnd();\n\t\t\t}\n\t\t}\n\t\t\n\t\tpublic void Twice(string path)\n\t\t{\n\t\t\tusing (StreamReader a = new StreamReader(path))\n\t\t\tusing (StringReader b = new StringReader(\"x\"))\n\t\t\t{\n\t\t\t\tConsole.WriteLine(a.Peek() + b.Peek());\n\t\t\t}\n\t\t}\n\t\t\n\t\tpublic void Locked()\n\t\t{\n\t\t\tlock (this.gate)\n\t\t\t{\n\t\t\t\tthis.Hits++;\n\t\t\t}\n\t\t}\n\t\t\n\t\tpublic Func<int, int> Adder(int k)\n\t\t{\n\t\t\treturn x => x + k;\n\t\t}\n\t\t\n\t\tpublic int Count(List<int> data, int limit)\n\t\t{\n\t\t\treturn data.FindAll(x => x > limit).Count;\n\t\t}\n\t\t\n\t\tpublic Predicate<int> Static()\n\t\t{\n\t\t\treturn x => x > 3;\n\t\t}\n\t\t\n\t\tpublic Action Bound()\n\t\t{\n\t\t\treturn new Action(this.Locked);\n\t\t}\n\t\t\n\t\tpublic int CallBack(Func<int, int> f)\n\t\t{\n\t\t\treturn f(3) + f(4);\n\t\t}\n\t\t\n\t\tpublic async Task<int> Fetch(Task<int> source)\n\t\t{\n\t\t\tint a = await source;\n\t\t\treturn a + await source;\n\t\t}\n\t\t\n\t\tpublic async Task Pause()\n\t\t{\n\t\t\tawait Task.Delay(10);\n\t\t\tConsole.WriteLine(\"done\");\n\t\t}\n\t\t\n\t\tpublic IEnumerable<int> Range(int n)\n\t\t{\n\t\t\tfor (int i = 0; i < n; i++)\n\t\t\t{\n\t\t\t\tyield return i * 2;\n\t\t\t}\n\t\t}\n\t\t\n\t\tpublic IEnumerator<string> Words()\n\t\t{\n\t\t\tyield return \"a\";\n\t\t\tyield return \"b\";\n\t\t}\n\t\t\n\t\tpublic int Lookup(string key)\n\t\t{\n\t\t\tswitch (key)\n\t\t\t{\n\t\t\t\tcase \"alpha\":\n\t\t\t\t\treturn 1;\n\t\t\t\tcase \"beta\":\n\t\t\t\t\treturn 2;\n\t\t\t\tcase \"gamma\":\n\t\t\t\t\treturn 3;\n\t\t\t\tcase \"delta\":\n\t\t\t\t\treturn 4;\n\t\t\t\tcase \"epsilon\":\n\t\t\t\t\treturn 5;\n\t\t\t\tcase \"zeta\":\n\t\t\t\t\treturn 6;\n\t\t\t\tcase \"eta\":\n\t\t\t\t\treturn 7;\n\t\t\t\tdefault:\n\t\t\t\t\treturn 0;\n\t\t\t}\n\t\t}\n\t\t\n\t\tpublic int Small(string key)\n\t\t{\n\t\t\tswitch (key)\n\t\t\t{\n\t\t\t\tcase \"on\":\n\t\t\t\t\treturn 1;\n\t\t\t\tcase \"off\":\n\t\t\t\t\treturn 0;\n\t\t\t\tdefault:\n\t\t\t\t\treturn -1;\n\t\t\t}\n\t\t}\n\t\t\n\t\tpublic bool TryGet(Dictionary<string, int> map, string key)\n\t\t{\n\t\t\tint value;\n\t\t\t\n\t\t\treturn map.TryGetValue(key, out value) && value > 0;\n\t\t}\n\t\t\n\t\tpublic int Swap(ref int a, out int b)\n\t\t{\n\t\t\tb = a;\n\t\t\ta = 0;\n\t\t\treturn b;\n\t\t}\n\t\t\n\t\tpublic int UseSwap()\n\t\t{\n\t\t\tint y;\n\t\t\t\n\t\t\tint x = 3;\n\t\t\tthis.Swap(ref x, out y);\n\t\t\treturn x + y;\n\t\t}\n\t\t\n\t\tpublic int Checked(int a, int b)\n\t\t{\n\t\t\treturn checked(a * b + 1);\n\t\t}\n\t\t\n\t\tpublic uint Unsigned(int a)\n\t\t{\n\t\t\treturn (uint)a >> 3;\n\t\t}\n\t\t\n\t\tpublic long Widen(uint a)\n\t\t{\n\t\t\treturn a;\n\t\t}\n\t\t\n\t\tpublic int Filtered(string s)\n\t\t{\n\t\t\ttry\n\t\t\t{\n\t\t\t\treturn int.Parse(s);\n\t\t\t}\n\t\t\tcatch (FormatException ex) when (ex.Message.Length > 3 && s != null)\n\t\t\t{\n\t\t\t\treturn -1;\n\t\t\t}\n\t\t}\n\t\t\n\t\tpublic void Defaults(int a = 5, string b = \"q\", double c = 1.5, object d = null)\n\t\t{\n\t\t}\n\t\t\n\t\tpublic int Many(params int[] values)\n\t\t{\n\t\t\treturn values.Length;\n\t\t}\n\t\t\n\t\tpublic T Pick<T>(T a, T b) where T : class, IComparable<T>, new()\n\t\t{\n\t\t\treturn a.CompareTo(b) <= 0 ? b : a;\n\t\t}\n\t\t\n\t\tpublic void Generic<TKey, TValue>(Dictionary<TKey, TValue> map) where TKey : struct\n\t\t{\n\t\t\tConsole.WriteLine(map.Count);\n\t\t}\n\t}\n}\n" },
	{ "Box`1", nullptr, L"namespace Patterns\n{\n\tpublic class Box<T> where T : IDisposable\n\t{\n\t\tpublic T Item;\n\t\t\n\t\tpublic void Close()\n\t\t{\n\t\t\tthis.Item.Dispose();\n\t\t}\n\t\t\n\t\tpublic Box()\n\t\t{\n\t\t}\n\t}\n}\n" },
	{ "NoteAttribute", nullptr, L"namespace Patterns\n{\n\t[AttributeUsage(AttributeTargets.Class | AttributeTargets.Method, AllowMultiple = true)]\n\tpublic sealed class NoteAttribute : Attribute\n\t{\n\t\tpublic string Tag;\n\t\t\n\t\tpublic string Text { get; set; }\n\t\t\n\t\tpublic int Level { get; set; }\n\t\t\n\t\tpublic NoteAttribute(string text, int level)\n\t\t{\n\t\t\tthis.Text = text;\n\t\t\tthis.Level = level;\n\t\t}\n\t}\n}\n" },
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
