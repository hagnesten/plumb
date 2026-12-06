#include "debugger/taps/invoke/invoke.h"

#if defined ( _WIN32 )

#include "debugger/core/state/state.h"
#include "debugger/events/publish/publish.h"
#include "debugger/target/memory/memory.h"
#include <windows.h>

static_assert ( sizeof ( CONTEXT ) <= debugger::call_context_room, "context room" );

debugger::call_request debugger::call_current;

debugger::call_report debugger::call_last;

uint64_t debugger::call_serial = 0;

volatile long debugger::call_cancel = 0;

base::list < uint64_t > debugger::call_allocations;

base::list < unsigned long > debugger::call_suspended;

uint64_t debugger::call_return = 0;

unsigned long debugger::call_thread = 0;

alignas ( 16 ) uint8_t debugger::call_saved [ call_context_room ];

bool debugger::request_call ( const call_request& request, base::text& why ) {

	if ( read ( ).state != status::PAUSED ) {

		why.set ( L"The program has to be paused to call a function." );

		return false;

	}

	if ( !request.function ) {

		why.set ( L"There is no function address to call." );

		return false;

	}

	AcquireSRWLockExclusive ( &lock );

	bool busy = call_last.state == call_state::PENDING || call_last.state == call_state::RUNNING;

	if ( !busy ) {

		call_current = request;
		call_last = call_report ( );
		call_last.state = call_state::PENDING;
		call_last.thread = request.thread;
		call_last.function = request.function;

	}

	ReleaseSRWLockExclusive ( &lock );

	if ( busy ) {

		why.set ( L"A call is still in progress." );

		return false;

	}

	send ( order::CALL );

	return true;

}

debugger::call_report debugger::read_call ( ) {

	AcquireSRWLockShared ( &lock );

	call_report value = call_last;

	ReleaseSRWLockShared ( &lock );

	return value;

}

void debugger::cancel_call ( ) {

	InterlockedExchange ( &call_cancel, 1 );

	if ( wake )
		SetEvent ( wake );

}

bool debugger::call_running ( ) {

	AcquireSRWLockShared ( &lock );

	bool value = call_last.state == call_state::RUNNING;

	ReleaseSRWLockShared ( &lock );

	return value;

}

bool debugger::call_cancel_pending ( ) {

	return InterlockedExchange ( &call_cancel, 0 ) != 0 && call_running ( );

}

bool debugger::begin_call ( void* event_thread, unsigned long event_id ) {

	call_request request;

	AcquireSRWLockShared ( &lock );

	bool pending_call = call_last.state == call_state::PENDING;

	if ( pending_call )
		request = call_current;

	ReleaseSRWLockShared ( &lock );

	if ( !pending_call )
		return false;

	unsigned long id = request.thread ? request.thread : event_id;
	HANDLE handle = request.thread ? thread_handle ( request.thread ) : event_thread;
	const wchar_t* refusal = nullptr;

	if ( wide_target == false )
		refusal = L"Calling functions needs a 64-bit program.";
	else if ( !handle )
		refusal = L"That thread does not exist.";

	CONTEXT context = { };

	context.ContextFlags = CONTEXT_ALL;

	if ( !refusal && !GetThreadContext ( handle, &context ) )
		refusal = L"The thread's registers could not be read.";

	if ( refusal ) {

		finish_call ( false, 0, 0, 0, refusal );

		AcquireSRWLockExclusive ( &lock );
		call_last.state = call_state::REFUSED;
		ReleaseSRWLockExclusive ( &lock );

		return false;

	}

	CONTEXT& saved = *reinterpret_cast < CONTEXT* > ( call_saved );

	saved = context;
	call_thread = id;
	call_allocations.clear ( );

	uint64_t values [ call_argument_limit ] = { };
	int32_t count = request.count < call_argument_limit ? request.count : call_argument_limit;

	for ( int32_t i = 0; i < count; i++ ) {

		const call_argument& item = request.arguments [ i ];

		values [ i ] = item.bits;

		if ( item.kind != argument_kind::ANSI && item.kind != argument_kind::WIDE )
			continue;

		bool wide = item.kind == argument_kind::WIDE;
		int32_t length = item.text.size ( );
		size_t bytes = static_cast < size_t > ( length + 1 ) * ( wide ? 2 : 1 );
		uint8_t* buffer = static_cast < uint8_t* > ( VirtualAllocEx ( process, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE ) );

		if ( !buffer )
			continue;

		for ( int32_t k = 0; k <= length; k++ ) {

			wchar_t c = item.text.get ( ) [ k ];

			if ( wide )
				WriteProcessMemory ( process, buffer + k * 2, &c, 2, nullptr );
			else {

				char narrow = static_cast < char > ( c );

				WriteProcessMemory ( process, buffer + k, &narrow, 1, nullptr );

			}

		}

		values [ i ] = reinterpret_cast < uint64_t > ( buffer );
		call_allocations.push ( values [ i ] );

	}

	int32_t stack_count = count > 4 ? count - 4 : 0;
	uint64_t area = ( 32 + static_cast < uint64_t > ( stack_count ) * 8 + 15 ) & ~15ull;
	uint64_t top = ( ( context.Rsp - 0x800 ) & ~15ull ) - area;

	for ( int32_t i = 4; i < count; i++ )
		write_memory ( top + 32 + static_cast < uint64_t > ( i - 4 ) * 8, &values [ i ], 8 );

	call_return = entry && image_base ? image_base + entry : context.Rip;

	uint64_t ret = call_return;

	write_memory ( top - 8, &ret, 8 );

	uint64_t* integers [ 4 ] = { &context.Rcx, &context.Rdx, &context.R8, &context.R9 };

	for ( int32_t i = 0; i < count && i < 4; i++ ) {

		*integers [ i ] = values [ i ];

		if ( request.arguments [ i ].kind == argument_kind::DOUBLE || request.arguments [ i ].kind == argument_kind::SINGLE ) {

			context.FltSave.XmmRegisters [ i ].Low = values [ i ];
			context.FltSave.XmmRegisters [ i ].High = 0;

		}

	}

	context.Rsp = top - 8;
	context.Rip = request.function;
	context.Rax = 0;
	context.EFlags &= ~0x500ul;

	arm_temporary ( call_return, purpose::CALL_RETURN );

	call_suspended.clear ( );

	for ( const thread_entry& item : threads ) {

		if ( item.id != id && item.handle && SuspendThread ( static_cast < HANDLE > ( item.handle ) ) != static_cast < DWORD > ( -1 ) )
			call_suspended.push ( item.id );

	}

	if ( !SetThreadContext ( handle, &context ) ) {

		drop_call_return ( );
		finish_call ( false, 0, 0, 0, L"The thread's registers could not be set." );

		AcquireSRWLockExclusive ( &lock );
		call_last.state = call_state::REFUSED;
		ReleaseSRWLockExclusive ( &lock );

		return false;

	}

	AcquireSRWLockExclusive ( &lock );
	call_last.state = call_state::RUNNING;
	call_last.thread = id;
	ReleaseSRWLockExclusive ( &lock );

	publish ( status::RUNNING, nullptr, 0, L"Calling the function" );

	return true;

}

void debugger::drop_call_return ( ) {

	for ( int32_t i = 0; i < points.count ( ); i++ ) {

		if ( points [ static_cast < size_t > ( i ) ].use == purpose::CALL_RETURN ) {

			disarm ( points [ static_cast < size_t > ( i ) ] );
			points.remove_at ( static_cast < size_t > ( i ) );

			return;

		}

	}

}

void debugger::finish_call ( bool returned, unsigned long code, uint64_t at, uint64_t address, const wchar_t* note ) {

	uint64_t rax = 0;
	uint64_t xmm0 = 0;
	bool restore = call_last.state == call_state::RUNNING;
	HANDLE handle = restore ? thread_handle ( call_thread ) : nullptr;

	if ( handle && returned ) {

		CONTEXT now = { };

		now.ContextFlags = CONTEXT_ALL;

		if ( GetThreadContext ( handle, &now ) ) {

			rax = now.Rax;
			xmm0 = now.FltSave.XmmRegisters [ 0 ].Low;

		}

	}

	if ( handle )
		SetThreadContext ( handle, reinterpret_cast < CONTEXT* > ( call_saved ) );

	for ( unsigned long id : call_suspended ) {

		HANDLE other = thread_handle ( id );

		if ( other )
			ResumeThread ( other );

	}

	call_suspended.clear ( );

	for ( uint64_t item : call_allocations )
		VirtualFreeEx ( process, reinterpret_cast < void* > ( item ), 0, MEM_RELEASE );

	call_allocations.clear ( );

	AcquireSRWLockExclusive ( &lock );

	call_serial++;
	call_last.serial = call_serial;
	call_last.rax = rax;
	call_last.xmm0 = xmm0;
	call_last.code = code;
	call_last.fault_at = at;
	call_last.fault_address = address;
	call_last.note.set ( note );

	if ( restore )
		call_last.state = returned ? call_state::RETURNED : ( code ? call_state::CRASHED : call_state::CANCELLED );

	ReleaseSRWLockExclusive ( &lock );

}

#else

debugger::call_request debugger::call_current;

debugger::call_report debugger::call_last;

uint64_t debugger::call_serial = 0;

volatile long debugger::call_cancel = 0;

base::list < uint64_t > debugger::call_allocations;

base::list < unsigned long > debugger::call_suspended;

uint64_t debugger::call_return = 0;

unsigned long debugger::call_thread = 0;

alignas ( 16 ) uint8_t debugger::call_saved [ call_context_room ];

bool debugger::request_call ( const call_request& request, base::text& why ) {

	why.set ( L"Calling functions is only available on Windows." );

	return false;

}

debugger::call_report debugger::read_call ( ) {

	return call_report ( );

}

void debugger::cancel_call ( ) {

}

bool debugger::call_running ( ) {

	return false;

}

#endif