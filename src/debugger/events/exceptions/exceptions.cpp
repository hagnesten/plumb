#include "debugger/events/exceptions/exceptions.h"
#include "debugger/core/log/log.h"
#include "debugger/core/state/state.h"
#include "debugger/events/stepping/stepping.h"
#include "debugger/target/memory/memory.h"
#include "debugger/traps/specs/specs.h"
#include "debugger/taps/writers/writers.h"
#include "debugger/taps/calls/calls.h"
#include "debugger/taps/invoke/invoke.h"
#include "debugger/events/faults/faults.h"
#include "debugger/events/trace/trace.h"
#include "debugger/wire/hooks/hooks.h"
#include <windows.h>

void debugger::exception_raised ( const DEBUG_EVENT& event, event_outcome& outcome ) {

	const EXCEPTION_RECORD& record = event.u.Exception.ExceptionRecord;
	uint64_t at = reinterpret_cast < uint64_t > ( record.ExceptionAddress );
	DWORD code = record.ExceptionCode;
	HANDLE thread = thread_handle ( event.dwThreadId );
	wchar_t note [ 200 ] = { };
	bool pause = false;

	bool trap_code = code == EXCEPTION_BREAKPOINT || code == 0x4000001F || code == EXCEPTION_SINGLE_STEP || code == 0x4000001E;

	bool in_call = !trap_code && event.dwThreadId == call_thread && call_running ( );

	if ( in_call && event.u.Exception.dwFirstChance != 0 ) {

		outcome.reply = DBG_EXCEPTION_NOT_HANDLED;

		return;

	}

	if ( in_call ) {

		int32_t write_at = 0;
		uint64_t address = code == EXCEPTION_ACCESS_VIOLATION && record.NumberParameters > 1 ? static_cast < uint64_t > ( record.ExceptionInformation [ 1 ] ) : 0;

		append_text ( note, write_at, L"The called function crashed with exception " );
		append_number ( note, write_at, code, true );
		append_text ( note, write_at, L" at " );
		append_number ( note, write_at, at, true );
		drop_call_return ( );
		finish_call ( false, code, at, address, note );
		log_text ( note );
		outcome.reply = DBG_CONTINUE;
		outcome.detach = wait_for_order ( thread, event.dwThreadId, note );

		return;

	}

	if ( ( code == EXCEPTION_BREAKPOINT || code == 0x4000001F ) && wire_hit ( at, thread, event.dwThreadId ) )
		pause = false;
	else if ( code == EXCEPTION_BREAKPOINT || code == 0x4000001F )
		pause = breakpoint_hit ( at, thread, note );
	else if ( code == EXCEPTION_SINGLE_STEP || code == 0x4000001E )
		pause = single_step ( thread, note );
	else {

		bool first_chance = event.u.Exception.dwFirstChance != 0;
		fault_mode mode = rule_for ( code );

		outcome.reply = mode == fault_mode::HANDLE ? DBG_CONTINUE : DBG_EXCEPTION_NOT_HANDLED;

		if ( mode == fault_mode::PASS || mode == fault_mode::HANDLE || ( mode == fault_mode::SECOND_CHANCE && first_chance ) ) {

			if ( mode != fault_mode::PASS ) {

				wchar_t line [ 200 ] = { };
				int32_t write_at = 0;

				append_text ( line, write_at, fault_label ( code ) );
				append_text ( line, write_at, mode == fault_mode::HANDLE ? L" handled by the debugger at " : L" passed to the program at " );
				append_number ( line, write_at, at, true );
				log_text ( line );

			}

			pause = false;

		} else
			pause = fault ( code, first_chance, note );

	}

	if ( pause )
		outcome.detach = wait_for_order ( thread, event.dwThreadId, note );

}

bool debugger::breakpoint_hit ( uint64_t at, HANDLE thread, wchar_t* note ) {

	int32_t hit = find_point ( at );
	int32_t covered = hit < 0 ? find_cover ( at ) : -1;

	if ( covered >= 0 && cover [ static_cast < size_t > ( covered ) ].armed ) {

		write_byte ( at, cover [ static_cast < size_t > ( covered ) ].original );
		record_cover ( cover [ static_cast < size_t > ( covered ) ] );
		adjust ( thread, true, at, false );

		return false;

	}

	if ( hit >= 0 && points [ static_cast < size_t > ( hit ) ].armed && !points [ static_cast < size_t > ( hit ) ].temporary && points [ static_cast < size_t > ( hit ) ].spec <= -2 ) {

		trace_entered ( -2 - points [ static_cast < size_t > ( hit ) ].spec, at, thread );
		disarm ( points [ static_cast < size_t > ( hit ) ] );
		adjust ( thread, true, at, true );
		reinsert = at;

		return false;

	}

	if ( hit >= 0 && points [ static_cast < size_t > ( hit ) ].armed && !points [ static_cast < size_t > ( hit ) ].temporary && points [ static_cast < size_t > ( hit ) ].spec >= 0 ) {

		if ( !spec_reached ( points [ static_cast < size_t > ( hit ) ].spec, at, thread, note ) ) {

			disarm ( points [ static_cast < size_t > ( hit ) ] );
			adjust ( thread, true, at, true );
			reinsert = at;

			return false;

		}

		adjust ( thread, true, at, false );
		disarm ( points [ static_cast < size_t > ( hit ) ] );
		reinsert = at;
		stepping_out = false;
		end_trace ( nullptr );

		return true;

	}

	if ( hit >= 0 && points [ static_cast < size_t > ( hit ) ].armed && !points [ static_cast < size_t > ( hit ) ].temporary && !condition_holds ( at, thread ) ) {

		disarm ( points [ static_cast < size_t > ( hit ) ] );
		adjust ( thread, true, at, true );
		reinsert = at;

		return false;

	}

	if ( hit >= 0 && points [ static_cast < size_t > ( hit ) ].armed )
		return point_reached ( hit, at, thread, note );

	if ( !entry_reached )
		return false;

	lstrcpyW ( note, attach_id && !attach_announced ? L"Attached" : L"Paused" );
	attach_announced = true;

	return true;

}

bool debugger::point_reached ( int32_t hit, uint64_t at, HANDLE thread, wchar_t* note ) {

	breakpoint& item = points [ static_cast < size_t > ( hit ) ];
	purpose use = item.use;

	adjust ( thread, true, at, false );

	if ( item.temporary )
		return temporary_reached ( hit, at, use, thread, note );

	disarm ( item );
	reinsert = at;
	stepping_out = false;
	lstrcpyW ( note, L"Breakpoint hit" );
	end_trace ( nullptr );

	return true;

}

bool debugger::temporary_reached ( int32_t hit, uint64_t at, purpose use, HANDLE thread, wchar_t* note ) {

	bool user_here = false;

	disarm ( points [ static_cast < size_t > ( hit ) ] );
	points.remove_at ( static_cast < size_t > ( hit ) );

	for ( breakpoint& other : points ) {

		if ( other.address != at )
			continue;

		user_here = user_here || !other.temporary;
		disarm ( other );

	}

	if ( user_here )
		reinsert = at;

	if ( use == purpose::CALL_RETURN && call_running ( ) ) {

		finish_call ( true, 0, 0, 0, L"The call returned" );
		lstrcpyW ( note, L"The call returned" );

		return true;

	}

	if ( use == purpose::TRACE_RETURN ) {

		trace_returned ( at, thread );

		return false;

	}

	if ( use == purpose::STEP_OUT && stepping_out ) {

		bool armed_call = false;

		if ( step_out_next ( thread, armed_call ) )
			return false;

		stepping_out = false;
		lstrcpyW ( note, L"Stopped stepping out" );

		return true;

	}

	if ( use == purpose::ENTRY && !entry_reached ) {

		entry_reached = true;
		lstrcpyW ( note, L"Stopped at the entry point" );

	} else if ( use == purpose::RUN_TO )
		lstrcpyW ( note, L"Reached the cursor" );
	else
		lstrcpyW ( note, L"Stepped over the call" );

	return true;

}

bool debugger::single_step ( HANDLE thread, wchar_t* note ) {

	wire_stepped ( thread );

	int32_t watched = hardware_hit ( thread );

	if ( reinsert ) {

		int32_t again = find_point ( reinsert );

		if ( again >= 0 )
			arm ( points [ static_cast < size_t > ( again ) ] );

		reinsert = 0;

	}

	if ( watched >= 0 && hardware [ watched ].tap ) {

		record_tap ( thread );
		debug_registers ( thread, true );

		watched = -1;

	}

	if ( watched >= 0 ) {

		end_trace ( nullptr );

		return watch_hit ( watched, thread, note );

	}

	if ( tracing )
		return trace_step ( thread, note );

	if ( stepping_out )
		return step_out_step ( thread, note );

	if ( !stepping )
		return false;

	stepping = false;
	lstrcpyW ( note, L"Stepped" );

	return true;

}

bool debugger::watch_hit ( int32_t watched, HANDLE thread, wchar_t* note ) {

	int32_t write_at = 0;

	debug_registers ( thread, true );
	stepping = false;
	stepping_out = false;
	resume_flag = hardware [ watched ].kind == watch_kind::EXECUTE;
	append_text ( note, write_at, L"Hardware breakpoint " );
	append_number ( note, write_at, static_cast < uint64_t > ( watched + 1 ), false );
	append_text ( note, write_at, L" (" );
	append_text ( note, write_at, watch_names [ static_cast < int32_t > ( hardware [ watched ].kind ) ] );
	append_text ( note, write_at, L")" );

	return true;

}

bool debugger::step_out_step ( HANDLE thread, wchar_t* note ) {

	bool armed_call = false;

	if ( out_ignore_step ) {

		out_ignore_step = false;

		return false;

	}

	if ( out_finishing ) {

		stepping_out = false;
		out_finishing = false;
		lstrcpyW ( note, L"Stepped out" );

		return true;

	}

	if ( step_out_next ( thread, armed_call ) )
		return false;

	stepping_out = false;
	lstrcpyW ( note, L"Stopped stepping out" );

	return true;

}

bool debugger::fault ( DWORD code, bool first_chance, wchar_t* note ) {

	lstrcpyW ( note, first_chance ? L"Exception 0x00000000, first chance" : L"Exception 0x00000000, second chance" );

	for ( int32_t i = 0; i < 8; i++ )
		note [ 12 + i ] = L"0123456789ABCDEF" [ ( code >> ( 28 - i * 4 ) ) & 15 ];

	stepping_out = false;
	log_text ( note );
	end_trace ( nullptr );

	return true;

}