#ifdef PLUMB_HARNESS

#include "script/tests/tests.h"
#include "script/engine/engine.h"
#include "base/strings/strings.h"

const script::script_case script::clike_cases [ clike_case_count ] = {

	{ L"functions, defines and loops",
	  L"#include <stdio.h>\n#define LIMIT 5\nunsigned int square(unsigned int x) { return x * x; }\nint main(void) {\n    int total = 0;\n    for (int i = 0; i < LIMIT; i++)\n        total += square(i);\n    printf(\"total=%d\", total);\n    printf(\" hex=%#x\\n\", 255u);\n    return 0;\n}\n",
	  L"total=30 hex=0xff\n" },

	{ L"casts truncate like C",
	  L"int main() {\n    printf(\"%d %d %u %d %d\\n\", (char)200, (short)70000, (BYTE)0x1ff, (bool)7, (int)(uint8_t)-1);\n}\n",
	  L"-56 4464 255 1 255\n" },

	{ L"switch with fall-through",
	  L"const char* name(int v) {\n    switch (v) {\n        case 1: return \"one\";\n        case 2:\n        case 3: return \"few\";\n        default: return \"many\";\n    }\n}\nint main() {\n    int count = 0;\n    for (int i = 0; i < 6; i++) {\n        switch (i % 3) {\n            case 0: count += 10; break;\n            case 1: count += 1;\n            default: count += 100;\n        }\n    }\n    printf(\"%s %s %s %d\\n\", name(1), name(3), name(9), count);\n}\n",
	  L"one few many 422\n" },

	{ L"arrays, initializers and sizeof",
	  L"int main() {\n    int a[4];\n    a[0] = 3;\n    int b[] = { 1, 2, 3 };\n    DWORD flags = 0x10UL | 0x01;\n    printf(\"%d %d %d %d %u\\n\", len(a), a[0] + a[3], b[2], sizeof(DWORD) + sizeof(char *), flags);\n}\n",
	  L"4 3 3 12 17\n" },

	{ L"output concatenates",
	  L"int main() {\n    printf(\"a\");\n    printf(\"b\");\n    puts(\"c\");\n    putchar('d');\n    print(\"e\");\n}\n",
	  L"abc\nd\ne\n" },

	{ L"pointers and NULL as numbers",
	  L"#pragma once\nuint64_t base = 0x140000000ULL;\nint main() {\n    char *p = NULL;\n    if (p == NULL)\n        puts(\"null\");\n    unsigned long long rva = 0x1234;\n    printf(\"%llx\\n\", base + rva);\n    do { rva >>= 4; } while (rva > 0x10);\n    printf(\"%x\\n\", rva);\n}\n",
	  L"null\n140001234\n1\n" },

	{ L"top-level statements still run before main",
	  L"var seen = \"top\";\nint main() { printf(\"%s main\\n\", seen); }\n",
	  L"top main\n" },

	{ L"JavaScript habits",
	  L"let total = 0;\nfunction add(a, b) { return a + b; }\nfor (let i = 0; i < 4; i++)\n    total = add(total, i);\nconst limit = 7;\nif (total === 6 && total !== limit)\n    console.log(\"six\", total);\n",
	  L"six 6\n" },

	{ L"switch inside compiled loops keeps break, continue and return",
	  L"int pick(int v) {\n    for (int i = 0; ; i++) {\n        switch (v) {\n            case 0: return 100 + i;\n            case 1: v = 0; continue;\n            default: v = 1; break;\n        }\n        v = 1;\n    }\n}\nint main() {\n    int total = 0;\n    for (int i = 0; i < 6; i++) {\n        switch (i) {\n            case 2: continue;\n            case 4: total += 1000; break;\n            default: total += i;\n        }\n        total += 10;\n    }\n    printf(\"%d %d %d %d\\n\", pick(0), pick(1), pick(5), total);\n}\n",
	  L"100 101 102 1059\n" },

	{ L"return from a top-level switch stops the script",
	  L"var n = 3;\nswitch (n) {\n    case 3: print(\"three\"); return;\n}\nprint(\"not reached\");\n",
	  L"three\n" },

};

bool script::capture_host::call ( engine& owner, const wchar_t* name, const value* args, int32_t count, value& result ) {

	return false;

}

void script::capture_host::print ( const wchar_t* text ) {

	for ( ; *text; text++ )
		output.push ( *text );

	output.push ( L'\n' );

}

bool script::capture_host::read_file ( const wchar_t* path, const wchar_t* from, base::list < wchar_t >& source, base::writer& resolved ) {

	return false;

}

bool script::run_case ( const wchar_t* source, bool jit, base::list < wchar_t >& output, base::writer& problem, bool echo, bool* compiled ) {

	engine* machine = new engine ( );
	capture_host sink;

	machine->jit_enabled = jit;
	machine->echo_result = echo;

	bool ok = machine->load ( source, L"case.psc", sink ) && machine->run ( sink );

	if ( !ok )
		problem.add ( L"line " ).number ( machine->error.line ).add ( L": " ).add ( machine->error.message );

	if ( compiled )
		*compiled = machine->jit_used;

	output = base::move ( sink.output );
	output.push ( 0 );
	delete machine;

	return ok;

}

int32_t script::self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	for ( const script_case& item : clike_cases ) {

		for ( int32_t pass = 0; pass < 2; pass++ ) {

			base::list < wchar_t > output;
			base::writer problem;
			bool compiled = false;
			bool ok = run_case ( item.source, pass == 1, output, problem, false, &compiled );

#if defined ( _M_X64 ) || defined ( __x86_64__ )

			if ( compiled != ( pass == 1 ) ) {

				failed++;
				notes.add ( L"psc fail " ).add ( item.name ).add ( pass ? L" (jit): fell back to the interpreter\n" : L" (interpreter): compiled\n" );

				continue;

			}

#endif

			if ( ok && base::same_text ( output.data ( ), item.expected ) ) {

				passed++;

				continue;

			}

			failed++;
			notes.add ( L"psc fail " ).add ( item.name ).add ( pass ? L" (jit): " : L" (interpreter): " );

			if ( !ok )
				notes.add ( problem.text ( ) );
			else
				notes.add ( L"got \"" ).add ( output.data ( ) ).add ( L"\"" );

			notes.add ( L"\n" );

		}

	}

	{

		base::list < wchar_t > output;
		base::writer problem;

		if ( !run_case ( L"#define SQUARE(x) x * x\nint main() { }\n", false, output, problem ) )
			passed++;
		else {

			failed++;
			notes.add ( L"psc fail function-like macros should be refused\n" );

		}

	}

	const wchar_t* const echo_sources [ ] = { L"len([1, 2, 3]) * 700", L"print(1)", L"var x = 5; x + 1;" };
	const wchar_t* const echo_expected [ ] = { L"= 2100 (0x834)\n", L"1\n", L"= 6\n" };

	for ( int32_t i = 0; i < 3; i++ ) {

		base::list < wchar_t > output;
		base::writer problem;
		bool ok = run_case ( echo_sources [ i ], true, output, problem, true );

		if ( ok && base::same_text ( output.data ( ), echo_expected [ i ] ) ) {

			passed++;

			continue;

		}

		failed++;
		notes.add ( L"psc fail echo of " ).add ( echo_sources [ i ] ).add ( L": got \"" ).add ( output.data ( ) ).add ( L"\" " ).add ( problem.text ( ) ).add ( L"\n" );

	}

	base::writer line;

	line.add ( notes.text ( ) ).add ( L"psc c-like: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return failed;

}

#endif