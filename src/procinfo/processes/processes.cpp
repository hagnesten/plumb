#include "procinfo/processes/processes.h"
#include "procinfo/native/native.h"

bool procinfo::find_process ( const base::list < process_row >& rows, uint32_t id, process_row& out ) {

	for ( const process_row& item : rows ) {

		if ( item.id == id ) {

			out = item;

			return true;

		}

	}

	return false;

}

#if defined ( _WIN32 )

int32_t procinfo::list_processes ( base::list < process_row >& out, bool details ) {

	out.clear ( );

	base::list < uint8_t > snapshot;

	if ( !system_query ( 5, snapshot ) )
		return 0;

	uint64_t at = 0;
	uint64_t total = static_cast < uint64_t > ( snapshot.count ( ) );

	while ( at + system_process_size <= total ) {

		const uint8_t* entry = snapshot.data ( ) + at;
		uint32_t next = 0;
		uint32_t threads = 0;
		uint16_t name_length = 0;
		const wchar_t* name = nullptr;
		uint64_t id = 0;
		uint64_t parent = 0;
		uint64_t working = 0;

		__builtin_memcpy ( &next, entry, 4 );
		__builtin_memcpy ( &threads, entry + 4, 4 );
		__builtin_memcpy ( &name_length, entry + 0x38, 2 );
		__builtin_memcpy ( &name, entry + 0x40, 8 );
		__builtin_memcpy ( &id, entry + 0x50, 8 );
		__builtin_memcpy ( &parent, entry + 0x58, 8 );
		__builtin_memcpy ( &working, entry + 0x90, 8 );

		process_row& made = out.emplace ( );
		wchar_t text [ 260 ];
		int32_t length = name ? name_length / 2 : 0;

		for ( int32_t i = 0; i < length && i < 259; i++ )
			text [ i ] = name [ i ];

		text [ length < 259 ? length : 259 ] = 0;
		made.id = static_cast < uint32_t > ( id );
		made.parent = static_cast < uint32_t > ( parent );
		made.threads = static_cast < int32_t > ( threads );
		made.memory = working;
		made.name.set ( id ? ( length ? text : L"?" ) : L"System Idle Process" );

		if ( details && id > 4 ) {

			process_path ( made.id, made.path );
			made.bits = process_bits ( made.id );

		}

		if ( !next )
			break;

		at += next;

	}

	return out.count ( );

}

#elif defined ( __linux__ )

#include "procinfo/native/native.h"

int32_t procinfo::list_processes ( base::list < process_row >& out, bool details ) {

	out.clear ( );

	base::list < base::text > names;

	list_directory ( "/proc", names );

	for ( const base::text& name : names ) {

		uint32_t id = 0;
		bool number = !name.empty ( );

		for ( const wchar_t* c = name.get ( ); *c; c++ ) {

			if ( *c < L'0' || *c > L'9' ) {

				number = false;

				break;

			}

			id = id * 10 + static_cast < uint32_t > ( *c - L'0' );

		}

		if ( !number )
			continue;

		char path [ 64 ];
		base::list < char > stat;

		proc_path ( id, "stat", path, 64 );

		if ( !read_file ( path, stat ) )
			continue;

		process_row& made = out.emplace ( );
		const char* text = stat.data ( );
		const char* open = text;
		const char* close = text;

		for ( const char* c = text; *c; c++ ) {

			if ( *c == '(' && open == text )
				open = c;

			if ( *c == ')' )
				close = c;

		}

		wchar_t wide [ 64 ];
		int32_t k = 0;

		for ( const char* c = open + 1; c < close && k < 63; c++ )
			wide [ k++ ] = static_cast < wchar_t > ( static_cast < uint8_t > ( *c ) );

		wide [ k ] = 0;
		made.id = id;
		made.name.set ( wide );

		int32_t field = 3;
		int64_t number_value = 0;

		for ( const char* c = close + 2; *c && field <= 24; c++ ) {

			if ( *c == ' ' ) {

				if ( field == 4 )
					made.parent = static_cast < uint32_t > ( number_value );
				else if ( field == 20 )
					made.threads = static_cast < int32_t > ( number_value );
				else if ( field == 24 )
					made.memory = static_cast < uint64_t > ( number_value ) * 4096;

				number_value = 0;
				field++;

				continue;

			}

			if ( *c >= '0' && *c <= '9' )
				number_value = number_value * 10 + ( *c - '0' );

		}

		if ( details ) {

			process_path ( id, made.path );
			made.bits = process_bits ( id );

		}

	}

	return out.count ( );

}

#endif
