#include "debugger/taps/calls/calls.h"

#if defined ( _WIN32 )

#include "debugger/core/state/state.h"
#include "debugger/traps/conditions/conditions.h"
#include "debugger/target/slots/slots.h"
#include "debugger/target/memory/memory.h"
#include "base/writer/writer.h"
#include <windows.h>

base::list < debugger::trace_function > debugger::trace_functions;

base::list < debugger::trace_event > debugger::trace_events;

base::list < debugger::trace_pending > debugger::trace_waiting;

uint64_t debugger::trace_serial = 0;

void debugger::set_trace_functions ( const trace_function* items, int32_t count ) {

	AcquireSRWLockExclusive ( &lock );
	trace_functions.clear ( );

	for ( int32_t i = 0; i < count && i < trace_function_limit; i++ )
		trace_functions.push ( items [ i ] );

	trace_waiting.clear ( );
	ReleaseSRWLockExclusive ( &lock );
	InterlockedIncrement ( &wanted_serial );

	if ( wake )
		SetEvent ( wake );

}

void debugger::resolve_calls ( base::list < spec_address >& out ) {

	AcquireSRWLockShared ( &lock );

	for ( int32_t i = 0; i < trace_functions.count ( ); i++ ) {

		spec_address& made = out.emplace ( );

		made.address = image_base + trace_functions [ static_cast < size_t > ( i ) ].rva;
		made.spec = -2 - i;

	}

	ReleaseSRWLockShared ( &lock );

}

bool debugger::trace_entered ( int32_t index, uint64_t at, void* thread ) {

	trace_function item;

	AcquireSRWLockShared ( &lock );

	bool known = index >= 0 && index < trace_functions.count ( );

	if ( known )
		item = trace_functions [ static_cast < size_t > ( index ) ];

	ReleaseSRWLockShared ( &lock );

	if ( !known )
		return false;

	uint64_t registers [ 18 ] = { };

	get_registers ( thread, registers );

	if ( !item.condition.empty ( ) ) {

		bool valid = false;
		bool holds = test_condition ( item.condition.get ( ), registers, register_set::X86, wide_target, valid );

		if ( valid && !holds )
			return false;

	}

	base::writer arguments;
	base::writer line;

	format_log ( item.arguments.get ( ), registers, register_set::X86, wide_target, memory_reader, nullptr, arguments );
	line.add ( item.name.get ( ) ).add ( L" ( " ).add ( arguments.text ( ) ).add ( L" )" );

	uint32_t thread_id = GetThreadId ( thread );
	uint64_t return_address = 0;

	AcquireSRWLockExclusive ( &lock );

	trace_functions [ static_cast < size_t > ( index ) ].calls++;

	if ( !item.result.empty ( ) && read_memory ( registers [ 4 ], &return_address, 8 ) && return_address ) {

		trace_pending& waiting = trace_waiting.emplace ( );

		waiting.thread = thread_id;
		waiting.return_address = return_address;
		waiting.stack = registers [ 4 ];
		waiting.function = index;
		waiting.prefix.set ( line.text ( ) );

		if ( trace_waiting.count ( ) > 256 )
			trace_waiting.remove_at ( 0 );

	} else {

		trace_event& event = trace_events.emplace ( );

		event.serial = ++trace_serial;
		event.thread = thread_id;
		event.function = index;
		event.line.set ( line.text ( ) );

		if ( trace_events.count ( ) > trace_event_limit )
			trace_events.remove_at ( 0 );

	}

	ReleaseSRWLockExclusive ( &lock );

	if ( return_address )
		arm_temporary ( return_address, purpose::TRACE_RETURN );

	return true;

}

bool debugger::trace_returned ( uint64_t at, void* thread ) {

	uint32_t thread_id = GetThreadId ( thread );
	uint64_t registers [ 18 ] = { };

	get_registers ( thread, registers );

	trace_pending waiting;
	trace_function item;
	bool found = false;

	AcquireSRWLockExclusive ( &lock );

	for ( int32_t i = 0; i < trace_waiting.count ( ) && !found; i++ ) {

		const trace_pending& entry = trace_waiting [ static_cast < size_t > ( i ) ];

		if ( entry.thread == thread_id && entry.return_address == at && registers [ 4 ] > entry.stack ) {

			waiting = entry;
			found = true;
			trace_waiting.remove_at ( static_cast < size_t > ( i ) );

		}

	}

	if ( found && waiting.function >= 0 && waiting.function < trace_functions.count ( ) )
		item = trace_functions [ static_cast < size_t > ( waiting.function ) ];

	ReleaseSRWLockExclusive ( &lock );

	if ( !found )
		return false;

	base::writer result;
	base::writer line;

	format_log ( item.result.get ( ), registers, register_set::X86, wide_target, memory_reader, nullptr, result );
	line.add ( waiting.prefix.get ( ) ).add ( L" = " ).add ( result.text ( ) );

	AcquireSRWLockExclusive ( &lock );

	trace_event& event = trace_events.emplace ( );

	event.serial = ++trace_serial;
	event.thread = thread_id;
	event.function = waiting.function;
	event.line.set ( line.text ( ) );

	if ( trace_events.count ( ) > trace_event_limit )
		trace_events.remove_at ( 0 );

	ReleaseSRWLockExclusive ( &lock );

	return true;

}

int32_t debugger::read_trace ( base::list < trace_event >& out, uint64_t after, base::list < int64_t >& counts ) {

	AcquireSRWLockShared ( &lock );
	out.clear ( );
	counts.clear ( );

	for ( const trace_event& item : trace_events ) {

		if ( item.serial > after )
			out.push ( item );

	}

	for ( const trace_function& item : trace_functions )
		counts.push ( item.calls );

	int32_t total = static_cast < int32_t > ( trace_serial );

	ReleaseSRWLockShared ( &lock );

	return total;

}

void debugger::clear_trace ( ) {

	AcquireSRWLockExclusive ( &lock );
	trace_events.clear ( );
	trace_waiting.clear ( );

	for ( trace_function& item : trace_functions )
		item.calls = 0;

	ReleaseSRWLockExclusive ( &lock );

}

#else

base::list < debugger::trace_function > debugger::trace_functions;

base::list < debugger::trace_event > debugger::trace_events;

base::list < debugger::trace_pending > debugger::trace_waiting;

uint64_t debugger::trace_serial = 0;

void debugger::set_trace_functions ( const trace_function* items, int32_t count ) {

}

void debugger::resolve_calls ( base::list < spec_address >& out ) {

}

bool debugger::trace_entered ( int32_t index, uint64_t at, void* thread ) {

	return false;

}

bool debugger::trace_returned ( uint64_t at, void* thread ) {

	return false;

}

int32_t debugger::read_trace ( base::list < trace_event >& out, uint64_t after, base::list < int64_t >& counts ) {

	out.clear ( );
	counts.clear ( );

	return 0;

}

void debugger::clear_trace ( ) {

}

#endif