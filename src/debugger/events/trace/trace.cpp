#include "debugger/events/trace/trace.h"
#include "debugger/core/state/state.h"
#include "debugger/core/log/log.h"
#include "debugger/target/memory/memory.h"
#include "debugger/remote/session/session.h"
#include "debugger/events/writes/writes.h"
#include "debugger/wire/hooks/hooks.h"
#include "x86/decoder/decoder.h"
#include "x86/printer/printer.h"
#include "base/files/files.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include <windows.h>

void debugger::trace_text ( const char* text ) {

	for ( ; *text; text++ )
		trace_out.push ( *text );

}

void debugger::begin_trace ( void* thread ) {

	AcquireSRWLockShared ( &lock );
	trace_left = trace_wanted;
	ReleaseSRWLockShared ( &lock );

	if ( trace_left <= 0 || trace_left > trace_limit )
		trace_left = trace_left <= 0 ? 10000 : trace_limit;

	trace_done = 0;
	trace_out.clear ( );
	clear_writes ( );
	tracing = true;

	for ( int32_t i = 0; i < 18; i++ )
		trace_prior [ i ] = 0;

	get_registers ( thread, trace_prior );
	trace_text ( "address           bytes                   instruction                              changes\n" );
	trace_line ( thread );

}

void debugger::trace_line ( void* thread ) {

	uint64_t registers [ 18 ] = { };
	uint8_t bytes [ 16 ] = { };
	x86::instruction ins;
	base::writer line;

	get_registers ( thread, registers );

	uint64_t pc = registers [ 16 ];
	bool decoded = peek_code ( pc, bytes, 16 ) && x86::decode ( bytes, 16, pc, wide_target, ins );

	commit_write ( );

	if ( decoded )
		plan_write ( registers, ins, wide_target );

	line.hex ( pc, 16 ).add ( L"  " );

	int32_t length = decoded ? ins.length : 1;

	for ( int32_t i = 0; i < 8; i++ ) {

		if ( i < length )
			line.hex ( bytes [ i ], 2 ).add ( L" " );
		else
			line.add ( L"   " );

	}

	if ( decoded ) {

		wchar_t text [ 128 ];

		x86::format_text ( ins, text, 128, nullptr, 0 );
		line.add ( text );

		int32_t pad = 41 - base::text_length ( text );

		for ( int32_t i = 0; i < pad; i++ )
			line.add ( L" " );

	} else
		line.add ( L"??                                       " );

	for ( int32_t i = 0; i < 18; i++ ) {

		if ( registers [ i ] == trace_prior [ i ] || i == 16 )
			continue;

		line.add ( L" " ).add ( register_name ( i, wide_target ) ).add ( L"=" ).hex ( registers [ i ] );

	}

	for ( int32_t i = 0; i < 18; i++ )
		trace_prior [ i ] = registers [ i ];

	line.add ( L"\n" );

	for ( const wchar_t* at = line.text ( ); *at; at++ )
		trace_out.push ( static_cast < char > ( *at < 128 ? *at : '?' ) );

	trace_done++;

}

void debugger::end_trace ( wchar_t* note ) {

	if ( !tracing )
		return;

	tracing = false;
	commit_write ( );

	bool saved = files::write ( trace_path, trace_out.data ( ), trace_out.count ( ) );
	wchar_t message [ 700 ] = { };
	int32_t at = 0;

	append_text ( message, at, saved ? L"Run trace: " : L"Run trace could not be written: " );
	append_number ( message, at, static_cast < uint64_t > ( trace_done ), false );
	append_text ( message, at, L" instructions to " );
	append_text ( message, at, trace_path );
	log_text ( message );
	trace_out.clear ( );

	if ( note && !note [ 0 ] )
		lstrcpynW ( note, L"Run trace finished", 200 );

}

bool debugger::trace_step ( void* thread, wchar_t* note ) {

	trace_line ( thread );

	if ( --trace_left <= 0 ) {

		end_trace ( note );

		return true;

	}

	adjust ( thread, false, 0, true );

	return false;

}

bool debugger::start_trace ( int64_t steps, const wchar_t* path ) {

	if ( remote::engaged ( ) || !active ( ) || !path || !path [ 0 ] )
		return false;

	AcquireSRWLockExclusive ( &lock );
	trace_wanted = steps;
	lstrcpynW ( trace_path, path, 600 );
	ReleaseSRWLockExclusive ( &lock );
	send ( order::TRACE );

	return true;

}