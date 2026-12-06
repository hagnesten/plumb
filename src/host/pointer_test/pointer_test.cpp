#ifdef PLUMB_HARNESS

#include "host/pointer_test/pointer_test.h"
#include "host/headless/capture.h"
#include "gauge/anchors/anchors.h"
#include "base/writer/writer.h"
#include "x86/decoder/decoder.h"

bool host::pointer_test_mode ( ) {

	const wchar_t* target = argument ( L"--pointer-test" );
	const wchar_t* build_a = argument ( L"--build-a" );

	if ( !target || !build_a )
		return false;

	base::list < char > out;
	int32_t failures = 0;

	x86::prepare ( );

	auto check = [ & ] ( const wchar_t* step, bool ok, const base::writer& detail ) {

		base::writer line;

		line.add ( ok ? L"ok   " : L"FAIL " ).add ( step ).add ( L": " ).add ( detail.text ( ) );
		append ( out, line );

		if ( !ok )
			failures++;

	};

	loader::binary file_a;
	base::writer problem;

	if ( !file_a.open ( build_a, problem ) ) {

		append ( out, base::writer ( ).add ( L"FAIL cannot open build a" ) );
		write_text ( target, out );

		return true;

	}

	analysis::database db;

	db.build ( file_a, nullptr );

	gauge::pointer_path path;

	path.module = 0;
	path.offset = number_argument ( L"--global-a", 0 );
	path.depth = 1;
	path.offsets [ 0 ] = static_cast < int32_t > ( number_argument ( L"--offset-a", 8 ) );

	gauge::anchor_set set;
	bool built = gauge::build_anchors ( db, file_a, path, set );
	base::writer detail;

	detail.number ( set.count ).add ( L" anchors" );

	for ( int32_t i = 0; i < set.count; i++ )
		detail.add ( L", " ).number ( set.items [ i ].length ).add ( L" bytes" );

	check ( L"anchors built from the first build", built && set.count >= 1, detail );

	base::writer text;

	gauge::format_anchors ( set, text );

	gauge::anchor_set back;
	bool parsed = gauge::parse_anchors ( text.text ( ), back );
	base::writer again;

	gauge::format_anchors ( back, again );
	check ( L"anchors survive being saved and read back", parsed && base::same_text ( text.text ( ), again.text ( ) ), base::writer ( ).add ( L"text " ).number ( text.size ( ) ).add ( L" characters" ) );

	gauge::anchor_result result;

	gauge::resolve_anchors ( file_a, back, path, result );
	check ( L"first build resolves to itself", result.state == gauge::anchor_state::SAME, base::writer ( ).add ( L"resolved " ).number ( result.resolved ).add ( L" of " ).number ( result.tried ) );

	const wchar_t* names [ 2 ] = { L"second build", L"third build" };
	const wchar_t* path_options [ 2 ] = { L"--build-b", L"--build-c" };
	const wchar_t* global_options [ 2 ] = { L"--expect-b-global", L"--expect-c-global" };
	const wchar_t* offset_options [ 2 ] = { L"--expect-b-offset", L"--expect-c-offset" };

	for ( int32_t b = 0; b < 2; b++ ) {

		const wchar_t* path_text = argument ( path_options [ b ] );

		if ( !path_text )
			continue;

		loader::binary file;
		base::writer ignored;

		if ( !file.open ( path_text, ignored ) ) {

			check ( names [ b ], false, base::writer ( ).add ( L"cannot open" ) );

			continue;

		}

		gauge::anchor_result moved;

		gauge::resolve_anchors ( file, back, path, moved );

		uint64_t want_global = number_argument ( global_options [ b ], 0 );
		int32_t want_offset = static_cast < int32_t > ( number_argument ( offset_options [ b ], 0 ) );
		base::writer found;

		gauge::describe_result ( path, moved, found );
		check ( names [ b ], moved.resolved >= 2 && ( moved.state == gauge::anchor_state::MOVED || moved.state == gauge::anchor_state::SAME ) && moved.offset == want_global && moved.offsets [ 0 ] == want_offset, base::writer ( ).add ( L"resolved " ).number ( moved.resolved ).add ( L" of " ).number ( moved.tried ).add ( L", " ).add ( found.text ( ) ) );

	}

	const wchar_t* other = argument ( L"--other" );

	if ( other ) {

		loader::binary file;
		base::writer ignored;

		if ( file.open ( other, ignored ) ) {

			gauge::anchor_result broken;

			gauge::resolve_anchors ( file, back, path, broken );

			base::writer found;

			gauge::describe_result ( path, broken, found );
			check ( L"an unrelated program is reported broken", broken.state == gauge::anchor_state::BROKEN || broken.state == gauge::anchor_state::AMBIGUOUS, found );

		}

	}

	append ( out, base::writer ( ).add ( L"failures " ).number ( failures ) );
	write_text ( target, out );

	return true;

}

#endif