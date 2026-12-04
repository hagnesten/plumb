#include "debugger/ptrace/traps/traps.h"

#if defined ( __linux__ )

#include "debugger/ptrace/calls/calls.h"
#include "debugger/ptrace/state/state.h"
#include "debugger/target/memory/memory.h"
#include "debugger/remote/session/session.h"

const wchar_t* const debugger::watch_names [ 3 ] = { L"execute", L"write", L"access" };

bool debugger::read_memory ( uint64_t address, void* out, size_t size ) {

	if ( remote::engaged ( ) )
		return remote::read_memory ( address, out, size );

	return trace::memory_read ( trace::bridge.memory, address, out, size );

}

bool debugger::write_memory ( uint64_t address, const void* data, size_t size ) {

	if ( remote::engaged ( ) )
		return remote::write_memory ( address, data, size );

	return trace::memory_write ( trace::bridge.memory, address, data, size );

}

bool debugger::write_byte ( uint64_t address, uint8_t value ) {

	return write_memory ( address, &value, 1 );

}

bool debugger::peek ( uint64_t address, void* out, size_t size ) {

	if ( remote::engaged ( ) )
		return remote::read_memory ( address, out, size );

	uint8_t* bytes = static_cast < uint8_t* > ( out );

	trace::bridge.guard.enter_shared ( );

	bool done = trace::memory_read ( trace::bridge.memory, address, out, size );

	if ( done ) {

		for ( const breakpoint& item : trace::inferior.points ) {

			if ( item.armed && item.address >= address && item.address - address < size )
				bytes [ item.address - address ] = item.original;

		}

		for ( const cover_point& item : trace::inferior.cover ) {

			if ( item.armed && item.address >= address && item.address - address < size )
				bytes [ item.address - address ] = item.original;

		}

	}

	trace::bridge.guard.leave_shared ( );

	return done;

}

bool debugger::poke ( uint64_t address, const void* data, size_t size ) {

	if ( remote::engaged ( ) )
		return remote::write_memory ( address, data, size );

	const uint8_t* bytes = static_cast < const uint8_t* > ( data );
	bool done = false;

	trace::bridge.guard.enter ( );

	if ( trace::bridge.memory >= 0 ) {

		done = trace::memory_write ( trace::bridge.memory, address, data, size );

		for ( breakpoint& item : trace::inferior.points ) {

			if ( item.armed && item.address >= address && item.address - address < size ) {

				item.original = bytes [ item.address - address ];
				trace::memory_write ( trace::bridge.memory, item.address, &trace::trap_byte, 1 );

			}

		}

		for ( cover_point& item : trace::inferior.cover ) {

			if ( item.armed && item.address >= address && item.address - address < size ) {

				item.original = bytes [ item.address - address ];
				trace::memory_write ( trace::bridge.memory, item.address, &trace::trap_byte, 1 );

			}

		}

	}

	trace::bridge.guard.leave ( );

	return done;

}

int32_t debugger::find_point ( uint64_t address ) {

	for ( int32_t i = 0; i < trace::inferior.points.count ( ); i++ ) {

		if ( trace::inferior.points [ static_cast < size_t > ( i ) ].address == address )
			return i;

	}

	return -1;

}

bool debugger::shared_trap ( const breakpoint& item ) {

	for ( const breakpoint& other : trace::inferior.points ) {

		if ( &other != &item && other.address == item.address && other.armed )
			return true;

	}

	return false;

}

void debugger::arm ( breakpoint& item ) {

	if ( item.armed )
		return;

	trace::bridge.guard.enter ( );

	for ( const breakpoint& other : trace::inferior.points ) {

		if ( &other != &item && other.address == item.address && other.armed ) {

			item.original = other.original;
			item.armed = true;

		}

	}

	if ( !item.armed && trace::memory_read ( trace::bridge.memory, item.address, &item.original, 1 ) && trace::memory_write ( trace::bridge.memory, item.address, &trace::trap_byte, 1 ) )
		item.armed = true;

	trace::bridge.guard.leave ( );

}

void debugger::disarm ( breakpoint& item ) {

	if ( !item.armed )
		return;

	trace::bridge.guard.enter ( );
	item.armed = false;

	bool still = false;

	for ( const breakpoint& other : trace::inferior.points ) {

		if ( &other != &item && other.address == item.address && other.armed )
			still = true;

	}

	if ( !still )
		trace::memory_write ( trace::bridge.memory, item.address, &item.original, 1 );

	trace::bridge.guard.leave ( );

}

void debugger::arm_temporary ( uint64_t address, purpose use ) {

	trace::bridge.guard.enter ( );

	breakpoint& item = trace::inferior.points.emplace ( );

	item.address = address;
	item.temporary = true;
	item.use = use;

	trace::bridge.guard.leave ( );

	arm ( trace::inferior.points.back ( ) );

}

void debugger::release_traps ( ) {

	for ( breakpoint& item : trace::inferior.points )
		disarm ( item );

	trace::bridge.guard.enter ( );

	for ( cover_point& item : trace::inferior.cover ) {

		if ( item.armed )
			trace::memory_write ( trace::bridge.memory, item.address, &item.original, 1 );

		item.armed = false;

	}

	trace::inferior.points.clear ( );
	trace::inferior.cover.clear ( );
	trace::bridge.guard.leave ( );

}

void debugger::sync_points ( ) {

	trace::sync_traps ( );

}

void debugger::set_breakpoints ( const uint64_t* rvas, int32_t count ) {

	remote::set_breakpoints ( rvas, count );
	trace::bridge.guard.enter ( );
	trace::bridge.wanted.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		trace::bridge.wanted.push ( rvas [ i ] );

	__atomic_add_fetch ( &trace::bridge.wanted_serial, 1, __ATOMIC_SEQ_CST );
	trace::bridge.guard.leave ( );

}

int32_t debugger::find_cover ( uint64_t address ) {

	int32_t low = 0;
	int32_t high = trace::inferior.cover.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t value = trace::inferior.cover [ static_cast < size_t > ( middle ) ].address;

		if ( value == address )
			return middle;

		if ( value < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return -1;

}

void debugger::record_cover ( cover_point& item ) {

	trace::bridge.guard.enter ( );

	if ( item.armed )
		trace::memory_write ( trace::bridge.memory, item.address, &item.original, 1 );

	item.armed = false;
	trace::bridge.cover_hits.push ( item.address - trace::inferior.image_base );
	trace::bridge.guard.leave ( );

}

void debugger::arm_coverage ( ) {

	base::list < uint64_t > copy;

	trace::bridge.guard.enter ( );

	for ( uint64_t rva : trace::bridge.cover_wanted )
		copy.push ( rva );

	for ( cover_point& item : trace::inferior.cover ) {

		if ( item.armed )
			trace::memory_write ( trace::bridge.memory, item.address, &item.original, 1 );

	}

	trace::inferior.cover.clear ( );

	for ( uint64_t rva : copy ) {

		cover_point& item = trace::inferior.cover.emplace ( );

		item.address = trace::inferior.image_base + rva;

		if ( find_point ( item.address ) >= 0 )
			continue;

		if ( trace::memory_read ( trace::bridge.memory, item.address, &item.original, 1 ) && trace::memory_write ( trace::bridge.memory, item.address, &trace::trap_byte, 1 ) )
			item.armed = true;

	}

	trace::bridge.guard.leave ( );

}

void debugger::set_coverage ( const uint64_t* rvas, int32_t count ) {

	trace::bridge.guard.enter ( );
	trace::bridge.cover_wanted.clear ( );
	trace::bridge.cover_hits.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		trace::bridge.cover_wanted.push ( rvas [ i ] );

	__atomic_add_fetch ( &trace::bridge.cover_serial, 1, __ATOMIC_SEQ_CST );
	trace::bridge.guard.leave ( );

}

int32_t debugger::take_coverage ( base::list < uint64_t >& out ) {

	trace::bridge.guard.enter ( );

	int32_t count = trace::bridge.cover_hits.count ( );

	for ( uint64_t rva : trace::bridge.cover_hits )
		out.push ( rva );

	trace::bridge.cover_hits.clear ( );
	trace::bridge.guard.leave ( );

	return count;

}

void debugger::set_hardware ( const hardware_point* list, int32_t count ) {

	remote::set_hardware ( list, count );
	trace::bridge.guard.enter ( );

	for ( int32_t i = 0; i < 4; i++ )
		trace::bridge.hardware_wanted [ i ] = i < count ? list [ i ] : hardware_point ( );

	__atomic_add_fetch ( &trace::bridge.hardware_serial, 1, __ATOMIC_SEQ_CST );
	trace::bridge.guard.leave ( );

}

void debugger::sync_hardware ( ) {

	if ( !trace::hardware_changed ( ) )
		return;

	trace::inferior.hardware_synced = trace::bridge.hardware_serial;
	trace::inferior.hardware_base = trace::inferior.image_base;

	trace::bridge.guard.enter_shared ( );

	for ( int32_t i = 0; i < 4; i++ )
		trace::inferior.hardware [ i ] = trace::bridge.hardware_wanted [ i ];

	trace::bridge.guard.leave_shared ( );

	for ( const trace::thread_state& item : trace::inferior.threads ) {

		if ( item.stopped )
			trace::apply_hardware ( item.id, true );

	}

}

void debugger::set_condition ( uint64_t rva, const wchar_t* text ) {

	remote::set_condition ( rva, text );
	trace::bridge.guard.enter ( );

	for ( int32_t i = trace::bridge.conditions.count ( ) - 1; i >= 0; i-- ) {

		if ( trace::bridge.conditions [ static_cast < size_t > ( i ) ].rva == rva )
			trace::bridge.conditions.remove_at ( static_cast < size_t > ( i ) );

	}

	if ( text && text [ 0 ] ) {

		condition_entry& item = trace::bridge.conditions.emplace ( );

		item.rva = rva;
		item.text.set ( text );

	}

	trace::bridge.guard.leave ( );

}

void debugger::trace::sync_traps ( ) {

	if ( !inferior.alive || bridge.memory < 0 )
		return;

	int32_t serial = bridge.wanted_serial;
	uint64_t base = inferior.image_base;

	if ( bridge.cover_serial != inferior.cover_synced && base ) {

		inferior.cover_synced = bridge.cover_serial;
		arm_coverage ( );

	}

	if ( serial == inferior.synced_serial && base == inferior.synced_base )
		return;

	inferior.synced_serial = serial;
	inferior.synced_base = base;

	base::list < uint64_t > wanted;

	bridge.guard.enter_shared ( );

	if ( base ) {

		for ( uint64_t rva : bridge.wanted )
			wanted.push ( base + rva );

	}

	bridge.guard.leave_shared ( );

	for ( int32_t i = inferior.points.count ( ) - 1; i >= 0; i-- ) {

		breakpoint& item = inferior.points [ static_cast < size_t > ( i ) ];

		if ( item.temporary )
			continue;

		bool keep = false;

		for ( uint64_t address : wanted )
			keep = keep || address == item.address;

		if ( keep )
			continue;

		disarm ( item );
		bridge.guard.enter ( );
		inferior.points.remove_at ( static_cast < size_t > ( i ) );
		bridge.guard.leave ( );

	}

	for ( uint64_t address : wanted ) {

		bool present = false;

		for ( const breakpoint& item : inferior.points )
			present = present || ( item.address == address && !item.temporary );

		if ( present )
			continue;

		bridge.guard.enter ( );

		breakpoint& item = inferior.points.emplace ( );

		item.address = address;

		bridge.guard.leave ( );

		arm ( inferior.points.back ( ) );

	}

}

void debugger::trace::remove_temporaries ( ) {

	for ( int32_t i = inferior.points.count ( ) - 1; i >= 0; i-- ) {

		breakpoint& item = inferior.points [ static_cast < size_t > ( i ) ];

		if ( !item.temporary )
			continue;

		disarm ( item );
		bridge.guard.enter ( );
		inferior.points.remove_at ( static_cast < size_t > ( i ) );
		bridge.guard.leave ( );

	}

	for ( breakpoint& item : inferior.points ) {

		if ( !item.armed )
			arm ( item );

	}

}

bool debugger::trace::armed_at ( uint64_t address ) {

	for ( const breakpoint& item : inferior.points ) {

		if ( item.address == address && item.armed )
			return true;

	}

	int32_t covered = find_cover ( address );

	return covered >= 0 && inferior.cover [ static_cast < size_t > ( covered ) ].armed;

}

void debugger::trace::disarm_at ( uint64_t address ) {

	for ( breakpoint& item : inferior.points ) {

		if ( item.address == address )
			disarm ( item );

	}

}

void debugger::trace::rearm_at ( uint64_t address ) {

	for ( breakpoint& item : inferior.points ) {

		if ( item.address == address )
			arm ( item );

	}

}

void debugger::trace::strip_traps ( int32_t child ) {

	int64_t memory = open_memory ( child );

	if ( memory < 0 )
		return;

	bridge.guard.enter_shared ( );

	for ( const breakpoint& item : inferior.points ) {

		if ( item.armed )
			memory_write ( memory, item.address, &item.original, 1 );

	}

	for ( const cover_point& item : inferior.cover ) {

		if ( item.armed )
			memory_write ( memory, item.address, &item.original, 1 );

	}

	bridge.guard.leave_shared ( );
	close_memory ( memory );

}

bool debugger::trace::hardware_changed ( ) {

	return inferior.alive && ( bridge.hardware_serial != inferior.hardware_synced || inferior.image_base != inferior.hardware_base );

}

void debugger::trace::apply_hardware ( int32_t thread, bool enabled ) {

	uint64_t control = 0;

	write_debug ( thread, 7, 0 );

	if ( !enabled || !inferior.image_base )
		return;

	for ( int32_t i = 0; i < 4; i++ ) {

		const hardware_point& item = inferior.hardware [ i ];

		if ( !item.used )
			continue;

		uint64_t rw = item.kind == watch_kind::EXECUTE ? 0 : ( item.kind == watch_kind::WRITE ? 1 : 3 );
		uint64_t length = item.kind == watch_kind::EXECUTE ? 0 : ( item.length >= 8 ? 2 : ( item.length >= 4 ? 3 : ( item.length >= 2 ? 1 : 0 ) ) );

		if ( !write_debug ( thread, i, inferior.image_base + item.rva ) )
			continue;

		control |= 1ull << ( i * 2 );
		control |= rw << ( 16 + i * 4 );
		control |= length << ( 18 + i * 4 );

	}

	if ( control )
		write_debug ( thread, 7, control );

}

int32_t debugger::trace::hardware_hit ( int32_t thread ) {

	uint64_t status_bits = 0;

	if ( !read_debug ( thread, 6, status_bits ) )
		return -1;

	if ( status_bits & 15 )
		write_debug ( thread, 6, 0 );

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( ( status_bits & ( 1ull << i ) ) && inferior.hardware [ i ].used )
			return i;

	}

	return -1;

}

bool debugger::trace::executes_hardware_at ( uint64_t address ) {

	for ( const hardware_point& item : inferior.hardware ) {

		if ( item.used && item.kind == watch_kind::EXECUTE && inferior.image_base && inferior.image_base + item.rva == address )
			return true;

	}

	return false;

}

bool debugger::trace::condition_passes ( uint64_t address, int32_t thread ) {

	base::text text;

	bridge.guard.enter_shared ( );

	for ( const condition_entry& item : bridge.conditions ) {

		if ( inferior.image_base + item.rva == address )
			text.set ( item.text.get ( ) );

	}

	bridge.guard.leave_shared ( );

	if ( text.empty ( ) )
		return true;

	user_registers registers;
	uint64_t values [ 18 ] = { };
	bool valid = false;

	if ( read_registers ( thread, registers ) )
		to_snapshot ( registers, values );

	bool result = test_condition ( text.get ( ), values, inferior.wide, valid );

	return !valid || result;

}

#endif
