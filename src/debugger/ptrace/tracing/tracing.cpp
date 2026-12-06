#include "debugger/ptrace/tracing/tracing.h"

#if defined ( __linux__ )

#include "debugger/ptrace/calls/calls.h"
#include "debugger/ptrace/events/events.h"
#include "debugger/ptrace/state/state.h"
#include "debugger/ptrace/traps/traps.h"
#include "debugger/target/memory/memory.h"
#include "debugger/target/registers/registers.h"
#include "x86/decoder/decoder.h"
#include "x86/printer/printer.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void debugger::trace::trace_text ( base::list < char >& out, const char* text ) {

	for ( ; *text; text++ )
		out.push ( *text );

}

void debugger::trace::trace_line ( int32_t id, uint64_t* prior, base::list < char >& out ) {

	user_registers raw;
	uint64_t registers [ 18 ] = { };

	if ( !read_registers ( id, raw ) )
		return;

	to_snapshot ( raw, registers );

	uint64_t pc = registers [ 16 ];
	uint8_t bytes [ 16 ] = { };
	x86::instruction ins;
	bool decoded = peek ( pc, bytes, 16 ) && x86::decode ( bytes, 16, pc, inferior.wide, ins );
	base::writer line;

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

		for ( int32_t pad = 41 - base::text_length ( text ); pad > 0; pad-- )
			line.add ( L" " );

	} else
		line.add ( L"??                                       " );

	for ( int32_t i = 0; i < 18; i++ ) {

		if ( i == 16 || registers [ i ] == prior [ i ] )
			continue;

		line.add ( L" " ).add ( register_name ( i, inferior.wide ) ).add ( L"=" ).hex ( registers [ i ] );

	}

	for ( int32_t i = 0; i < 18; i++ )
		prior [ i ] = registers [ i ];

	line.add ( L"\n" );

	for ( const wchar_t* at = line.text ( ); *at; at++ )
		out.push ( static_cast < char > ( *at < 128 ? *at : '?' ) );

}

void debugger::trace::run_trace ( int32_t id ) {

	wchar_t path [ 600 ] = { };
	int64_t steps = 0;

	bridge.guard.enter ( );
	steps = bridge.trace_wanted;
	base::copy_text ( bridge.trace_path, path, 600 );
	bridge.guard.leave ( );

	if ( steps <= 0 )
		steps = 10000;

	if ( steps > run_trace_limit )
		steps = run_trace_limit;

	base::list < char > out;
	uint64_t prior [ 18 ] = { };
	int64_t done = 0;
	step_result result = step_result::STEPPED;
	const wchar_t* reason = L"Run trace finished";

	trace_text ( out, "address           bytes                   instruction                              changes\n" );

	publish ( status::RUNNING, 0, L"Run trace" );

	while ( done < steps && inferior.alive ) {

		trace_line ( id, prior, out );
		done++;
		result = step_once ( id );

		if ( result != step_result::STEPPED )
			break;

		if ( done < steps && armed_at ( pc_of ( id ) ) ) {

			reason = L"Run trace stopped at a breakpoint";

			break;

		}

	}

	bool saved = path [ 0 ] && files::write ( path, out.data ( ), out.count ( ) );
	base::writer message;

	message.add ( saved ? L"Run trace: " : L"Run trace could not be written: " ).number ( done ).add ( L" instructions to " ).add ( path );
	log_line ( message.text ( ) );

	if ( result == step_result::GONE && !inferior.alive )
		return;

	finish_step ( id, result, reason );

}

bool debugger::start_trace ( int64_t steps, const wchar_t* path ) {

	if ( !active ( ) || !path || !path [ 0 ] || read ( ).state != status::PAUSED )
		return false;

	trace::bridge.guard.enter ( );
	trace::bridge.trace_wanted = steps;
	base::copy_text ( path, trace::bridge.trace_path, 600 );
	trace::bridge.guard.leave ( );
	send ( order::TRACE );

	return true;

}

#endif