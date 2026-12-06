#include "debugger/taps/writers/writers.h"

#if defined ( _WIN32 )

#include "debugger/core/state/state.h"
#include "debugger/target/memory/memory.h"
#include <windows.h>

base::list < debugger::tap_writer > debugger::tap_writers;

debugger::tap_info debugger::tap_current;

bool debugger::start_tap ( uint64_t address, int32_t size, bool reads ) {

	if ( !process || !image_base )
		return false;

	int32_t length = 8;

	while ( length > 1 && ( ( address % static_cast < uint64_t > ( length ) ) || length > size ) )
		length >>= 1;

	int32_t slot = -1;

	AcquireSRWLockExclusive ( &lock );

	for ( int32_t i = 0; i < 4 && slot < 0; i++ ) {

		if ( hardware_wanted [ i ].tap && tap_current.active )
			slot = i;
		else if ( !hardware_wanted [ i ].used )
			slot = i;

	}

	if ( slot >= 0 ) {

		hardware_wanted [ slot ].rva = address - image_base;
		hardware_wanted [ slot ].kind = reads ? watch_kind::ACCESS : watch_kind::WRITE;
		hardware_wanted [ slot ].length = length;
		hardware_wanted [ slot ].used = true;
		hardware_wanted [ slot ].tap = true;

		tap_writers.clear ( );

		tap_current = tap_info ( );
		tap_current.active = true;
		tap_current.address = address;
		tap_current.size = length;
		tap_current.reads = reads;
		tap_current.slot = slot;

	}

	ReleaseSRWLockExclusive ( &lock );

	if ( slot < 0 )
		return false;

	InterlockedIncrement ( &hardware_serial );

	if ( wake )
		SetEvent ( wake );

	return true;

}

void debugger::stop_tap ( ) {

	AcquireSRWLockExclusive ( &lock );

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( hardware_wanted [ i ].tap )
			hardware_wanted [ i ] = hardware_point ( );

	}

	tap_current.active = false;
	tap_current.slot = -1;

	ReleaseSRWLockExclusive ( &lock );
	InterlockedIncrement ( &hardware_serial );

	if ( wake )
		SetEvent ( wake );

}

void debugger::record_tap ( HANDLE thread ) {

	CONTEXT context = { };

	context.ContextFlags = CONTEXT_FULL;

	if ( !wide_target || !GetThreadContext ( thread, &context ) )
		return;

	uint64_t registers [ 16 ];

	__builtin_memcpy ( registers, &context.Rax, sizeof ( registers ) );

	uint8_t before [ 15 ] = { };
	int32_t available = 15;

	while ( available > 0 && !read_memory ( context.Rip - static_cast < uint64_t > ( available ), before + 15 - available, static_cast < size_t > ( available ) ) )
		available--;

	tap_finding finding;
	uint64_t address = tap_current.address;
	int32_t size = tap_current.size;
	bool found = find_accessor ( before + 15 - available, available, context.Rip, registers, address, size, !tap_current.reads, finding );
	uint64_t value = 0;

	read_memory ( address, &value, static_cast < size_t > ( size > 8 ? 8 : size ) );
	AcquireSRWLockExclusive ( &lock );

	tap_current.hits++;

	if ( !found )
		tap_current.unknown++;
	else {

		tap_writer* slot = nullptr;

		for ( tap_writer& item : tap_writers ) {

			if ( item.pc == finding.pc ) {

				slot = &item;

				break;

			}

		}

		if ( !slot && tap_writers.count ( ) < tap_writer_limit ) {

			slot = &tap_writers.emplace ( );

			slot->pc = finding.pc;
			slot->length = finding.length;
			slot->first_value = value;
			__builtin_memcpy ( slot->bytes, finding.bytes, tap_bytes );

		}

		if ( slot ) {

			if ( finding.wrote )
				slot->writes++;
			else
				slot->reads++;

			slot->value = value;
			slot->flags = context.EFlags;
			slot->thread = GetThreadId ( thread );
			slot->verified = finding.verified;
			slot->inferred = finding.inferred;
			__builtin_memcpy ( slot->registers, registers, sizeof ( registers ) );

		}

	}

	ReleaseSRWLockExclusive ( &lock );

}

debugger::tap_info debugger::read_tap ( base::list < tap_writer >& out ) {

	AcquireSRWLockShared ( &lock );
	out.clear ( );

	for ( const tap_writer& item : tap_writers )
		out.push ( item );

	tap_info info = tap_current;

	ReleaseSRWLockShared ( &lock );

	return info;

}

#else

base::list < debugger::tap_writer > debugger::tap_writers;

debugger::tap_info debugger::tap_current;

bool debugger::start_tap ( uint64_t address, int32_t size, bool reads ) {

	return false;

}

void debugger::stop_tap ( ) {

	tap_current.active = false;

}

void debugger::record_tap ( void* thread ) {

}

debugger::tap_info debugger::read_tap ( base::list < tap_writer >& out ) {

	out.clear ( );

	return tap_current;

}

#endif