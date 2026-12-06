#include "debugger/remote/stops/stops.h"
#include "debugger/remote/session/session.h"
#include "debugger/remote/target/target.h"
#include "debugger/remote/points/points.h"
#include "debugger/remote/maps/maps.h"
#include "debugger/remote/control/control.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

uint64_t debugger::remote::field_hex ( const base::list < char >& reply, int32_t& at ) {

	uint64_t value = 0;

	while ( at < reply.count ( ) ) {

		int32_t digit = hex_digit ( reply [ static_cast < size_t > ( at ) ] );

		if ( digit < 0 )
			break;

		value = ( value << 4 ) | static_cast < uint64_t > ( digit );
		at++;

	}

	return value;

}

void debugger::remote::parse_thread ( const base::list < char >& reply, int32_t& at, uint32_t& process, uint32_t& thread ) {

	if ( at < reply.count ( ) && reply [ static_cast < size_t > ( at ) ] == 'p' ) {

		at++;
		process = static_cast < uint32_t > ( field_hex ( reply, at ) );

		if ( at < reply.count ( ) && reply [ static_cast < size_t > ( at ) ] == '.' )
			at++;

	}

	thread = static_cast < uint32_t > ( field_hex ( reply, at ) );

}

bool debugger::remote::stop_key ( const char* key, int32_t length, const char* text ) {

	int32_t k = 0;

	for ( ; text [ k ]; k++ ) {

		if ( k >= length || key [ k ] != text [ k ] )
			return false;

	}

	return k == length;

}

debugger::remote::stop_info debugger::remote::parse_stop ( const base::list < char >& reply ) {

	stop_info info;

	if ( reply.empty ( ) )
		return info;

	char kind = reply [ 0 ];
	int32_t at = 1;

	if ( kind == 'W' || kind == 'X' ) {

		info.exited = true;
		info.code = static_cast < uint32_t > ( field_hex ( reply, at ) );

		return info;

	}

	if ( kind != 'T' && kind != 'S' )
		return info;

	info.stopped = true;

	for ( int32_t digits = 0; digits < 2 && at < reply.count ( ) && hex_digit ( reply [ static_cast < size_t > ( at ) ] ) >= 0; digits++, at++ )
		info.signal = info.signal * 16 + hex_digit ( reply [ static_cast < size_t > ( at ) ] );

	while ( kind == 'T' && at < reply.count ( ) ) {

		int32_t name = at;

		while ( at < reply.count ( ) && reply [ static_cast < size_t > ( at ) ] != ':' && reply [ static_cast < size_t > ( at ) ] != ';' )
			at++;

		int32_t name_end = at;

		if ( at < reply.count ( ) && reply [ static_cast < size_t > ( at ) ] == ':' )
			at++;

		int32_t value = at;

		while ( at < reply.count ( ) && reply [ static_cast < size_t > ( at ) ] != ';' )
			at++;

		int32_t length = name_end - name;
		const char* key = reply.data ( ) + name;

		if ( stop_key ( key, length, "thread" ) ) {

			int32_t cursor = value;

			parse_thread ( reply, cursor, info.process, info.thread );

		} else if ( stop_key ( key, length, "swbreak" ) ) {

			info.software_break = true;

		} else if ( stop_key ( key, length, "watch" ) || stop_key ( key, length, "rwatch" ) || stop_key ( key, length, "awatch" ) ) {

			int32_t cursor = value;

			info.watch = true;
			info.watch_address = field_hex ( reply, cursor );

		}

		if ( at < reply.count ( ) )
			at++;

	}

	return info;

}

bool debugger::remote::condition_passes ( uint64_t address, const uint64_t* registers ) {

	base::text copy;

	state.guard.enter_shared ( );

	for ( const condition_entry& item : state.conditions ) {

		if ( state.image_base + item.rva == address )
			copy.set ( item.text.get ( ) );

	}

	state.guard.leave_shared ( );

	if ( copy.empty ( ) )
		return true;

	bool valid = true;
	bool holds = test_condition ( copy.get ( ), registers, state.set, state.wide, valid );

	return holds || !valid;

}

void debugger::remote::stop_note ( const stop_info& info, uint64_t pc, wchar_t* note, int32_t room ) {

	base::writer line;

	if ( info.watch )
		line.add ( L"Watchpoint hit at " ).hex ( info.watch_address );
	else if ( info.signal == 5 && user_point ( pc ) )
		line.add ( L"Breakpoint" );
	else if ( info.signal == 5 )
		line.add ( L"Stepped" );
	else if ( info.signal == 2 )
		line.add ( L"Paused" );
	else if ( info.signal == 11 )
		line.add ( L"Segmentation fault (SIGSEGV)" );
	else if ( info.signal == 6 )
		line.add ( L"Aborted (SIGABRT)" );
	else if ( info.signal == 4 )
		line.add ( L"Illegal instruction (SIGILL)" );
	else if ( info.signal == 8 )
		line.add ( L"Arithmetic error (SIGFPE)" );
	else
		line.add ( L"Signal " ).number ( info.signal );

	base::copy_text ( line.text ( ), note, room );

}

void debugger::remote::print_console ( ) {

	base::list < char > text;

	state.wire.enter ( );

	bool console = state.link.take_console ( text );

	state.wire.leave ( );

	if ( !console )
		return;

	terminate ( text );

	wchar_t line [ 400 ];
	int32_t k = 0;

	for ( int32_t i = 0; text [ static_cast < size_t > ( i ) ]; i++ ) {

		char value = text [ static_cast < size_t > ( i ) ];

		if ( value == '\n' || k == 399 ) {

			line [ k ] = 0;
			log_line ( line );
			k = 0;

			if ( value == '\n' )
				continue;

		}

		line [ k++ ] = static_cast < wchar_t > ( static_cast < uint8_t > ( value ) );

	}

	if ( k ) {

		line [ k ] = 0;
		log_line ( line );

	}

}

bool debugger::remote::wait_stop ( base::list < char >& reply ) {

	bool interrupted = false;

	while ( state.link.connected ( ) ) {

		state.wire.enter ( );

		bool got = state.link.receive ( reply, 100 );

		state.wire.leave ( );
		print_console ( );

		if ( got )
			return true;

		int32_t wanted = peek_order ( );

		if ( !interrupted && ( wanted == static_cast < int32_t > ( order::PAUSE ) || wanted == static_cast < int32_t > ( order::STOP ) || wanted == static_cast < int32_t > ( order::DETACH ) ) ) {

			if ( wanted == static_cast < int32_t > ( order::PAUSE ) )
				take_order ( );

			state.wire.enter ( );
			state.link.interrupt ( );
			state.wire.leave ( );
			interrupted = true;

		}

	}

	return false;

}

bool debugger::remote::settle ( base::list < char >& reply, const wchar_t* forced ) {

	while ( true ) {

		stop_info info = parse_stop ( reply );

		if ( info.exited ) {

			base::writer line;

			line.add ( reply [ 0 ] == 'W' ? L"The process exited with code " : L"The process was killed by signal " ).number ( static_cast < int64_t > ( info.code ) );
			finish ( line.text ( ), info.code );

			return false;

		}

		if ( !info.stopped ) {

			fail ( L"The GDB server sent an unexpected stop reply" );

			return false;

		}

		if ( info.thread )
			state.thread_id = info.thread;

		if ( info.process )
			state.process_id = info.process;

		uint64_t registers [ register_room ];
		bool known = read_registers ( registers );
		uint64_t pc = registers [ pc_slot ( ) ];

		if ( known && !forced && info.signal == 5 && find_placed ( pc, 0 ) >= 0 && !condition_passes ( pc, registers ) ) {

			if ( !continue_raw ( reply ) ) {

				fail ( L"Lost the connection to the GDB server" );

				return false;

			}

			continue;

		}

		wchar_t note [ 200 ];

		if ( forced )
			base::copy_text ( forced, note, 200 );
		else
			stop_note ( info, pc, note, 200 );

		refresh_maps ( );
		publish ( status::PAUSED, note );

		return true;

	}

}