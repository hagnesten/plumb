#include "debugger/wire/queue/queue.h"
#include "base/clock/clock.h"

platform::lock debugger::wire_guard;

bool debugger::wire_wanted = false;

volatile long debugger::wire_serial = 0;

base::list < debugger::wire_extra > debugger::wire_extras;

base::list < wire::packet > debugger::wire_out;

base::list < uint32_t > debugger::wire_replay_threads;

uint64_t debugger::wire_targets [ static_cast < int32_t > ( wire::api::COUNT ) ] = { };

double debugger::wire_started = 0.0;

int32_t debugger::wire_next = 0;

int64_t debugger::wire_dropped = 0;

void debugger::set_wire ( bool on, const wire_extra* extras, int32_t count ) {

	wire_guard.enter ( );

	if ( on && !wire_wanted ) {

		wire_started = base::seconds ( );
		wire_next = 0;
		wire_dropped = 0;

	}

	wire_wanted = on;
	wire_extras.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		wire_extras.push ( extras [ i ] );

	wire_guard.leave ( );
	__atomic_add_fetch ( &wire_serial, 1, __ATOMIC_RELEASE );

}

bool debugger::wire_capturing ( ) {

	wire_guard.enter_shared ( );

	bool on = wire_wanted;

	wire_guard.leave_shared ( );

	return on;

}

void debugger::wire_settings ( bool& on, base::list < wire_extra >& extras ) {

	wire_guard.enter_shared ( );
	on = wire_wanted;
	extras.clear ( );

	for ( const wire_extra& item : wire_extras )
		extras.push ( item );

	wire_guard.leave_shared ( );

}

int32_t debugger::take_packets ( base::list < wire::packet >& out ) {

	wire_guard.enter ( );

	int32_t count = wire_out.count ( );

	for ( wire::packet& item : wire_out )
		out.push ( base::move ( item ) );

	wire_out.clear ( );
	wire_guard.leave ( );

	return count;

}

void debugger::push_packet ( wire::packet& item ) {

	wire_guard.enter ( );

	if ( wire_out.count ( ) >= wire_queue_limit )
		wire_dropped++;
	else {

		item.serial = wire_next++;
		item.time = base::seconds ( ) - wire_started;

		for ( uint32_t thread : wire_replay_threads )
			item.replayed = item.replayed || thread == item.thread;

		wire_out.push ( base::move ( item ) );

	}

	wire_guard.leave ( );

}

bool debugger::replay_thread ( uint32_t thread ) {

	wire_guard.enter_shared ( );

	bool found = false;

	for ( uint32_t item : wire_replay_threads )
		found = found || item == thread;

	wire_guard.leave_shared ( );

	return found;

}

void debugger::note_replay_thread ( uint32_t thread ) {

	wire_guard.enter ( );
	wire_replay_threads.push ( thread );
	wire_guard.leave ( );

}

void debugger::set_wire_target ( wire::api call, uint64_t address ) {

	wire_guard.enter ( );
	wire_targets [ static_cast < int32_t > ( call ) ] = address;
	wire_guard.leave ( );

}

uint64_t debugger::wire_target ( wire::api call ) {

	wire_guard.enter_shared ( );

	uint64_t address = wire_targets [ static_cast < int32_t > ( call ) ];

	wire_guard.leave_shared ( );

	return address;

}

void debugger::reset_wire_queue ( ) {

	wire_guard.enter ( );

	for ( uint64_t& item : wire_targets )
		item = 0;

	wire_replay_threads.clear ( );
	wire_guard.leave ( );

}