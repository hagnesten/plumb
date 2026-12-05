#include "procinfo/handles/handles.h"
#include "procinfo/native/native.h"
#include "base/strings/strings.h"

#if defined ( _WIN32 )

#include <windows.h>

int32_t procinfo::list_handles ( uint32_t id, base::list < handle_row >& out ) {

	out.clear ( );

	base::list < uint8_t > table;

	if ( !system_query ( 64, table ) || table.count ( ) < 16 )
		return 0;

	uint64_t count = 0;

	__builtin_memcpy ( &count, table.data ( ), 8 );

	HANDLE process = static_cast < HANDLE > ( open_target ( id, true ) );
	base::list < uint16_t > known_index;
	base::list < base::text > known_name;
	uint8_t buffer [ 4096 ];

	for ( uint64_t i = 0; i < count && 16 + ( i + 1 ) * handle_entry_size <= static_cast < uint64_t > ( table.count ( ) ) && out.count ( ) < handle_limit; i++ ) {

		const uint8_t* entry = table.data ( ) + 16 + i * handle_entry_size;
		uint64_t owner = 0;
		uint64_t value = 0;
		uint32_t access = 0;
		uint16_t type_index = 0;

		__builtin_memcpy ( &owner, entry + 8, 8 );

		if ( owner != id )
			continue;

		__builtin_memcpy ( &value, entry + 0x10, 8 );
		__builtin_memcpy ( &access, entry + 0x18, 4 );
		__builtin_memcpy ( &type_index, entry + 0x1E, 2 );

		handle_row& made = out.emplace ( );

		made.value = value;
		made.access = access;

		HANDLE copy = nullptr;

		if ( process && !DuplicateHandle ( process, reinterpret_cast < HANDLE > ( value ), GetCurrentProcess ( ), &copy, 0, FALSE, DUPLICATE_SAME_ACCESS ) )
			copy = nullptr;

		int32_t known = -1;

		for ( int32_t k = 0; k < known_index.count ( ); k++ ) {

			if ( known_index [ static_cast < size_t > ( k ) ] == type_index )
				known = k;

		}

		if ( known < 0 && copy && native.query_object ) {

			uint32_t written = 0;

			if ( native.query_object ( copy, 2, buffer, sizeof ( buffer ), &written ) >= 0 ) {

				uint16_t length = 0;
				const wchar_t* text = nullptr;

				__builtin_memcpy ( &length, buffer, 2 );
				__builtin_memcpy ( &text, buffer + 8, 8 );

				wchar_t name [ 128 ];
				int32_t k = 0;

				for ( ; text && k < length / 2 && k < 127; k++ )
					name [ k ] = text [ k ];

				name [ k ] = 0;
				known_index.push ( type_index );
				known_name.emplace ( ).set ( name );
				known = known_index.count ( ) - 1;

			}

		}

		if ( known >= 0 )
			made.type.set ( known_name [ static_cast < size_t > ( known ) ].get ( ) );
		else {

			base::writer label;

			label.add ( L"Type " ).number ( type_index );
			made.type.set ( label.text ( ) );

		}

		if ( !copy )
			continue;

		const wchar_t* type = made.type.get ( );

		if ( base::same_text ( type, L"Process" ) ) {

			base::writer label;

			label.add ( L"Process " ).number ( GetProcessId ( copy ) );
			made.name.set ( label.text ( ) );

		} else if ( base::same_text ( type, L"Thread" ) ) {

			base::writer label;

			label.add ( L"Thread " ).number ( GetThreadId ( copy ) );
			made.name.set ( label.text ( ) );

		} else if ( base::same_text ( type, L"File" ) ) {

			if ( GetFileType ( copy ) == FILE_TYPE_DISK ) {

				wchar_t path [ 600 ];
				DWORD length = GetFinalPathNameByHandleW ( copy, path, 600, 0 );

				if ( length && length < 600 )
					made.name.set ( path [ 0 ] == L'\\' && path [ 1 ] == L'\\' && path [ 2 ] == L'?' && path [ 3 ] == L'\\' ? path + 4 : path );

			}

		} else if ( native.query_object && !base::same_text ( type, L"EtwRegistration" ) ) {

			uint32_t written = 0;

			if ( native.query_object ( copy, 1, buffer, sizeof ( buffer ), &written ) >= 0 ) {

				uint16_t length = 0;
				const wchar_t* text = nullptr;

				__builtin_memcpy ( &length, buffer, 2 );
				__builtin_memcpy ( &text, buffer + 8, 8 );

				if ( text && length ) {

					wchar_t name [ 600 ];
					int32_t k = 0;

					for ( ; k < length / 2 && k < 599; k++ )
						name [ k ] = text [ k ];

					name [ k ] = 0;
					made.name.set ( name );

				}

			}

		}

		CloseHandle ( copy );

	}

	close_target ( process );

	return out.count ( );

}

#elif defined ( __linux__ )

int32_t procinfo::list_handles ( uint32_t id, base::list < handle_row >& out ) {

	out.clear ( );

	char path [ 96 ];
	base::list < base::text > names;

	proc_path ( id, "fd", path, 96 );
	list_directory ( path, names );

	for ( const base::text& name : names ) {

		uint64_t fd = 0;

		for ( const wchar_t* c = name.get ( ); *c >= L'0' && *c <= L'9'; c++ )
			fd = fd * 10 + static_cast < uint64_t > ( *c - L'0' );

		char leaf [ 32 ];
		char link [ 96 ];
		int32_t length = 0;

		for ( const char* at = "fd/"; *at; at++ )
			leaf [ length++ ] = *at;

		for ( const wchar_t* c = name.get ( ); *c && length < 30; c++ )
			leaf [ length++ ] = static_cast < char > ( *c );

		leaf [ length ] = 0;
		proc_path ( id, leaf, link, 96 );

		handle_row& made = out.emplace ( );
		base::text target;

		made.value = fd;
		read_link ( link, target );
		made.name.set ( target.get ( ) );

		const wchar_t* text = target.get ( );

		if ( base::starts_with ( text, target.size ( ), L"socket:" ) )
			made.type.set ( L"Socket" );
		else if ( base::starts_with ( text, target.size ( ), L"pipe:" ) )
			made.type.set ( L"Pipe" );
		else if ( base::starts_with ( text, target.size ( ), L"anon_inode:" ) )
			made.type.set ( L"Event" );
		else
			made.type.set ( L"File" );

	}

	return out.count ( );

}

#endif
