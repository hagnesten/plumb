#include "debugger/ptrace/wire/wire.h"

#if defined ( __linux__ )

#include "debugger/ptrace/state/state.h"
#include "debugger/wire/queue/queue.h"
#include "debugger/target/memory/memory.h"
#include "debugger/ptrace/events/events.h"

platform::lock debugger::trace::replay_guard;

base::list < debugger::trace::replay_request > debugger::trace::replay_queue;

wire::api debugger::trace::syscall_api ( long number ) {

	switch ( number ) {

		case 0: return wire::api::READ;
		case 1: return wire::api::WRITE;
		case 44: return wire::api::SENDTO;
		case 45: return wire::api::RECVFROM;
		case 46: return wire::api::SENDMSG;
		case 47: return wire::api::RECVMSG;
		default: return wire::api::COUNT;

	}

}

bool debugger::trace::socket_descriptor ( uint64_t descriptor ) {

	char leaf [ 32 ] = "fd/";
	char digits [ 24 ];
	int32_t count = 0;
	uint64_t value = descriptor;

	do {

		digits [ count++ ] = static_cast < char > ( '0' + value % 10 );
		value /= 10;

	} while ( value && count < 20 );

	int32_t at = 3;

	while ( count )
		leaf [ at++ ] = digits [ --count ];

	leaf [ at ] = 0;

	char target [ 64 ] = { };
	int32_t length = link_target ( inferior.process, leaf, target, 63 );

	return length >= 7 && target [ 0 ] == 's' && target [ 1 ] == 'o' && target [ 2 ] == 'c' && target [ 3 ] == 'k' && target [ 4 ] == 'e' && target [ 5 ] == 't' && target [ 6 ] == ':';

}

int32_t debugger::trace::frame_walk ( const user_registers& registers, uint64_t* out, int32_t room ) {

	int32_t made = 0;
	uint64_t frame = registers.value [ 4 ];

	if ( room > 0 )
		out [ made++ ] = registers.value [ 16 ];

	while ( made < room && frame ) {

		uint64_t link [ 2 ] = { };

		if ( !read_memory ( frame, link, sizeof ( link ) ) || !link [ 1 ] )
			break;

		out [ made++ ] = link [ 1 ];

		if ( link [ 0 ] <= frame )
			break;

		frame = link [ 0 ];

	}

	return made;

}

void debugger::trace::capture_syscall ( int32_t id, long number, const uint64_t* args, int64_t result, const user_registers& registers ) {

	wire::api call = syscall_api ( number );

	if ( call == wire::api::COUNT )
		return;

	bool outgoing = wire::api_outgoing ( call );

	if ( ( call == wire::api::READ || call == wire::api::WRITE ) && !socket_descriptor ( args [ 0 ] ) )
		return;

	uint64_t budget = outgoing ? ~0ull : static_cast < uint64_t > ( result );
	wire::packet item;

	item.call = call;
	item.outgoing = outgoing;
	item.socket = args [ 0 ];
	item.thread = static_cast < uint32_t > ( id );

	auto take = [ & ] ( uint64_t address, uint64_t length ) {

		if ( length > budget )
			length = budget;

		if ( length > static_cast < uint64_t > ( wire::packet_limit - item.bytes.count ( ) ) ) {

			length = static_cast < uint64_t > ( wire::packet_limit - item.bytes.count ( ) );
			item.truncated = true;

		}

		if ( !length )
			return;

		int32_t start = item.bytes.count ( );

		item.bytes.resize ( static_cast < size_t > ( start ) + static_cast < size_t > ( length ) );

		if ( !read_memory ( address, item.bytes.data ( ) + start, static_cast < size_t > ( length ) ) ) {

			item.bytes.resize ( static_cast < size_t > ( start ) );

			return;

		}

		if ( !item.buffer )
			item.buffer = address;

		budget -= length;

	};

	if ( call == wire::api::SENDMSG || call == wire::api::RECVMSG ) {

		uint64_t header [ 4 ] = { };

		if ( !read_memory ( args [ 1 ], header, sizeof ( header ) ) )
			return;

		for ( uint64_t i = 0; i < header [ 3 ] && i < 64 && budget; i++ ) {

			uint64_t vector [ 2 ] = { };

			if ( !read_memory ( header [ 2 ] + i * 16, vector, sizeof ( vector ) ) )
				break;

			take ( vector [ 0 ], vector [ 1 ] );

		}

	} else
		take ( args [ 1 ], outgoing ? args [ 2 ] : static_cast < uint64_t > ( result ) );

	if ( item.bytes.empty ( ) )
		return;

	item.depth = frame_walk ( registers, item.stack, wire::packet_stack );
	push_packet ( item );

}

bool debugger::trace::inject_send ( int32_t id, const user_registers& saved, const replay_request& item ) {

	uint64_t pc = saved.value [ 16 ];
	uint8_t code [ 2 ] = { };

	if ( pc < 2 || !read_memory ( pc - 2, code, 2 ) || code [ 0 ] != 0x0F || code [ 1 ] != 0x05 || item.bytes.empty ( ) )
		return false;

	uint64_t scratch = ( saved.value [ 19 ] - 0x4000 - static_cast < uint64_t > ( item.bytes.count ( ) ) ) & ~15ull;

	if ( !write_memory ( scratch, item.bytes.data ( ), static_cast < size_t > ( item.bytes.count ( ) ) ) )
		return false;

	user_registers call = saved;

	call.value [ 10 ] = 44;
	call.value [ 15 ] = 44;
	call.value [ 14 ] = item.socket;
	call.value [ 13 ] = scratch;
	call.value [ 12 ] = static_cast < uint64_t > ( item.bytes.count ( ) );
	call.value [ 7 ] = 0;
	call.value [ 9 ] = 0;
	call.value [ 8 ] = 0;
	call.value [ 16 ] = pc - 2;

	if ( !write_registers ( id, call ) )
		return false;

	int64_t result = -1;

	for ( int32_t stage = 0; stage < 2; stage++ ) {

		request ( SYSCALL, id, 0, 0 );

		wait_result got = wait_for ( id, true );

		if ( got.id != id || !stopped ( got.status ) )
			return false;

	}

	user_registers after;

	if ( read_registers ( id, after ) )
		result = static_cast < int64_t > ( after.value [ 10 ] );

	write_registers ( id, saved );

	if ( result <= 0 )
		return false;

	wire::packet made;

	made.call = wire::api::SENDTO;
	made.outgoing = true;
	made.replayed = true;
	made.socket = item.socket;
	made.thread = static_cast < uint32_t > ( id );
	made.buffer = scratch;
	made.bytes = item.bytes;
	made.depth = frame_walk ( saved, made.stack, wire::packet_stack );
	push_packet ( made );

	return true;

}

void debugger::trace::syscall_stop ( int32_t id ) {

	thread_state* thread = find_thread ( id );
	user_registers registers;

	sync_tls ( );

	if ( !thread || !read_registers ( id, registers ) )
		return;

	long number = static_cast < long > ( registers.value [ 15 ] );
	bool entry = registers.value [ 10 ] == syscall_entry_mark;

	if ( entry ) {

		static const int32_t slots [ 6 ] = { 14, 13, 12, 7, 9, 8 };

		thread->in_syscall = true;
		thread->syscall_number = number;

		for ( int32_t i = 0; i < 6; i++ )
			thread->syscall_args [ i ] = registers.value [ slots [ i ] ];

		if ( wire::api_outgoing ( syscall_api ( number ) ) )
			capture_syscall ( id, number, thread->syscall_args, 0, registers );

		return;

	}

	int64_t result = static_cast < int64_t > ( registers.value [ 10 ] );

	if ( thread->in_syscall && thread->syscall_number == number && result > 0 && !wire::api_outgoing ( syscall_api ( number ) ) )
		capture_syscall ( id, number, thread->syscall_args, result, registers );

	thread->in_syscall = false;
	thread->syscall_number = -1;

	replay_request next;
	bool have = false;

	replay_guard.enter ( );

	if ( !replay_queue.empty ( ) ) {

		next.socket = replay_queue [ 0 ].socket;
		next.bytes = replay_queue [ 0 ].bytes;
		replay_queue.remove_at ( 0 );
		have = true;

	}

	replay_guard.leave ( );

	if ( have && !inject_send ( id, registers, next ) )
		log_line ( L"Wire could not resend the packet from this thread." );

}

base::list < debugger::trace::tls_hook > debugger::trace::tls_hooks;

base::list < debugger::trace::tls_wait > debugger::trace::tls_waits;

long debugger::trace::tls_synced = -1;

uint64_t debugger::trace::tls_base = 0;

void debugger::trace::release_tls ( ) {

	for ( tls_hook& item : tls_hooks ) {

		if ( item.armed )
			write_byte ( item.address, item.original );

	}

	for ( int32_t i = 0; i < tls_waits.count ( ); i++ ) {

		bool first = true;

		for ( int32_t k = 0; k < i; k++ )
			first = first && tls_waits [ static_cast < size_t > ( k ) ].back != tls_waits [ static_cast < size_t > ( i ) ].back;

		if ( first )
			write_byte ( tls_waits [ static_cast < size_t > ( i ) ].back, tls_waits [ static_cast < size_t > ( i ) ].original );

	}

	tls_hooks.clear ( );
	tls_waits.clear ( );

}

void debugger::trace::sync_tls ( ) {

	long serial = __atomic_load_n ( &wire_serial, __ATOMIC_ACQUIRE );

	if ( serial == tls_synced && inferior.image_base == tls_base )
		return;

	tls_synced = serial;
	tls_base = inferior.image_base;
	release_tls ( );

	bool on = false;
	base::list < wire_extra > extras;

	wire_settings ( on, extras );

	if ( !on || !inferior.image_base )
		return;

	for ( const wire_extra& extra : extras ) {

		tls_hook made;

		made.address = inferior.image_base + extra.rva;
		made.call = extra.call;

		if ( read_memory ( made.address, &made.original, 1 ) && made.original != 0xCC && write_byte ( made.address, 0xCC ) ) {

			made.armed = true;
			tls_hooks.push ( made );

		}

	}

}

bool debugger::trace::step_over_byte ( int32_t id, uint64_t at, uint8_t original ) {

	write_byte ( at, original );
	set_pc ( id, at );
	request ( SINGLE_STEP, id, 0, 0 );

	wait_result got = wait_for ( id, true );

	write_byte ( at, 0xCC );

	return got.id == id && stopped ( got.status );

}

void debugger::trace::capture_buffer ( int32_t id, wire::api call, uint64_t socket, uint64_t address, uint64_t length, const uint64_t* stack, int32_t depth ) {

	if ( !length || !address )
		return;

	wire::packet item;

	if ( length > static_cast < uint64_t > ( wire::packet_limit ) ) {

		length = wire::packet_limit;
		item.truncated = true;

	}

	item.call = call;
	item.outgoing = wire::api_outgoing ( call );
	item.socket = socket;
	item.thread = static_cast < uint32_t > ( id );
	item.buffer = address;
	item.bytes.resize ( static_cast < size_t > ( length ) );

	if ( !read_memory ( address, item.bytes.data ( ), static_cast < size_t > ( length ) ) )
		return;

	item.depth = depth < wire::packet_stack ? depth : wire::packet_stack;

	for ( int32_t i = 0; i < item.depth; i++ )
		item.stack [ i ] = stack [ i ];

	push_packet ( item );

}

bool debugger::trace::tls_trap ( int32_t id ) {

	uint64_t pc = pc_of ( id );

	if ( !pc )
		return false;

	uint64_t at = pc - 1;
	user_registers registers;

	for ( int32_t w = tls_waits.count ( ) - 1; w >= 0; w-- ) {

		if ( tls_waits [ static_cast < size_t > ( w ) ].back != at )
			continue;

		if ( !read_registers ( id, registers ) )
			return false;

		int32_t found = -1;

		for ( int32_t k = tls_waits.count ( ) - 1; k >= 0 && found < 0; k-- ) {

			const tls_wait& wait = tls_waits [ static_cast < size_t > ( k ) ];

			if ( wait.thread == id && wait.back == at && registers.value [ 19 ] > wait.sp )
				found = k;

		}

		uint8_t original = tls_waits [ static_cast < size_t > ( w ) ].original;

		if ( found >= 0 ) {

			tls_wait wait = tls_waits [ static_cast < size_t > ( found ) ];
			int64_t result = static_cast < int64_t > ( static_cast < int32_t > ( registers.value [ 10 ] & 0xFFFFFFFFull ) );

			tls_waits.remove_at ( static_cast < size_t > ( found ) );

			if ( result > 0 )
				capture_buffer ( id, wire::api::SSL_READ, wait.args [ 0 ], wait.args [ 1 ], static_cast < uint64_t > ( result ), wait.stack, wait.depth );

		}

		bool others = false;

		for ( const tls_wait& wait : tls_waits )
			others = others || wait.back == at;

		if ( others )
			step_over_byte ( id, at, original );
		else {

			write_byte ( at, original );
			set_pc ( id, at );

		}

		continue_thread ( id );

		return true;

	}

	int32_t hook = -1;

	for ( int32_t i = 0; i < tls_hooks.count ( ) && hook < 0; i++ ) {

		if ( tls_hooks [ static_cast < size_t > ( i ) ].address == at && tls_hooks [ static_cast < size_t > ( i ) ].armed )
			hook = i;

	}

	if ( hook < 0 || !read_registers ( id, registers ) )
		return false;

	tls_hook entry = tls_hooks [ static_cast < size_t > ( hook ) ];
	uint64_t args [ 3 ] = { registers.value [ 14 ], registers.value [ 13 ], registers.value [ 12 ] };
	uint64_t stack [ wire::packet_stack ] = { };
	uint64_t back = 0;

	read_memory ( registers.value [ 19 ], &back, 8 );
	stack [ 0 ] = back;

	user_registers caller = registers;

	caller.value [ 16 ] = back;

	int32_t depth = frame_walk ( caller, stack, wire::packet_stack );

	if ( entry.call == wire::api::SSL_WRITE )
		capture_buffer ( id, entry.call, args [ 0 ], args [ 1 ], args [ 2 ] & 0xFFFFFFFFull, stack, depth );
	else if ( back && tls_waits.count ( ) < 4096 ) {

		tls_wait wait;

		wait.thread = id;
		wait.back = back;
		wait.sp = registers.value [ 19 ];
		wait.depth = depth;

		for ( int32_t i = 0; i < 3; i++ )
			wait.args [ i ] = args [ i ];

		for ( int32_t i = 0; i < depth; i++ )
			wait.stack [ i ] = stack [ i ];

		bool planted = false;

		for ( const tls_wait& other : tls_waits ) {

			if ( other.back == back ) {

				wait.original = other.original;
				planted = true;

			}

		}

		if ( planted || ( read_memory ( back, &wait.original, 1 ) && write_byte ( back, 0xCC ) ) )
			tls_waits.push ( wait );

	}

	step_over_byte ( id, at, entry.original );
	continue_thread ( id );

	return true;

}

bool debugger::wire_replay ( uint64_t socket, wire::api call, const uint8_t* bytes, int32_t size, base::writer& problem ) {

	problem.clear ( );

	if ( !trace::inferior.alive ) {

		problem.add ( L"Start or attach the debugger to resend." );

		return false;

	}

	if ( size <= 0 || call == wire::api::COUNT ) {

		problem.add ( L"Nothing to send." );

		return false;

	}

	trace::replay_request made;

	made.socket = socket;

	for ( int32_t i = 0; i < size; i++ )
		made.bytes.push ( bytes [ i ] );

	trace::replay_guard.enter ( );
	trace::replay_queue.push ( base::move ( made ) );
	trace::replay_guard.leave ( );
	problem.add ( L"Queued. It goes out at the program's next system call." );

	return true;

}

#endif