#include "procinfo/threads/threads.h"
#include "procinfo/native/native.h"
#include "procinfo/processes/processes.h"

#if defined ( _WIN32 )

#include <windows.h>

int32_t procinfo::list_threads ( uint32_t id, base::list < thread_row >& out ) {

	out.clear ( );

	base::list < uint8_t > snapshot;

	if ( !system_query ( 5, snapshot ) )
		return 0;

	void* process = open_target ( id, false );
	int32_t bits = process_bits ( id );
	uint64_t at = 0;
	uint64_t total = static_cast < uint64_t > ( snapshot.count ( ) );

	while ( at + system_process_size <= total ) {

		const uint8_t* entry = snapshot.data ( ) + at;
		uint32_t next = 0;
		uint32_t threads = 0;
		uint64_t owner = 0;

		__builtin_memcpy ( &next, entry, 4 );
		__builtin_memcpy ( &threads, entry + 4, 4 );
		__builtin_memcpy ( &owner, entry + 0x50, 8 );

		if ( owner == id ) {

			for ( uint32_t t = 0; t < threads && at + system_process_size + ( t + 1 ) * system_thread_size <= total; t++ ) {

				const uint8_t* item = entry + system_process_size + t * system_thread_size;
				thread_row& made = out.emplace ( );
				uint64_t start = 0;
				uint64_t tid = 0;
				int32_t priority = 0;
				uint32_t switches = 0;
				uint32_t state = 0;
				uint32_t reason = 0;

				__builtin_memcpy ( &start, item + 0x20, 8 );
				__builtin_memcpy ( &tid, item + 0x30, 8 );
				__builtin_memcpy ( &priority, item + 0x38, 4 );
				__builtin_memcpy ( &switches, item + 0x40, 4 );
				__builtin_memcpy ( &state, item + 0x44, 4 );
				__builtin_memcpy ( &reason, item + 0x48, 4 );

				made.id = static_cast < uint32_t > ( tid );
				made.start = start;
				made.priority = priority;
				made.switches = switches;
				made.state.set ( thread_state_name ( state, reason ) );

				HANDLE thread = OpenThread ( THREAD_QUERY_INFORMATION, FALSE, made.id );

				if ( !thread )
					thread = OpenThread ( THREAD_QUERY_LIMITED_INFORMATION, FALSE, made.id );

				if ( thread && native.query_thread ) {

					uint64_t win32_start = 0;
					uint8_t basic [ 0x30 ] = { };

					if ( native.query_thread ( thread, 9, &win32_start, 8, nullptr ) >= 0 && win32_start )
						made.start = win32_start;

					if ( native.query_thread ( thread, 0, basic, sizeof ( basic ), nullptr ) >= 0 )
						__builtin_memcpy ( &made.teb, basic + 8, 8 );

				}

				if ( thread )
					CloseHandle ( thread );

				if ( made.teb && process ) {

					if ( bits == 32 ) {

						uint32_t limits [ 2 ] = { };

						if ( read_target ( process, made.teb + 0x2000 + 4, limits, 8 ) ) {

							made.stack_base = limits [ 0 ];
							made.stack_limit = limits [ 1 ];

						}

					} else {

						uint64_t limits [ 2 ] = { };

						if ( read_target ( process, made.teb + 8, limits, 16 ) ) {

							made.stack_base = limits [ 0 ];
							made.stack_limit = limits [ 1 ];

						}

					}

				}

			}

			break;

		}

		if ( !next )
			break;

		at += next;

	}

	close_target ( process );

	return out.count ( );

}

#elif defined ( __linux__ )

int32_t procinfo::list_threads ( uint32_t id, base::list < thread_row >& out ) {

	out.clear ( );

	char path [ 96 ];
	base::list < base::text > names;

	proc_path ( id, "task", path, 96 );
	list_directory ( path, names );

	for ( const base::text& name : names ) {

		uint32_t tid = 0;

		for ( const wchar_t* c = name.get ( ); *c >= L'0' && *c <= L'9'; c++ )
			tid = tid * 10 + static_cast < uint32_t > ( *c - L'0' );

		if ( !tid )
			continue;

		char leaf [ 48 ];
		int32_t length = 0;
		char digits [ 12 ];
		int32_t count = 0;
		uint32_t value = tid;

		for ( const char* at = "task/"; *at; at++ )
			leaf [ length++ ] = *at;

		do {

			digits [ count++ ] = static_cast < char > ( '0' + value % 10 );
			value /= 10;

		} while ( value );

		while ( count )
			leaf [ length++ ] = digits [ --count ];

		for ( const char* at = "/stat"; *at; at++ )
			leaf [ length++ ] = *at;

		leaf [ length ] = 0;
		proc_path ( id, leaf, path, 96 );

		base::list < char > stat;

		if ( !read_file ( path, stat ) )
			continue;

		thread_row& made = out.emplace ( );
		const char* close = stat.data ( );

		for ( const char* c = stat.data ( ); *c; c++ ) {

			if ( *c == ')' )
				close = c;

		}

		char state = close [ 1 ] ? close [ 2 ] : '?';

		made.id = tid;
		made.state.set ( state == 'R' ? L"Running" : ( state == 'S' ? L"Sleeping" : ( state == 'D' ? L"Waiting: disk" : ( state == 'T' || state == 't' ? L"Stopped" : ( state == 'Z' ? L"Zombie" : L"Unknown" ) ) ) ) );

		int32_t field = 3;
		int64_t number = 0;
		bool negative = false;

		for ( const char* c = close + 2; *c && field <= 29; c++ ) {

			if ( *c == ' ' ) {

				if ( field == 18 )
					made.priority = static_cast < int32_t > ( negative ? -number : number );
				else if ( field == 28 )
					made.stack_base = static_cast < uint64_t > ( number );

				number = 0;
				negative = false;
				field++;

				continue;

			}

			if ( *c == '-' )
				negative = true;
			else if ( *c >= '0' && *c <= '9' )
				number = number * 10 + ( *c - '0' );

		}

	}

	return out.count ( );

}

#endif
