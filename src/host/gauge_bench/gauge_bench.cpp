#ifdef PLUMB_HARNESS

#include "host/gauge_bench/gauge_bench.h"
#include "host/headless/capture.h"
#include "gauge/process/process.h"
#include "gauge/scan/scan.h"
#include "gauge/value/value.h"
#include "gauge/pointers/pointers.h"
#include "fitting/model/model.h"
#include "fitting/guess/guess.h"
#include "base/clock/clock.h"
#include "base/writer/writer.h"

void host::bench_line ( base::list < char >& out, const wchar_t* step, double milliseconds, const wchar_t* detail ) {

	base::writer line;

	line.add ( step ).add ( L"  " ).fixed ( milliseconds, 2 ).add ( L" ms" );

	if ( detail && detail [ 0 ] )
		line.add ( L"  " ).add ( detail );

	append ( out, line );

}

bool host::gauge_bench_mode ( ) {

	const wchar_t* target = argument ( L"--gauge-bench" );

	if ( !target )
		return false;

	uint32_t pid = static_cast < uint32_t > ( number_argument ( L"--pid", 0 ) );
	uint64_t planted = static_cast < uint64_t > ( number_argument ( L"--plant", 0 ) );
	base::list < char > out;
	gauge::process_handle handle;
	base::list < gauge::process_entry > processes;
	base::list < gauge::module_span > modules;
	base::list < gauge::region > regions;
	base::writer detail;
	double started = base::seconds ( );

	gauge::list_processes ( processes );
	detail.number ( processes.count ( ) ).add ( L" processes" );
	bench_line ( out, L"list processes", ( base::seconds ( ) - started ) * 1000.0, detail.text ( ) );

	started = base::seconds ( );

	if ( !gauge::open_process ( handle, pid, L"target" ) ) {

		append ( out, base::writer ( ).add ( L"FAIL open" ) );
		write_text ( target, out );

		return true;

	}

	bench_line ( out, L"open process", ( base::seconds ( ) - started ) * 1000.0, L"" );

	gauge::source from = gauge::process_source ( handle );

	for ( int32_t round = 0; round < 3; round++ ) {

		started = base::seconds ( );
		gauge::process_modules ( &handle, modules );
		detail.clear ( );
		detail.number ( modules.count ( ) ).add ( L" modules" );
		bench_line ( out, L"modules", ( base::seconds ( ) - started ) * 1000.0, detail.text ( ) );

	}

	started = base::seconds ( );
	gauge::process_regions ( &handle, regions );

	uint64_t committed = 0;

	for ( const gauge::region& item : regions )
		committed += item.size;

	detail.clear ( );
	detail.number ( regions.count ( ) ).add ( L" regions, " ).number ( static_cast < int64_t > ( committed >> 20 ) ).add ( L" MB readable" );
	bench_line ( out, L"regions", ( base::seconds ( ) - started ) * 1000.0, detail.text ( ) );

	gauge::session s;
	gauge::scan_options options;
	gauge::query q;
	base::writer problem;

	gauge::build_query ( q, gauge::value_type::DWORD, gauge::rule::EXACT, L"13371337", nullptr, true, problem );
	gauge::reset ( s );
	started = base::seconds ( );
	gauge::first_scan ( s, from, q, options, problem );
	detail.clear ( );
	detail.number ( s.total ).add ( L" results, " ).number ( static_cast < int64_t > ( s.scanned >> 20 ) ).add ( L" MB scanned" );
	bench_line ( out, L"first scan exact dword", ( base::seconds ( ) - started ) * 1000.0, detail.text ( ) );

	gauge::build_query ( q, gauge::value_type::DWORD, gauge::rule::UNCHANGED, nullptr, nullptr, false, problem );
	started = base::seconds ( );
	gauge::next_scan ( s, from, q, options, problem );
	detail.clear ( );
	detail.number ( s.total ).add ( L" results" );
	bench_line ( out, L"next scan unchanged", ( base::seconds ( ) - started ) * 1000.0, detail.text ( ) );

	gauge::session unknown;

	gauge::build_query ( q, gauge::value_type::DWORD, gauge::rule::UNKNOWN, nullptr, nullptr, false, problem );
	gauge::reset ( unknown );
	started = base::seconds ( );
	gauge::first_scan ( unknown, from, q, options, problem );
	detail.clear ( );
	detail.number ( unknown.total ).add ( L" slots" ).add ( unknown.snapshot ? L", snapshot" : L", list" );
	bench_line ( out, L"first scan unknown dword", ( base::seconds ( ) - started ) * 1000.0, detail.text ( ) );

	gauge::build_query ( q, gauge::value_type::DWORD, gauge::rule::CHANGED, nullptr, nullptr, false, problem );
	started = base::seconds ( );
	gauge::next_scan ( unknown, from, q, options, problem );
	detail.clear ( );
	detail.number ( unknown.total ).add ( L" changed" );
	bench_line ( out, L"next scan changed", ( base::seconds ( ) - started ) * 1000.0, detail.text ( ) );

	gauge::session floats;

	gauge::build_query ( q, gauge::value_type::FLOAT, gauge::rule::EXACT, L"3.5", nullptr, false, problem );
	gauge::reset ( floats );
	started = base::seconds ( );
	gauge::first_scan ( floats, from, q, options, problem );
	detail.clear ( );
	detail.number ( floats.total ).add ( L" results" );
	bench_line ( out, L"first scan exact float", ( base::seconds ( ) - started ) * 1000.0, detail.text ( ) );

	if ( planted ) {

		gauge::pointer_scan scan;
		gauge::pointer_options pointer_settings;

		started = base::seconds ( );
		gauge::scan_pointers ( scan, from, planted, pointer_settings, problem );
		uint64_t holder = number_argument ( L"--holder", 0 );
		uint64_t held = 0;

		if ( holder )
			from.read ( from.context, holder, &held, 8 );

		detail.clear ( );
		detail.number ( scan.paths.count ( ) ).add ( L" paths, " ).number ( static_cast < int64_t > ( scan.links ) ).add ( L" links" ).add ( scan.truncated ? L", truncated" : L"" ).add ( L", holder has " ).hex ( held ).add ( L" " ).add ( problem.text ( ) );
		bench_line ( out, L"pointer scan", ( base::seconds ( ) - started ) * 1000.0, detail.text ( ) );

		fitting::model model;
		fitting::guess_context context;
		wchar_t address [ 32 ];
		base::writer text;

		text.hex ( planted );
		base::copy_text ( text.text ( ), address, 32 );

		int32_t made = fitting::add_class ( model, L"Thing", address, 0x400 );

		started = base::seconds ( );
		fitting::prepare_guess ( context, from );
		bench_line ( out, L"guess prepare", ( base::seconds ( ) - started ) * 1000.0, L"" );

		started = base::seconds ( );

		int32_t guessed = fitting::guess_class ( model, made, context, planted );

		detail.clear ( );
		detail.number ( guessed ).add ( L" fields of " ).number ( made >= 0 ? model.classes [ static_cast < size_t > ( made ) ].nodes.count ( ) : -1 ).add ( L" nodes" );
		bench_line ( out, L"guess types 0x400", ( base::seconds ( ) - started ) * 1000.0, detail.text ( ) );

		uint8_t page [ 0x1000 ];

		started = base::seconds ( );

		for ( int32_t frame = 0; frame < 240; frame++ )
			from.read ( from.context, planted & ~0xFFFull, page, sizeof ( page ) );

		bench_line ( out, L"live refresh 240 frames", ( base::seconds ( ) - started ) * 1000.0, L"one page per frame" );

	}

	gauge::close_process ( handle );
	write_text ( target, out );

	return true;

}

#endif
