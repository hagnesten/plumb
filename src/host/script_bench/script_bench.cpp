#ifdef PLUMB_HARNESS

#include "host/script_bench/script_bench.h"
#include "host/headless/capture.h"
#include "ui/core/app/app.h"
#include "base/clock/clock.h"
#include "base/writer/writer.h"
#include "x86/decoder/decoder.h"

bool host::script_bench_mode ( ) {

	const wchar_t* target = argument ( L"--script-bench" );

	if ( !target )
		return false;

	ui::app* app = new ui::app ( );
	base::list < char > out;
	int32_t rounds = static_cast < int32_t > ( number_argument ( L"--rounds", 3 ) );

	app->persist = false;
	app->settings_frozen = true;
	app->analysis_sync = true;
	x86::prepare ( );

	for ( int32_t a = 1; a < argument_count; a++ ) {

		if ( !base::same_text ( arguments [ a ], L"--script" ) || a + 1 >= argument_count )
			continue;

		const wchar_t* path = arguments [ a + 1 ];

		for ( int32_t mode = 0; mode < 2; mode++ ) {

			double best = 1e30;
			base::list < wchar_t > first;

			for ( int32_t r = 0; r < rounds; r++ ) {

				base::list < wchar_t > captured;

				app->script_jit = mode == 0;

				double started = base::seconds ( );

				app->run_script_file ( path, &captured );

				double took = ( base::seconds ( ) - started ) * 1000.0;

				if ( took < best )
					best = took;

				if ( !r )
					first = base::move ( captured );

			}

			base::writer line;

			line.add ( path ).add ( mode == 0 ? L"  jit  " : L"  interpreted  " ).fixed ( best, 1 ).add ( L" ms  " );

			for ( int32_t i = 0; i < first.count ( ) && i < 60; i++ ) {

				if ( first [ static_cast < size_t > ( i ) ] != L'\n' )
					line.add ( first [ static_cast < size_t > ( i ) ] );

			}

			append ( out, line );

		}

	}

	write_text ( target, out );

	return true;

}

#endif