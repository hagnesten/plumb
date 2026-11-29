#include "debugger/remote/points/points.h"
#include "debugger/remote/session/session.h"
#include "debugger/remote/target/target.h"
#include "debugger/remote/control/control.h"
#include "base/writer/writer.h"

bool debugger::remote::place ( int32_t type, uint64_t address, int32_t length, bool insert ) {

	base::list < char > body;
	base::list < char > reply;

	body.push ( insert ? 'Z' : 'z' );
	add_hex ( body, static_cast < uint64_t > ( type ) );
	body.push ( ',' );
	add_hex ( body, address );
	body.push ( ',' );
	add_hex ( body, static_cast < uint64_t > ( length ) );

	return exchange ( body, reply ) && reply_ok ( reply );

}

int32_t debugger::remote::find_placed ( uint64_t address, int32_t type ) {

	for ( int32_t i = 0; i < state.placed.count ( ); i++ ) {

		const placed_point& item = state.placed [ static_cast < size_t > ( i ) ];

		if ( item.address == address && item.type == type )
			return i;

	}

	return -1;

}

void debugger::remote::sync_points ( ) {

	base::list < placed_point > desired;

	state.guard.enter_shared ( );

	for ( uint64_t rva : state.wanted ) {

		placed_point& item = desired.emplace ( );

		item.address = state.image_base + rva;
		item.type = 0;
		item.length = 0;

	}

	for ( const hardware_point& point : state.hardware_wanted ) {

		if ( !point.used )
			continue;

		placed_point& item = desired.emplace ( );

		item.address = state.image_base + point.rva;
		item.type = point.kind == watch_kind::EXECUTE ? 1 : ( point.kind == watch_kind::WRITE ? 2 : 4 );
		item.length = point.kind == watch_kind::EXECUTE ? 1 : point.length;

	}

	state.synced_serial = state.wanted_serial;
	state.hardware_synced = state.hardware_serial;
	state.guard.leave_shared ( );

	for ( int32_t i = state.placed.count ( ) - 1; i >= 0; i-- ) {

		const placed_point item = state.placed [ static_cast < size_t > ( i ) ];
		bool keep = false;

		for ( const placed_point& want : desired )
			keep = keep || ( want.address == item.address && want.type == item.type );

		if ( keep )
			continue;

		place ( item.type, item.address, item.length, false );
		state.placed.remove_at ( static_cast < size_t > ( i ) );

	}

	for ( placed_point& want : desired ) {

		if ( find_placed ( want.address, want.type ) >= 0 )
			continue;

		if ( !want.length )
			want.length = breakpoint_kind ( want.address );

		if ( place ( want.type, want.address, want.length, true ) ) {

			state.placed.push ( want );

		} else {

			base::writer line;

			line.add ( L"The GDB server refused a " ).add ( want.type == 0 ? L"breakpoint" : L"hardware point" ).add ( L" at " ).hex ( want.address );
			log_line ( line.text ( ) );

		}

	}

}

bool debugger::remote::user_point ( uint64_t address ) {

	return find_placed ( address, 0 ) >= 0 || find_placed ( address, 1 ) >= 0;

}

bool debugger::remote::add_temporary ( uint64_t address ) {

	int32_t length = breakpoint_kind ( address );

	if ( find_placed ( address, 0 ) >= 0 || !place ( 0, address, length, true ) )
		return false;

	placed_point item;

	item.address = address;
	item.length = length;
	state.placed.push ( item );

	return true;

}

void debugger::remote::remove_temporary ( uint64_t address ) {

	int32_t slot = find_placed ( address, 0 );

	if ( slot < 0 )
		return;

	place ( 0, address, state.placed [ static_cast < size_t > ( slot ) ].length, false );
	state.placed.remove_at ( static_cast < size_t > ( slot ) );

}
