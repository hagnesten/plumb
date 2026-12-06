#include "debugger/remote/session/session.h"
#include "debugger/remote/target/target.h"
#include "debugger/remote/stops/stops.h"
#include "debugger/remote/points/points.h"
#include "debugger/remote/maps/maps.h"
#include "debugger/remote/control/control.h"
#include "platform/clock/clock.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

debugger::remote::remote_state debugger::remote::state;

bool debugger::remote::split_address ( const wchar_t* text, char* host, int32_t room, uint16_t& port ) {

	if ( !text )
		return false;

	while ( *text == L' ' )
		text++;

	const wchar_t* colon = nullptr;

	for ( const wchar_t* at = text; *at; at++ ) {

		if ( *at == L':' )
			colon = at;

	}

	if ( !colon || colon == text )
		return false;

	uint32_t value = 0;
	int32_t digits = 0;

	for ( const wchar_t* at = colon + 1; *at && *at != L' '; at++ ) {

		if ( *at < L'0' || *at > L'9' )
			return false;

		value = value * 10 + static_cast < uint32_t > ( *at - L'0' );
		digits++;

		if ( value > 65535 )
			return false;

	}

	if ( !digits || !value )
		return false;

	int32_t k = 0;

	for ( const wchar_t* at = text; at < colon && k < room - 1; at++ ) {

		if ( *at > 0x7E || *at <= L' ' )
			return false;

		host [ k++ ] = static_cast < char > ( *at );

	}

	host [ k ] = 0;
	port = static_cast < uint16_t > ( value );

	return k > 0;

}

bool debugger::remote::engaged ( ) {

	return state.engaged;

}

void debugger::remote::release ( ) {

	if ( state.worker && !active ( ) ) {

		platform::join_threads ( &state.worker, 1 );
		state.worker = nullptr;

	}

	if ( !active ( ) )
		state.engaged = false;

}

bool debugger::remote::connect ( const wchar_t* address, const wchar_t* module, uint64_t entry_rva, bool wide, bool big ) {

	if ( active ( ) )
		return false;

	if ( state.worker ) {

		platform::join_threads ( &state.worker, 1 );
		state.worker = nullptr;

	}

	if ( !split_address ( address, state.host, 256, state.port ) )
		return false;

	base::copy_text ( module ? module : L"", state.module, 260 );
	state.executable [ 0 ] = 0;
	state.entry_rva = entry_rva;
	state.wide = wide;
	state.big = big;
	state.set = register_set::X86;
	state.layout.clear ( );
	state.pending = 0;
	state.run_target = 0;
	state.placed.clear ( );
	state.synced_serial = -1;
	state.hardware_synced = -1;
	state.image_base = 0;
	state.process_id = 0;
	state.thread_id = 0;
	state.alive = false;
	state.paused = false;

	for ( cached_page& page : state.pages )
		page.valid = false;

	state.guard.enter ( );

	uint32_t serial = state.published.serial;

	state.published = snapshot ( );
	state.published.serial = serial + 1;
	state.published.state = status::RUNNING;
	state.published.wide = wide;
	base::copy_text ( L"Connecting to the GDB server", state.published.note, 200 );
	state.loaded.clear ( );
	state.mapped.clear ( );
	state.guard.leave ( );

	state.engaged = true;
	state.worker = platform::start_thread ( worker_main, nullptr );

	if ( !state.worker ) {

		state.engaged = false;

		return false;

	}

	return true;

}

void debugger::remote::describe_connection ( ) {

	base::writer line;

	line.add ( L"Connected to the GDB server at " );

	for ( const char* at = state.host; *at; at++ )
		line.add ( static_cast < wchar_t > ( *at ) );

	line.add ( L":" ).number ( static_cast < int64_t > ( state.port ) );

	if ( state.process_id )
		line.add ( L", process " ).number ( static_cast < int64_t > ( state.process_id ) );

	if ( state.image_base )
		line.add ( L", image at " ).hex ( state.image_base );

	log_line ( line.text ( ) );

}

uint32_t debugger::remote::worker_main ( void* ) {

	if ( !state.link.open ( state.host, state.port ) ) {

		base::writer line;

		line.add ( L"Couldn't connect to a GDB server at " );

		for ( const char* at = state.host; *at; at++ )
			line.add ( static_cast < wchar_t > ( *at ) );

		line.add ( L":" ).number ( static_cast < int64_t > ( state.port ) );
		fail ( line.text ( ) );

		return 0;

	}

	base::list < char > reply;

	if ( !handshake ( ) || !exchange ( "?", reply, 8000 ) ) {

		fail ( L"The GDB server didn't answer the handshake" );

		return 0;

	}

	stop_info first = parse_stop ( reply );

	if ( first.exited || !first.stopped ) {

		fail ( L"The GDB server has no process to debug. Start it with a program or --attach" );

		return 0;

	}

	state.alive = true;
	state.thread_id = first.thread;
	state.process_id = first.process;
	detect_architecture ( );

	base::list < char > current;

	if ( !state.process_id && exchange ( "qC", current ) && current.count ( ) > 2 && current [ 0 ] == 'Q' && current [ 1 ] == 'C' ) {

		int32_t at = 2;
		uint32_t process = 0;
		uint32_t thread = 0;

		parse_thread ( current, at, process, thread );
		state.process_id = process;

		if ( thread )
			state.thread_id = thread;

	}

	read_executable ( state.executable, 300 );
	refresh_maps ( );

	if ( !state.image_base )
		state.image_base = base_from_auxv ( );

	guess_from_image ( );
	describe_connection ( );
	sync_points ( );

	uint64_t registers [ register_room ];
	bool inside = read_registers ( registers ) && state.image_base && registers [ pc_slot ( ) ] >= state.image_base && registers [ pc_slot ( ) ] < state.image_base + 0x10000000ull;

	if ( state.entry_rva && state.image_base && !inside && !state.module [ 0 ] )
		temporary_run ( state.image_base + state.entry_rva, L"Stopped at the entry point", reply );
	else
		publish ( status::PAUSED, L"Connected" );

	while ( state.alive && state.link.connected ( ) ) {

		if ( state.synced_serial != state.wanted_serial || state.hardware_synced != state.hardware_serial )
			sync_points ( );

		int32_t value = take_order ( );

		if ( value ) {

			obey ( value );

			continue;

		}

		if ( __atomic_load_n ( &state.wanting, __ATOMIC_ACQUIRE ) > 0 ) {

			platform::sleep ( 1 );

			continue;

		}

		state.wire.enter ( );

		bool woke = state.link.receive ( reply, 50 );

		state.wire.leave ( );

		if ( woke ) {

			stop_info info = parse_stop ( reply );

			if ( info.exited || info.stopped )
				settle ( reply, nullptr );

		}

	}

	if ( state.alive )
		fail ( L"Lost the connection to the GDB server" );

	return 0;

}

void debugger::remote::send ( order value ) {

	__atomic_store_n ( &state.pending, static_cast < int32_t > ( value ), __ATOMIC_RELEASE );

}

void debugger::remote::run_to ( uint64_t rva ) {

	snapshot now = read ( );

	state.run_target = now.image_base ? now.image_base + rva : 0;
	remote::send ( order::RUN_TO );

}

debugger::snapshot debugger::remote::read ( ) {

	state.guard.enter_shared ( );

	snapshot value = state.published;

	state.guard.leave_shared ( );

	return value;

}

bool debugger::remote::active ( ) {

	snapshot value = read ( );

	return value.state == status::RUNNING || value.state == status::PAUSED;

}

void debugger::remote::set_breakpoints ( const uint64_t* rvas, int32_t count ) {

	state.guard.enter ( );
	state.wanted.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		state.wanted.push ( rvas [ i ] );

	__atomic_add_fetch ( &state.wanted_serial, 1, __ATOMIC_SEQ_CST );
	state.guard.leave ( );

}

void debugger::remote::set_hardware ( const hardware_point* points, int32_t count ) {

	state.guard.enter ( );

	for ( int32_t i = 0; i < 4; i++ )
		state.hardware_wanted [ i ] = i < count ? points [ i ] : hardware_point ( );

	__atomic_add_fetch ( &state.hardware_serial, 1, __ATOMIC_SEQ_CST );
	state.guard.leave ( );

}

void debugger::remote::set_condition ( uint64_t rva, const wchar_t* text ) {

	state.guard.enter ( );

	int32_t found = -1;

	for ( int32_t i = 0; i < state.conditions.count ( ); i++ ) {

		if ( state.conditions [ static_cast < size_t > ( i ) ].rva == rva )
			found = i;

	}

	if ( !text || !text [ 0 ] ) {

		if ( found >= 0 )
			state.conditions.remove_at ( static_cast < size_t > ( found ) );

	} else if ( found >= 0 ) {

		state.conditions [ static_cast < size_t > ( found ) ].text.set ( text );

	} else {

		condition_entry& item = state.conditions.emplace ( );

		item.rva = rva;
		item.text.set ( text );

	}

	state.guard.leave ( );

}

bool debugger::remote::read_memory ( uint64_t address, void* out, size_t size ) {

	if ( !state.paused || !state.link.connected ( ) || !size )
		return false;

	uint8_t* into = static_cast < uint8_t* > ( out );
	size_t done = 0;

	while ( done < size ) {

		uint64_t at = address + done;
		uint64_t page_address = at & ~4095ull;
		size_t offset = static_cast < size_t > ( at - page_address );
		size_t piece = 4096 - offset < size - done ? 4096 - offset : size - done;
		int32_t slot = static_cast < int32_t > ( ( page_address >> 12 ) & 63 );
		cached_page& page = state.pages [ slot ];

		state.guard.enter_shared ( );

		bool hit = page.valid && page.address == page_address && page.serial == state.stop_serial;

		if ( hit ) {

			for ( size_t i = 0; i < piece; i++ )
				into [ done + i ] = page.bytes [ offset + i ];

		}

		state.guard.leave_shared ( );

		if ( !hit ) {

			uint8_t fresh [ 4096 ];

			if ( !read_raw ( page_address, fresh, 4096 ) ) {

				if ( !read_raw ( at, into + done, piece ) )
					return false;

				done += piece;

				continue;

			}

			state.guard.enter ( );

			for ( int32_t i = 0; i < 4096; i++ )
				page.bytes [ i ] = fresh [ i ];

			page.address = page_address;
			page.serial = state.stop_serial;
			page.valid = true;
			state.guard.leave ( );

			for ( size_t i = 0; i < piece; i++ )
				into [ done + i ] = fresh [ offset + i ];

		}

		done += piece;

	}

	return true;

}

bool debugger::remote::write_memory ( uint64_t address, const void* data, size_t size ) {

	if ( !state.paused || !state.link.connected ( ) )
		return false;

	bool ok = write_raw ( address, static_cast < const uint8_t* > ( data ), size );

	forget_pages ( );

	return ok;

}

int32_t debugger::remote::regions ( base::list < memory_region >& out ) {

	out.clear ( );
	state.guard.enter_shared ( );

	for ( const memory_region& item : state.mapped )
		out.push ( item );

	state.guard.leave_shared ( );

	return out.count ( );

}

int32_t debugger::remote::modules ( base::list < module_info >& out ) {

	out.clear ( );
	state.guard.enter_shared ( );

	for ( const module_info& item : state.loaded )
		out.push ( item );

	state.guard.leave_shared ( );

	return out.count ( );

}

void debugger::remote::log_line ( const wchar_t* text ) {

	state.guard.enter ( );

	if ( state.messages.count ( ) < 4096 )
		state.messages.emplace ( ).set ( text );

	state.guard.leave ( );

}

bool debugger::remote::take_log ( wchar_t* out, int32_t room ) {

	bool found = false;

	state.guard.enter ( );

	if ( !state.messages.empty ( ) ) {

		base::copy_text ( state.messages [ 0 ].get ( ), out, room );
		state.messages.remove_at ( 0 );
		found = true;

	}

	state.guard.leave ( );

	if ( !found && room > 0 )
		out [ 0 ] = 0;

	return found;

}