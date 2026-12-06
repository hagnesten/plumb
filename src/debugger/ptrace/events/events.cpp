#include "debugger/ptrace/events/events.h"

#if defined ( __linux__ )

#include "debugger/ptrace/calls/calls.h"
#include "debugger/ptrace/state/state.h"
#include "debugger/ptrace/traps/traps.h"
#include "debugger/ptrace/signals/signals.h"
#include "debugger/ptrace/tracing/tracing.h"
#include "debugger/ptrace/wire/wire.h"
#include "debugger/wire/queue/queue.h"
#include "debugger/target/memory/memory.h"
#include "x86/decoder/decoder.h"
#include "platform/clock/clock.h"
#include "platform/files/files.h"
#include "platform/process/process.h"
#include "platform/syscalls/syscalls.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"
#include "base/writer/writer.h"

void debugger::trace::signal_note ( int32_t number, wchar_t* out ) {

	base::writer line;

	line.add ( L"Program received " ).add ( debugger::trace::signal_name ( number ) );
	base::copy_text ( line.text ( ), out, 200 );

}

uint64_t debugger::trace::pc_of ( int32_t id ) {

	debugger::trace::user_registers registers;

	return debugger::trace::read_registers ( id, registers ) ? debugger::trace::program_counter ( registers ) : 0;

}

void debugger::trace::set_pc ( int32_t id, uint64_t value ) {

	debugger::trace::user_registers registers;

	if ( !debugger::trace::read_registers ( id, registers ) )
		return;

	debugger::trace::set_program_counter ( registers, value );
	debugger::trace::write_registers ( id, registers );

}

int32_t debugger::trace::take_order ( ) {

	return __atomic_exchange_n ( &debugger::trace::bridge.pending, 0, __ATOMIC_ACQ_REL );

}

int32_t debugger::trace::peek_order ( ) {

	return __atomic_load_n ( &debugger::trace::bridge.pending, __ATOMIC_ACQUIRE );

}

void debugger::trace::note_child ( int32_t id, bool shared_memory ) {

	debugger::trace::fork_child* child = debugger::trace::find_child ( id );

	if ( !child ) {

		child = &debugger::trace::inferior.children.emplace ( );
		child->id = id;

	}

	child->known = true;
	child->shared_memory = shared_memory;

	if ( !child->stopped )
		return;

	if ( !shared_memory )
		debugger::trace::strip_traps ( id );

	debugger::trace::request ( debugger::trace::DETACH, id, 0, 0 );
	debugger::trace::remove_child ( id );

}

void debugger::trace::child_stopped ( int32_t id ) {

	debugger::trace::fork_child* child = debugger::trace::find_child ( id );

	if ( !child ) {

		child = &debugger::trace::inferior.children.emplace ( );
		child->id = id;

	}

	child->stopped = true;

	if ( child->known )
		note_child ( id, child->shared_memory );

}

void debugger::trace::thread_gone ( int32_t id, int32_t status ) {

	if ( id != debugger::trace::inferior.process ) {

		debugger::trace::remove_thread ( id );
		debugger::trace::remove_child ( id );

		return;

	}

	base::writer line;

	if ( debugger::trace::exited ( status ) )
		line.add ( L"Process exited with code " ).number ( debugger::trace::exit_code ( status ) );
	else if ( debugger::trace::inferior.killing && debugger::trace::kill_signal ( status ) == debugger::trace::SIGNAL_KILL )
		line.add ( L"Process stopped" );
	else
		line.add ( L"Process was killed by " ).add ( debugger::trace::signal_name ( debugger::trace::kill_signal ( status ) ) );

	debugger::trace::finish ( line.text ( ) );

}

void debugger::trace::event_stop ( int32_t id, int32_t event ) {

	uint64_t other = 0;

	if ( event != debugger::trace::EVENT_CLONE && event != debugger::trace::EVENT_FORK && event != debugger::trace::EVENT_VFORK )
		return;

	if ( platform::kernel::failed ( debugger::trace::request ( debugger::trace::GET_EVENT, id, 0, reinterpret_cast < uint64_t > ( &other ) ) ) || !other )
		return;

	int32_t created = static_cast < int32_t > ( other );

	if ( event == debugger::trace::EVENT_CLONE ) {

		if ( debugger::trace::find_thread ( created ) )
			return;

		debugger::trace::thread_state& item = debugger::trace::add_thread ( created, false );

		item.expected_stops = 1;
		item.fresh = true;

		return;

	}

	note_child ( created, event == debugger::trace::EVENT_VFORK );

}

void debugger::trace::rewind_trap ( int32_t id ) {

	uint64_t pc = pc_of ( id );

	if ( pc && debugger::trace::armed_at ( pc - 1 ) )
		set_pc ( id, pc - 1 );

	debugger::trace::hardware_hit ( id );

}

bool debugger::trace::decode_here ( int32_t id, uint64_t& pc, x86::instruction& out ) {

	uint8_t bytes [ 16 ] = { };

	pc = pc_of ( id );

	return pc && debugger::peek ( pc, bytes, 16 ) && x86::decode ( bytes, 16, pc, debugger::trace::inferior.wide, out );

}

int32_t debugger::trace::focus_thread ( ) {

	if ( debugger::trace::find_thread ( debugger::trace::inferior.focus ) )
		return debugger::trace::inferior.focus;

	if ( debugger::trace::find_thread ( debugger::trace::inferior.process ) )
		return debugger::trace::inferior.process;

	return debugger::trace::inferior.threads.empty ( ) ? 0 : debugger::trace::inferior.threads [ 0 ].id;

}

void debugger::trace::finish_step ( int32_t id, debugger::trace::step_result result, const wchar_t* note ) {

	if ( !debugger::trace::inferior.alive )
		return;

	if ( !debugger::trace::find_thread ( id ) ) {

		debugger::trace::pause_at ( focus_thread ( ), L"The stepped thread exited" );

		return;

	}

	if ( result == debugger::trace::step_result::FAULTED ) {

		wchar_t text [ 200 ];
		debugger::trace::thread_state* item = debugger::trace::find_thread ( id );

		signal_note ( item ? item->pending_signal : 0, text );
		debugger::trace::pause_at ( id, text );

		return;

	}

	int32_t watched = debugger::trace::hardware_hit ( id );

	if ( watched >= 0 ) {

		base::writer line;

		line.add ( L"Hardware breakpoint " ).number ( watched + 1 ).add ( L" (" ).add ( debugger::watch_names [ static_cast < int32_t > ( debugger::trace::inferior.hardware [ watched ].kind ) ] ).add ( L")" );
		debugger::trace::pause_at ( id, line.text ( ) );

		return;

	}

	debugger::trace::pause_at ( id, result == debugger::trace::step_result::INTERRUPTED ? L"Paused" : note );

}

bool debugger::trace::landed_on_point ( int32_t id ) {

	uint64_t pc = pc_of ( id );
	int32_t hit = debugger::find_point ( pc );

	if ( hit < 0 || !debugger::trace::inferior.points [ static_cast < size_t > ( hit ) ].armed )
		return false;

	debugger::breakpoint& item = debugger::trace::inferior.points [ static_cast < size_t > ( hit ) ];

	if ( !item.temporary ) {

		debugger::trace::pause_at ( id, L"Breakpoint hit" );

		return true;

	}

	if ( item.use == debugger::purpose::STEP_OUT )
		return false;

	debugger::trace::pause_at ( id, item.use == debugger::purpose::RUN_TO ? L"Reached the cursor" : L"Stepped over the call" );

	return true;

}

void debugger::trace::continue_like ( int32_t id ) {

	uint64_t pc = pc_of ( id );

	if ( pc && ( debugger::trace::armed_at ( pc ) || debugger::trace::executes_hardware_at ( pc ) ) ) {

		debugger::trace::step_result result = debugger::trace::step_once ( id );

		if ( !debugger::trace::inferior.alive )
			return;

		if ( result != debugger::trace::step_result::STEPPED ) {

			finish_step ( id, result, L"Paused" );

			return;

		}

		if ( landed_on_point ( id ) )
			return;

	}

	debugger::trace::resume_all ( );

}

void debugger::trace::continue_step_out ( int32_t id ) {

	for ( int64_t count = 0; count < 2000000; count++ ) {

		if ( !debugger::trace::inferior.alive )
			return;

		if ( ( count & 511 ) == 0 && ( peek_order ( ) == static_cast < int32_t > ( debugger::order::PAUSE ) || peek_order ( ) == static_cast < int32_t > ( debugger::order::STOP ) ) )
			break;

		uint64_t pc = 0;
		x86::instruction ins;

		if ( !decode_here ( id, pc, ins ) )
			break;

		if ( ins.control == x86::flow::CALL ) {

			debugger::arm_temporary ( pc + ins.length, debugger::purpose::STEP_OUT );
			continue_like ( id );

			return;

		}

		debugger::trace::step_result result = debugger::trace::step_once ( id );

		if ( ins.control == x86::flow::RETURN || result != debugger::trace::step_result::STEPPED ) {

			debugger::trace::inferior.stepping_out = false;
			finish_step ( id, result, ins.control == x86::flow::RETURN ? L"Stepped out" : L"Stopped stepping out" );

			return;

		}

	}

	debugger::trace::inferior.stepping_out = false;

	if ( debugger::trace::inferior.alive )
		debugger::trace::pause_at ( id, L"Stopped stepping out" );

}

void debugger::trace::on_trap ( int32_t id ) {

	uint64_t pc = pc_of ( id );
	int32_t watched = debugger::trace::hardware_hit ( id );

	if ( watched >= 0 ) {

		base::writer line;

		line.add ( L"Hardware breakpoint " ).number ( watched + 1 ).add ( L" (" ).add ( debugger::watch_names [ static_cast < int32_t > ( debugger::trace::inferior.hardware [ watched ].kind ) ] ).add ( L")" );
		debugger::trace::inferior.stepping_out = false;
		debugger::trace::pause_at ( id, line.text ( ) );

		return;

	}

	if ( debugger::trace::tls_trap ( id ) )
		return;

	uint64_t at = pc - 1;
	int32_t covered = debugger::find_cover ( at );

	if ( covered >= 0 && debugger::trace::inferior.cover [ static_cast < size_t > ( covered ) ].armed ) {

		debugger::record_cover ( debugger::trace::inferior.cover [ static_cast < size_t > ( covered ) ] );
		set_pc ( id, at );
		debugger::trace::continue_thread ( id );

		return;

	}

	int32_t hit = debugger::find_point ( at );

	if ( hit >= 0 && debugger::trace::inferior.points [ static_cast < size_t > ( hit ) ].armed ) {

		set_pc ( id, at );

		debugger::breakpoint& item = debugger::trace::inferior.points [ static_cast < size_t > ( hit ) ];

		if ( !item.temporary ) {

			if ( !debugger::trace::condition_passes ( at, id ) ) {

				debugger::trace::stop_all ( );

				if ( !debugger::trace::inferior.alive )
					return;

				debugger::trace::step_result result = debugger::trace::step_once ( id );

				if ( !debugger::trace::inferior.alive )
					return;

				if ( result != debugger::trace::step_result::STEPPED ) {

					finish_step ( id, result, L"Paused" );

					return;

				}

				debugger::trace::resume_all ( );

				return;

			}

			debugger::trace::inferior.stepping_out = false;
			debugger::trace::pause_at ( id, L"Breakpoint hit" );

			return;

		}

		debugger::purpose use = item.use;

		debugger::disarm ( item );
		debugger::trace::bridge.guard.enter ( );
		debugger::trace::inferior.points.remove_at ( static_cast < size_t > ( hit ) );
		debugger::trace::bridge.guard.leave ( );
		debugger::trace::rearm_at ( at );

		if ( use == debugger::purpose::STEP_OUT && debugger::trace::inferior.stepping_out ) {

			debugger::trace::stop_all ( );
			debugger::trace::remove_temporaries ( );

			if ( debugger::trace::inferior.alive )
				continue_step_out ( id );

			return;

		}

		if ( use == debugger::purpose::ENTRY && !debugger::trace::inferior.entry_reached ) {

			debugger::trace::inferior.entry_reached = true;
			debugger::trace::pause_at ( id, L"Stopped at the entry point" );

		} else if ( use == debugger::purpose::RUN_TO )
			debugger::trace::pause_at ( id, L"Reached the cursor" );
		else
			debugger::trace::pause_at ( id, L"Stepped over the call" );

		return;

	}

	if ( !debugger::trace::inferior.entry_reached ) {

		debugger::trace::continue_thread ( id );

		return;

	}

	debugger::trace::inferior.stepping_out = false;
	debugger::trace::pause_at ( id, L"Paused" );

}

void debugger::trace::split_arguments ( const char* text, base::list < char >& storage, base::list < int32_t >& starts ) {

	const char* at = text;

	while ( *at ) {

		while ( *at == ' ' || *at == '\t' )
			at++;

		if ( !*at )
			break;

		starts.push ( storage.count ( ) );

		bool quoted = false;

		while ( *at && ( quoted || ( *at != ' ' && *at != '\t' ) ) ) {

			if ( *at == '"' )
				quoted = !quoted;
			else if ( *at == '\\' && at [ 1 ] == '"' )
				storage.push ( *++at );
			else
				storage.push ( *at );

			at++;

		}

		storage.push ( 0 );

	}

}

bool debugger::trace::begin_launch ( ) {

	base::list < char > path;
	base::list < char > tail;
	base::list < char > storage;
	base::list < int32_t > starts;
	base::list < char* > arguments;
	char folder [ 1800 ] = { };

	path.resize ( 1800 );
	tail.resize ( 3000 );
	base::utf8_from_wide ( debugger::trace::inferior.path, -1, path.data ( ), path.count ( ) );
	base::utf8_from_wide ( debugger::trace::inferior.arguments, -1, tail.data ( ), tail.count ( ) );

	int32_t slash = 0;

	for ( int32_t i = 0; path [ i ] && i < 1799; i++ ) {

		folder [ i ] = path [ i ];

		if ( path [ i ] == '/' )
			slash = i;

	}

	folder [ slash ] = 0;

	for ( const char* p = path.data ( ); *p; p++ )
		storage.push ( *p );

	storage.push ( 0 );
	starts.push ( 0 );
	split_arguments ( tail.data ( ), storage, starts );

	for ( int32_t start : starts )
		arguments.push ( storage.data ( ) + start );

	arguments.push ( nullptr );

	int32_t id = debugger::trace::spawn ( path.data ( ), arguments.data ( ), platform::environment_block ( ), slash ? folder : nullptr );

	if ( id <= 0 ) {

		debugger::trace::publish ( debugger::status::FAILED, 0, L"Couldn't start the process" );

		return false;

	}

	debugger::trace::wait_result first = debugger::trace::wait_for ( id, true );

	if ( first.id != id || !debugger::trace::stopped ( first.status ) ) {

		base::writer line;

		line.add ( L"Couldn't start the process" );

		if ( first.id == id && debugger::trace::exited ( first.status ) && debugger::trace::exit_code ( first.status ) == 127 )
			line.add ( L" (it isn't an executable this system can run)" );

		debugger::trace::publish ( debugger::status::FAILED, 0, line.text ( ) );

		return false;

	}

	debugger::trace::inferior.process = id;
	debugger::trace::inferior.alive = true;
	debugger::trace::add_thread ( id, true );
	debugger::trace::request ( debugger::trace::SET_OPTIONS, id, 0, debugger::trace::OPTION_SYSCALL_GOOD | debugger::trace::OPTION_CLONE | debugger::trace::OPTION_FORK | debugger::trace::OPTION_VFORK | debugger::trace::OPTION_EXIT_KILL );
	debugger::trace::bridge.memory = debugger::trace::open_memory ( id );
	debugger::trace::refresh_modules ( );
	debugger::trace::inferior.image_base = debugger::trace::runtime_base ( );
	debugger::trace::inferior.entry_reached = !debugger::trace::inferior.entry || !debugger::trace::inferior.image_base;

	if ( !debugger::trace::inferior.entry_reached )
		debugger::arm_temporary ( debugger::trace::inferior.image_base + debugger::trace::inferior.entry, debugger::purpose::ENTRY );

	debugger::trace::sync_traps ( );
	debugger::sync_hardware ( );
	debugger::trace::publish ( debugger::status::RUNNING, 0, L"Process started" );
	debugger::trace::continue_thread ( id );

	return true;

}

int32_t debugger::trace::attach_threads ( ) {

	base::writer folder;
	base::list < platform::folder_entry > entries;
	int32_t added = 0;

	folder.add ( L"/proc/" ).number ( debugger::trace::inferior.process ).add ( L"/task" );

	if ( !platform::list_folder ( folder.text ( ), entries ) )
		return -1;

	for ( const platform::folder_entry& entry : entries ) {

		int32_t id = 0;

		for ( const wchar_t* p = entry.name.get ( ); *p >= L'0' && *p <= L'9'; p++ )
			id = id * 10 + static_cast < int32_t > ( *p - L'0' );

		if ( !id || debugger::trace::find_thread ( id ) )
			continue;

		if ( platform::kernel::failed ( debugger::trace::request ( debugger::trace::ATTACH, id, 0, 0 ) ) )
			continue;

		debugger::trace::thread_state& item = debugger::trace::add_thread ( id, false );

		item.expected_stops = 1;
		item.stop_sent = true;
		added++;

	}

	return added;

}

bool debugger::trace::begin_attach ( ) {

	debugger::trace::inferior.process = debugger::trace::inferior.attach_id;

	long first = debugger::trace::request ( debugger::trace::ATTACH, debugger::trace::inferior.process, 0, 0 );

	if ( platform::kernel::failed ( first ) ) {

		base::writer line;

		line.add ( L"Couldn't attach to process " ).number ( debugger::trace::inferior.process );

		if ( first == -1 || first == -13 )
			line.add ( L" (permission denied; run Plumb as root or set kernel.yama.ptrace_scope to 0)" );
		else if ( first == -3 )
			line.add ( L" (no such process)" );

		debugger::trace::publish ( debugger::status::FAILED, 0, line.text ( ) );
		debugger::trace::inferior.process = 0;

		return false;

	}

	debugger::trace::thread_state& main = debugger::trace::add_thread ( debugger::trace::inferior.process, false );

	main.expected_stops = 1;
	main.stop_sent = true;
	debugger::trace::inferior.alive = true;

	for ( int32_t round = 0; round < 16 && attach_threads ( ) > 0; round++ ) {

	}

	debugger::trace::stop_all ( );

	if ( !debugger::trace::inferior.alive )
		return false;

	for ( const debugger::trace::thread_state& item : debugger::trace::inferior.threads )
		debugger::trace::request ( debugger::trace::SET_OPTIONS, item.id, 0, debugger::trace::OPTION_SYSCALL_GOOD | debugger::trace::OPTION_CLONE | debugger::trace::OPTION_FORK | debugger::trace::OPTION_VFORK );

	debugger::trace::bridge.memory = debugger::trace::open_memory ( debugger::trace::inferior.process );
	debugger::trace::refresh_modules ( );
	debugger::trace::inferior.image_base = debugger::trace::runtime_base ( );
	debugger::trace::inferior.entry_reached = true;
	debugger::trace::sync_traps ( );
	debugger::sync_hardware ( );
	debugger::trace::pause_at ( debugger::trace::inferior.process, L"Attached" );

	return true;

}

void debugger::trace::continue_thread ( int32_t id ) {

	thread_state* item = find_thread ( id );

	if ( !item )
		return;

	request ( wire_capturing ( ) ? SYSCALL : CONTINUE, id, 0, static_cast < uint64_t > ( deliverable ( item->pending_signal ) ) );
	item->pending_signal = 0;
	item->stopped = false;

}

void debugger::trace::on_stop ( int32_t id, int32_t status, bool hold ) {

	if ( !stopped ( status ) ) {

		thread_gone ( id, status );

		return;

	}

	int32_t number = stop_signal ( status );
	int32_t event = stop_event ( status );
	thread_state* item = find_thread ( id );

	if ( !item ) {

		if ( find_child ( id ) || !thread_of ( inferior.process, id ) ) {

			child_stopped ( id );

			return;

		}

		thread_state& added = add_thread ( id, true );

		added.fresh = false;
		apply_hardware ( id, true );

		if ( !hold && !inferior.paused )
			continue_thread ( id );

		return;

	}

	item->stopped = true;

	if ( item->fresh ) {

		item->fresh = false;
		apply_hardware ( id, true );

	}

	if ( event ) {

		event_stop ( id, event );

		if ( !hold && !inferior.paused )
			continue_thread ( id );

		return;

	}

	if ( number == SIGNAL_SYSCALL ) {

		syscall_stop ( id );

		if ( !hold && !inferior.paused )
			continue_thread ( id );

		return;

	}

	if ( number == SIGNAL_STOP && item->expected_stops > 0 ) {

		item->expected_stops--;

		if ( !hold && !inferior.paused )
			continue_thread ( id );

		return;

	}

	if ( hold || inferior.paused ) {

		if ( number == SIGNAL_TRAP )
			rewind_trap ( id );
		else if ( number != SIGNAL_STOP )
			item->pending_signal = number;

		return;

	}

	if ( number == SIGNAL_TRAP ) {

		on_trap ( id );

		return;

	}

	if ( number == SIGNAL_STOP ) {

		continue_thread ( id );

		return;

	}

	signal_action action = action_for ( number );

	if ( action == signal_action::BREAK ) {

		wchar_t note [ 200 ];

		item->pending_signal = number;
		inferior.stepping_out = false;
		signal_note ( number, note );
		log_line ( note );
		pause_at ( id, note );

		return;

	}

	if ( action == signal_action::SWALLOW ) {

		base::writer line;

		line.add ( L"Handled " ).add ( signal_name ( number ) ).add ( L" without passing it to the program" );
		log_line ( line.text ( ) );

	}

	item->pending_signal = action == signal_action::SWALLOW ? 0 : number;
	continue_thread ( id );

}

void debugger::trace::stop_all ( ) {

	while ( inferior.alive ) {

		bool waiting = false;

		for ( int32_t i = 0; i < inferior.threads.count ( ); i++ ) {

			thread_state& item = inferior.threads [ static_cast < size_t > ( i ) ];

			if ( item.stopped )
				continue;

			if ( !item.stop_sent ) {

				item.stop_sent = true;
				item.expected_stops++;
				signal_thread ( inferior.process, item.id, SIGNAL_STOP );

			}

			waiting = true;

		}

		if ( !waiting )
			break;

		wait_result got = wait_for ( -1, true );

		if ( got.id <= 0 ) {

			finish ( L"The process is gone" );

			break;

		}

		on_stop ( got.id, got.status, true );

	}

	for ( thread_state& item : inferior.threads )
		item.stop_sent = false;

}

void debugger::trace::resume_all ( ) {

	inferior.paused = false;
	publish ( status::RUNNING, 0, L"Running" );

	for ( int32_t i = 0; i < inferior.threads.count ( ); i++ ) {

		if ( inferior.threads [ static_cast < size_t > ( i ) ].stopped )
			continue_thread ( inferior.threads [ static_cast < size_t > ( i ) ].id );

	}

}

debugger::trace::step_result debugger::trace::step_once ( int32_t id ) {

	thread_state* item = find_thread ( id );

	if ( !item )
		return step_result::GONE;

	uint64_t pc = pc_of ( id );
	bool had_point = false;
	int32_t covered = find_cover ( pc );

	if ( covered >= 0 && inferior.cover [ static_cast < size_t > ( covered ) ].armed )
		record_cover ( inferior.cover [ static_cast < size_t > ( covered ) ] );

	if ( armed_at ( pc ) ) {

		had_point = true;
		disarm_at ( pc );

	}

	bool watching = executes_hardware_at ( pc );

	if ( watching )
		apply_hardware ( id, false );

	step_result result = step_result::STEPPED;
	bool interrupt_sent = false;
	bool shown_running = false;
	uint64_t began = platform::counter ( );

	request ( SINGLE_STEP, id, 0, static_cast < uint64_t > ( deliverable ( item->pending_signal ) ) );
	item->pending_signal = 0;
	item->stopped = false;

	while ( true ) {

		wait_result got = wait_for ( id, false );

		if ( got.id == 0 ) {

			int32_t wanted = peek_order ( );

			if ( !interrupt_sent && ( wanted == static_cast < int32_t > ( order::PAUSE ) || wanted == static_cast < int32_t > ( order::STOP ) ) ) {

				interrupt_sent = true;
				item = find_thread ( id );

				if ( item )
					item->expected_stops++;

				signal_thread ( inferior.process, id, SIGNAL_STOP );

			}

			if ( !shown_running && platform::counter ( ) - began > platform::counter_rate ( ) / 20 ) {

				shown_running = true;
				publish ( status::RUNNING, 0, L"Running" );

			}

			platform::sleep ( 1 );

			continue;

		}

		if ( got.id < 0 || !stopped ( got.status ) ) {

			if ( got.id > 0 )
				thread_gone ( got.id, got.status );
			else
				finish ( L"The process is gone" );

			result = step_result::GONE;

			break;

		}

		item = find_thread ( id );

		if ( !item ) {

			result = step_result::GONE;

			break;

		}

		item->stopped = true;

		int32_t number = stop_signal ( got.status );
		int32_t event = stop_event ( got.status );

		if ( event ) {

			event_stop ( id, event );
			request ( SINGLE_STEP, id, 0, 0 );
			item->stopped = false;

			continue;

		}

		if ( number == SIGNAL_TRAP )
			break;

		if ( number == SIGNAL_STOP && item->expected_stops > 0 ) {

			item->expected_stops--;

			if ( interrupt_sent ) {

				result = step_result::INTERRUPTED;

				break;

			}

			request ( SINGLE_STEP, id, 0, 0 );
			item->stopped = false;

			continue;

		}

		if ( number != SIGNAL_STOP && action_for ( number ) == signal_action::BREAK ) {

			item->pending_signal = number;
			result = step_result::FAULTED;

			break;

		}

		request ( SINGLE_STEP, id, 0, static_cast < uint64_t > ( deliverable ( number ) ) );
		item->stopped = false;

	}

	if ( inferior.alive ) {

		if ( had_point )
			rearm_at ( pc );

		if ( watching && find_thread ( id ) )
			apply_hardware ( id, true );

	}

	return result;

}

void debugger::trace::pause_at ( int32_t id, const wchar_t* note ) {

	stop_all ( );

	if ( !inferior.alive )
		return;

	remove_temporaries ( );

	if ( !find_thread ( id ) )
		id = focus_thread ( );

	inferior.paused = true;
	inferior.focus = id;
	refresh_modules ( );
	publish ( status::PAUSED, id, note );

}

void debugger::trace::obey ( order value ) {

	int32_t id = focus_thread ( );

	if ( !id )
		return;

	if ( value == order::CONTINUE ) {

		continue_like ( id );

		return;

	}

	if ( value == order::RUN_TO ) {

		if ( bridge.run_target )
			arm_temporary ( bridge.run_target, purpose::RUN_TO );

		continue_like ( id );

		return;

	}

	if ( value == order::TRACE ) {

		run_trace ( id );

		return;

	}

	if ( value == order::STEP_OUT ) {

		inferior.stepping_out = true;
		continue_step_out ( id );

		return;

	}

	if ( value == order::STEP_OVER ) {

		uint64_t pc = 0;
		x86::instruction ins;

		if ( decode_here ( id, pc, ins ) && ins.control == x86::flow::CALL ) {

			arm_temporary ( pc + ins.length, purpose::STEP_OVER );
			continue_like ( id );

			return;

		}

	}

	if ( value == order::STEP_INTO || value == order::STEP_OVER )
		finish_step ( id, step_once ( id ), L"Stepped" );

}

void debugger::trace::kill_target ( ) {

	inferior.killing = true;
	signal_process ( inferior.process, SIGNAL_KILL );

	for ( int32_t rounds = 0; inferior.alive && rounds < 100000; rounds++ ) {

		wait_result got = wait_for ( -1, true );

		if ( got.id <= 0 ) {

			finish ( L"Process stopped" );

			break;

		}

		if ( !stopped ( got.status ) )
			thread_gone ( got.id, got.status );

	}

}

void debugger::trace::detach_target ( ) {

	stop_all ( );

	if ( !inferior.alive )
		return;

	release_traps ( );

	bool continue_after = false;

	for ( const thread_state& item : inferior.threads ) {

		apply_hardware ( item.id, false );
		request ( DETACH, item.id, 0, static_cast < uint64_t > ( item.pending_signal ) );
		continue_after = continue_after || item.expected_stops > 0;

	}

	for ( const fork_child& item : inferior.children )
		request ( DETACH, item.id, 0, 0 );

	if ( continue_after )
		signal_process ( inferior.process, SIGNAL_CONTINUE );

	finish ( L"Detached from the process" );

}

uint32_t debugger::trace::worker_main ( void* ) {

	bool started = inferior.attach_id ? begin_attach ( ) : begin_launch ( );

	if ( !started ) {

		inferior.alive = false;

		if ( inferior.process && inferior.attach_id == 0 ) {

			signal_process ( inferior.process, SIGNAL_KILL );
			wait_for ( inferior.process, true );

		}

		return 0;

	}

	uint64_t last_check = platform::counter ( );
	uint64_t rate = platform::counter_rate ( );

	while ( inferior.alive ) {

		if ( inferior.paused ) {

			sync_traps ( );
			sync_hardware ( );
			apply_changes ( inferior.focus );

			int32_t value = take_order ( );

			if ( value == static_cast < int32_t > ( order::STOP ) ) {

				kill_target ( );

				continue;

			}

			if ( value == static_cast < int32_t > ( order::DETACH ) ) {

				detach_target ( );

				continue;

			}

			if ( value != static_cast < int32_t > ( order::NONE ) && value != static_cast < int32_t > ( order::PAUSE ) ) {

				obey ( static_cast < order > ( value ) );

				continue;

			}

			wait_result got = wait_for ( -1, false );

			if ( got.id > 0 )
				on_stop ( got.id, got.status, true );
			else
				platform::sleep ( 5 );

			continue;

		}

		wait_result got = wait_for ( -1, false );

		if ( got.id > 0 ) {

			on_stop ( got.id, got.status, false );

			continue;

		}

		if ( got.id < 0 ) {

			finish ( L"The process is gone" );

			break;

		}

		int32_t value = take_order ( );

		if ( value == static_cast < int32_t > ( order::PAUSE ) ) {

			pause_at ( focus_thread ( ), L"Paused" );

			continue;

		}

		if ( value == static_cast < int32_t > ( order::STOP ) ) {

			kill_target ( );

			continue;

		}

		if ( value == static_cast < int32_t > ( order::DETACH ) ) {

			detach_target ( );

			continue;

		}

		uint64_t now = platform::counter ( );

		if ( now - last_check > rate / 10 ) {

			last_check = now;
			refresh_modules ( );

			uint64_t base = runtime_base ( );

			if ( base && base != inferior.image_base )
				inferior.image_base = base;

		}

		sync_traps ( );

		if ( hardware_changed ( ) ) {

			stop_all ( );

			if ( !inferior.alive )
				break;

			sync_hardware ( );

			if ( inferior.alive )
				resume_all ( );

			continue;

		}

		platform::sleep ( 1 );

	}

	return 0;

}

#endif