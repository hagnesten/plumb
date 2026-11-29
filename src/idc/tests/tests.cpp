#include "idc/tests/tests.h"
#include "idc/engine/engine.h"
#include "idc/convert/convert.h"
#include "base/strings/strings.h"

const idc::test_case idc::test_cases [ ] = {

	{ L"arithmetic",
		L"static main() {\n"
		L"  msg(\"%d %d %d\\n\", 7/2, -7/2, -7%2);\n"
		L"  msg(\"%d %d\\n\", 1 << 63, -8 >> 1);\n"
		L"  msg(\"%d\\n\", 0x100000000 * 0x100000000);\n"
		L"  msg(\"%x %X %o\\n\", 255, 255, 8);\n"
		L"  msg(\"%d %d %d\\n\", !0, ~0, -(-3));\n"
		L"  msg(\"%d %d\\n\", 0x10 && 0, 0 || 5);\n"
		L"  msg(\"%d\\n\", 5 > 3 ? 10 : 20);\n"
		L"  msg(\"%d %d\\n\", 'AB', 0b101);\n"
		L"  msg(\"%d %d\\n\", 07, 0xFFFFFFFFFFFFFFFF > 0);\n"
		L"}\n",
		L"3 -3 -1\n-9223372036854775808 -4\n0\nff FF 10\n1 -1 3\n0 1\n10\n16706 5\n7 0\n", 0 },

	{ L"strings",
		L"static main() {\n"
		L"  auto s = \"hello\";\n"
		L"  msg(\"[%s][%s][%s][%s][%s]\\n\", s[1:3], s[1], s[-1], s[2:], s[:2]);\n"
		L"  s[1:3] = \"EL\";\n"
		L"  msg(\"[%s]\\n\", s);\n"
		L"  msg(\"%d %d %d\\n\", strlen(\"abc\"), strstr(\"hello\", \"ll\"), strstr(\"abc\", \"\"));\n"
		L"  msg(\"[%s][%s]\\n\", substr(\"hello\", 2, -1), substr(\"hello\", 3, 100));\n"
		L"  msg(\"%s|%s\\n\", toupper(\"aB\"), tolower(\"aB\"));\n"
		L"  msg(\"%d %d %d\\n\", atol(\"12\"), xtol(\"ff\"), atol(\"0x10\"));\n"
		L"  msg(\"%d [%s]\\n\", ord(\"A\"), trim(\"a b  \"));\n"
		L"  msg(\"%s %s %s\\n\", ltoa(255, 16), ltoa(10, 2), ltoa(-5, 10));\n"
		L"  msg(\"[%s] %d [%s]\\n\", \"a\" + 65, 65 + \"a\", \"a\" + 1.5);\n"
		L"  msg(\"%d %d %d\\n\", \"10\" * 2, \" 0x10\" * 1, \"12abc\" * 2);\n"
		L"  msg(\"[%s]\\n\", sprintf(\"%5s|%-5s|%.2s\", \"ab\", \"ab\", \"abcdef\"));\n"
		L"  msg(\"[%s]\\n\", sprintf(\"%#x %+d %x %05d\", 255, 5, -1, -3));\n"
		L"  msg(\"%s %s\\n\", \"con\" \"cat\", form(\"%d-%s\", 5, \"x\"));\n"
		L"  msg(\"%d %d %d %d\\n\", \"abc\" == \"abc\", \"abc\" < \"abd\", \"5\" == 5, \"abc\" == 0);\n"
		L"  msg(\"[%s][%s][%s]\\n\", s[9], s[-9:2], s[3:1]);\n"
		L"}\n",
		L"[el][e][o][llo][he]\n[hELlo]\n3 2 -1\n[llo][lo]\nAB|ab\n12 255 0\n65 [a b]\nFF 1010 18446744073709551611\n[aA] 65 [a1.5]\n20 16 24\n[   ab|ab   |ab]\n[0xff +5 ffffffffffffffff -0003]\nconcat 5-x\n1 1 1 0\n[][hE][]\n", 0 },

	{ L"floats",
		L"static main() {\n"
		L"  msg(\"%s|%s|%s|%s|%s\\n\", 1.5 + 1, 10 / 4.0, 0.1, 100.0, -0.5);\n"
		L"  msg(\"%d %d %d\\n\", 1.9, 3 == 3.0, 1.5 > 1);\n"
		L"  msg(\"%s %d %s\\n\", float(3), long(3.9), 123456789.0);\n"
		L"  msg(\"%f|%5.1f|%g\\n\", 2.25, 2.0, 1e-5);\n"
		L"}\n",
		L"2.5|2.5|1.0e-1|1.0e2|-5.0e-1\n1 1 1\n3.0 3 1.23456789e8\n2.25|  2.0|1.0e-5\n", 0 },

	{ L"classes",
		L"class Point {\n"
		L"  Point(x, y) { this.x = x; this.y = y; }\n"
		L"  sum() { return this.x + this.y; }\n"
		L"};\n"
		L"class P3 : Point {\n"
		L"  P3(x, y, z) : Point(x, y) { this.z = z; }\n"
		L"  sum() { return Point::sum(this) + this.z; }\n"
		L"};\n"
		L"class Lazy {\n"
		L"  __getattr__(name) { return \"computed \" + name; }\n"
		L"  __setattr__(name, v) { setattr(this, name, v * 2); }\n"
		L"};\n"
		L"static main() {\n"
		L"  auto p = Point(2, 3), o, k, l;\n"
		L"  msg(\"%d %d\\n\", p.sum(), p.x);\n"
		L"  p = P3(1, 2, 3);\n"
		L"  msg(\"%d %d\\n\", p.sum(), p.y);\n"
		L"  o = object();\n"
		L"  o.a = 5; o[0] = 7; o.b = \"bee\";\n"
		L"  msg(\"%d %d %d\\n\", hasattr(o, \"a\"), hasattr(o, \"zz\"), o[0]);\n"
		L"  setattr(o, \"c\", 9);\n"
		L"  delattr(o, \"a\");\n"
		L"  for (k = firstattr(o); k != 0; k = nextattr(o, k)) msg(\"%s \", k);\n"
		L"  msg(\"%s\\n\", getattr(o, \"b\"));\n"
		L"  o = {\"n\": 1, m: \"two\"};\n"
		L"  msg(\"%d %s\\n\", o.n, o.m);\n"
		L"  l = new Lazy();\n"
		L"  l.x = 5;\n"
		L"  msg(\"%d %s\\n\", l.x, l.y);\n"
		L"  o = [10, 20, 30, 40];\n"
		L"  k = o[1:3];\n"
		L"  msg(\"%d %d %d\\n\", hasattr(k, 0), k[1], k[2]);\n"
		L"  msg(\"%s %d\\n\", p, p == p);\n"
		L"}\n",
		L"5 2\n6 2\n1 0 7\n0 b c bee\n1 two\n10 computed y\n0 20 30\n<obj> 1\n", 0 },

	{ L"exceptions",
		L"static thrower(x) { throw x * 2; }\n"
		L"static main() {\n"
		L"  auto e, o;\n"
		L"  try { thrower(21); } catch (e) { msg(\"caught %d\\n\", e); }\n"
		L"  try { throw \"str\"; } catch (e) { msg(\"caught %s\\n\", e); }\n"
		L"  try { e = 1 / 0; } catch (e) { msg(\"[%s] %d %s\\n\", e.description, e.line, e.file); }\n"
		L"  o = object();\n"
		L"  try { e = o.zzz; } catch (e) { msg(\"[%s]\\n\", e.description); }\n"
		L"  try { e = nosuch(1); } catch (e) { msg(\"[%s]\\n\", e.description); }\n"
		L"  try { e = substr(); } catch (e) { msg(\"[%s]\\n\", e.description); }\n"
		L"  try { try { throw 1; } catch (e) { throw e + 1; } } catch (e) { msg(\"nested %d\\n\", e); }\n"
		L"  try { e = !\"x\"; } catch (e) { msg(\"[%s]\\n\", e.description); }\n"
		L"  try { e = 7.5 % 2; } catch (e) { msg(\"[%s]\\n\", e.description); }\n"
		L"}\n",
		L"caught 42\ncaught str\n[Zero divide] 6 test.idc\n[No such attribute: object.zzz]\n[The IDC function 'nosuch' is not supported in Plumb.]\n[Bad number of arguments for function 'substr']\nnested 2\n[IDC type conversion error]\n[IDC type conversion error]\n", 0 },

	{ L"loops",
		L"static main() {\n"
		L"  auto i = 0, total = 0;\n"
		L"  do { i++; } while (i < 5);\n"
		L"  msg(\"%d\\n\", i);\n"
		L"  for (i = 0; i < 10; i++) { if (i == 3) continue; if (i == 6) break; total = total + i; }\n"
		L"  msg(\"%d %d\\n\", i, total);\n"
		L"  i = 0; while (1) { i++; if (i > 100) break; }\n"
		L"  msg(\"%d\\n\", i);\n"
		L"  i = 1; i += 4; i -= 1; i *= 3; i <<= 1; i |= 1; i %= 7;\n"
		L"  msg(\"%d\\n\", i);\n"
		L"  for (i = 0, total = 10; i < 3; i++, total--) ;\n"
		L"  msg(\"%d %d %d %d\\n\", i, total, i++, ++i);\n"
		L"}\n",
		L"5\n6 12\n101\n4\n3 7 3 5\n", 0 },

	{ L"functions",
		L"static fact(n) { if (n <= 1) return 1; return n * fact(n - 1); }\n"
		L"static fib(n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }\n"
		L"static inc(v) { v = v + 1; }\n"
		L"static add(a, b = 10) { return a + b; }\n"
		L"extern counter;\n"
		L"static bump() { counter++; }\n"
		L"static main() {\n"
		L"  auto i = 5, r, f;\n"
		L"  msg(\"%d %d\\n\", fact(10), fib(20));\n"
		L"  inc(i); msg(\"%d\\n\", i);\n"
		L"  inc(&i); msg(\"%d\\n\", i);\n"
		L"  r = &i; r = 9; msg(\"%d\\n\", i);\n"
		L"  bump(); bump(); msg(\"%d\\n\", counter);\n"
		L"  f = fact; msg(\"%d %d %d\\n\", f(5), add(1), add(1, 2));\n"
		L"  msg(\"%d %d %d %d\\n\", value_is_string(\"a\"), value_is_long(1), value_is_float(1.5), value_is_func(f));\n"
		L"  msg(\"%s %s %s\\n\", typeof(1), typeof(\"a\"), typeof(object()));\n"
		L"}\n",
		L"3628800 6765\n5\n6\n9\n2\n120 11 3\n1 1 1 1\nlong string object\n", 0 },

	{ L"print",
		L"static main() { print(1, \"two\", 1.5); print(-1); }\n",
		L"          1.        1h           1o 0000000000000000000000000000000000000000000000000000000000000001b '........'\n\"two\"\n\"1.5\"\n"
		L"         -1. FFFFFFFFFFFFFFFFh 1777777777777777777777o 1111111111111111111111111111111111111111111111111111111111111111b '........'\n", 0 },

	{ L"preprocessor",
		L"#include <idc.idc>\n"
		L"#define TWO 2\n"
		L"#define SQUARE(x) ((x) * (x))\n"
		L"#ifdef __EA64__\n"
		L"#define BITS 64\n"
		L"#else\n"
		L"#define BITS 32\n"
		L"#endif\n"
		L"#if TWO > 1 && defined(SQUARE)\n"
		L"#define OK \"yes\"\n"
		L"#endif\n"
		L"/* a comment\n spanning lines */\n"
		L"static main() { msg(\"%d %d %d %s %d %d\\n\", TWO, SQUARE(TWO + 1), BITS, OK, BADADDR, is_code(FF_CODE | FF_IVL)); }\n",
		L"2 9 64 yes -1 1\n", 0 },

	{ L"undefined_variable",
		L"static main() { msg(\"%d\\n\", nope); }\n",
		L"error 1,29: Variable 'nope' is undefined.\n", 0 },

	{ L"missing_semicolon",
		L"static main() { auto x = 1 x = 2; }\n",
		L"error 1,28: Expected ';' after the declaration. Near 'x'.\n", 0 },

	{ L"uncaught",
		L"static main() { auto o = object(); msg(\"%d\", o.missing); }\n",
		L"error 1,48: No such attribute: object.missing\n", 0 },

	{ L"step_limit",
		L"static main() { auto e; try { while (1) { } } catch (e) { msg(\"caught\\n\"); } }\n",
		L"error 1,31: The script ran past its step limit.\n", 10000 },

	{ L"recursion_limit",
		L"static f(n) { return f(n + 1); }\nstatic main() { f(0); }\n",
		L"error 1,23: Too many nested calls: the limit is 200.\n", 0 },

	{ L"qexit",
		L"static main() { msg(\"a\\n\"); qexit(0); msg(\"b\\n\"); }\n",
		L"a\n", 0 },

	{ L"refused",
		L"static main() { exec_idc(\"x\"); }\n",
		L"error 1,25: 'exec_idc' runs code from outside the script, which isn't allowed in Plumb.\n", 0 },

	{ L"no_switch",
		L"static main() { switch (1) { } }\n",
		L"error 1,17: IDC has no switch statement. Use if/else instead. Near 'switch'.\n", 0 },

	{ L"no_file",
		L"static main() { msg(\"%x\\n\", get_wide_byte(0x1000)); }\n",
		L"error 1,42: No file is open.\n", 0 },

};

const int32_t idc::test_case_count = sizeof ( idc::test_cases ) / sizeof ( idc::test_cases [ 0 ] );

void idc::test_host::print ( const wchar_t* text, int32_t length ) {

	append ( output, text, length );

}

void idc::run_case ( const test_case& item, base::list < wchar_t >& output ) {

	engine* machine = new engine ( );
	test_host terminal;

	if ( item.step_limit )
		machine->step_limit = item.step_limit;

	bool ok = machine->load ( item.source, L"test.idc", terminal ) && machine->run ( terminal );

	output = terminal.output;

	if ( !ok ) {

		append ( output, L"error " );
		append_signed ( output, machine->error.line );
		output.push ( L',' );
		append_signed ( output, machine->error.column );
		append ( output, L": " );
		append ( output, machine->error.message );
		output.push ( L'\n' );

	}

	delete machine;

}

int32_t idc::self_test ( wchar_t* report, int32_t room ) {

	base::list < wchar_t > text;
	int32_t passed = 0;

	for ( int32_t i = 0; i < test_case_count; i++ ) {

		const test_case& item = test_cases [ i ];
		base::list < wchar_t > output;

		run_case ( item, output );

		int32_t length = base::text_length ( item.expected );
		bool same = output.count ( ) == length;

		for ( int32_t k = 0; same && k < length; k++ )
			same = output [ static_cast < size_t > ( k ) ] == item.expected [ k ];

		if ( same ) {

			passed++;

			continue;

		}

		append ( text, L"idc test " );
		append ( text, item.name );
		append ( text, L" failed\n--- got\n" );
		append ( text, output.data ( ), output.count ( ) );
		append ( text, L"--- expected\n" );
		append ( text, item.expected );

	}

	append_signed ( text, passed );
	text.push ( L'/' );
	append_signed ( text, test_case_count );
	append ( text, L" idc tests passed\n" );

	int32_t used = base::text_length ( report );

	for ( int32_t i = 0; i < text.count ( ) && used < room - 1; i++ )
		report [ used++ ] = text [ static_cast < size_t > ( i ) ];

	report [ used ] = 0;

	return test_case_count - passed;

}
