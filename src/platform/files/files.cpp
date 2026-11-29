#include "platform/files/files.h"

#if defined ( _WIN32 )

#include <windows.h>

int64_t platform::open_read ( const wchar_t* path ) {

	HANDLE handle = CreateFileW ( path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr );

	return handle == INVALID_HANDLE_VALUE ? no_file : reinterpret_cast < int64_t > ( handle );

}

int64_t platform::open_write ( const wchar_t* path ) {

	HANDLE handle = CreateFileW ( path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr );

	return handle == INVALID_HANDLE_VALUE ? no_file : reinterpret_cast < int64_t > ( handle );

}

int64_t platform::open_keep ( const wchar_t* path ) {

	HANDLE handle = CreateFileW ( path, GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr );

	return handle == INVALID_HANDLE_VALUE ? no_file : reinterpret_cast < int64_t > ( handle );

}

int64_t platform::file_size ( int64_t file ) {

	LARGE_INTEGER size = { };

	return GetFileSizeEx ( reinterpret_cast < HANDLE > ( file ), &size ) ? size.QuadPart : -1;

}

int64_t platform::read ( int64_t file, void* into, uint64_t size ) {

	uint64_t total = 0;

	while ( total < size ) {

		DWORD chunk = size - total > 0x40000000ull ? 0x40000000u : static_cast < DWORD > ( size - total );
		DWORD done = 0;

		if ( !ReadFile ( reinterpret_cast < HANDLE > ( file ), static_cast < uint8_t* > ( into ) + total, chunk, &done, nullptr ) )
			return total ? static_cast < int64_t > ( total ) : -1;

		if ( !done )
			break;

		total += done;

	}

	return static_cast < int64_t > ( total );

}

int64_t platform::write ( int64_t file, const void* from, uint64_t size ) {

	uint64_t total = 0;

	while ( total < size ) {

		DWORD chunk = size - total > 0x40000000ull ? 0x40000000u : static_cast < DWORD > ( size - total );
		DWORD done = 0;

		if ( !WriteFile ( reinterpret_cast < HANDLE > ( file ), static_cast < const uint8_t* > ( from ) + total, chunk, &done, nullptr ) || !done )
			return total ? static_cast < int64_t > ( total ) : -1;

		total += done;

	}

	return static_cast < int64_t > ( total );

}

int64_t platform::read_some ( int64_t file, void* into, uint32_t size ) {

	DWORD done = 0;

	if ( !ReadFile ( reinterpret_cast < HANDLE > ( file ), into, size, &done, nullptr ) )
		return -1;

	return done;

}

bool platform::flush ( int64_t file ) {

	return FlushFileBuffers ( reinterpret_cast < HANDLE > ( file ) ) != FALSE;

}

void platform::close ( int64_t file ) {

	if ( file != no_file )
		CloseHandle ( reinterpret_cast < HANDLE > ( file ) );

}

bool platform::map_file ( const wchar_t* path, bool private_copy, mapping& out ) {

	out = mapping ( );

	HANDLE handle = CreateFileW ( path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr );

	if ( handle == INVALID_HANDLE_VALUE )
		return false;

	LARGE_INTEGER length = { };

	if ( !GetFileSizeEx ( handle, &length ) || length.QuadPart <= 0 ) {

		CloseHandle ( handle );

		return false;

	}

	HANDLE section = CreateFileMappingW ( handle, nullptr, private_copy ? PAGE_WRITECOPY : PAGE_READONLY, 0, 0, nullptr );
	void* view = section ? MapViewOfFile ( section, private_copy ? FILE_MAP_COPY : FILE_MAP_READ, 0, 0, 0 ) : nullptr;

	if ( !view ) {

		if ( section )
			CloseHandle ( section );

		CloseHandle ( handle );

		return false;

	}

	out.data = static_cast < const uint8_t* > ( view );
	out.size = static_cast < uint64_t > ( length.QuadPart );
	out.file = handle;
	out.section = section;

	return true;

}

void platform::unmap_file ( mapping& item ) {

	if ( item.data )
		UnmapViewOfFile ( item.data );

	if ( item.section )
		CloseHandle ( item.section );

	if ( item.file )
		CloseHandle ( item.file );

	item = mapping ( );

}

bool platform::exists ( const wchar_t* path ) {

	return GetFileAttributesW ( path ) != INVALID_FILE_ATTRIBUTES;

}

bool platform::is_folder ( const wchar_t* path ) {

	DWORD attributes = GetFileAttributesW ( path );

	return attributes != INVALID_FILE_ATTRIBUTES && ( attributes & FILE_ATTRIBUTE_DIRECTORY );

}

bool platform::make_folder ( const wchar_t* path ) {

	return CreateDirectoryW ( path, nullptr ) || GetLastError ( ) == ERROR_ALREADY_EXISTS;

}

bool platform::remove_file ( const wchar_t* path ) {

	return DeleteFileW ( path ) != FALSE;

}

bool platform::replace_file ( const wchar_t* from, const wchar_t* to ) {

	return MoveFileExW ( from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH ) != FALSE;

}

int32_t platform::environment ( const wchar_t* name, wchar_t* out, int32_t room ) {

	DWORD length = GetEnvironmentVariableW ( name, out, static_cast < DWORD > ( room ) );

	return length >= static_cast < DWORD > ( room ) ? 0 : static_cast < int32_t > ( length );

}

int32_t platform::settings_folder ( wchar_t* out, int32_t room ) {

	int32_t length = environment ( L"APPDATA", out, room - 8 );

	if ( !length )
		return 0;

	const wchar_t* tail = L"\\Plumb";

	for ( int32_t i = 0; tail [ i ]; i++ )
		out [ length++ ] = tail [ i ];

	out [ length ] = 0;

	return length;

}

wchar_t platform::path_separator ( ) {

	return L'\\';

}

bool platform::list_folder ( const wchar_t* path, base::list < folder_entry >& out ) {

	out.clear ( );

	wchar_t pattern [ 1100 ];
	int32_t length = 0;

	for ( ; path [ length ] && length < 1090; length++ )
		pattern [ length ] = path [ length ];

	if ( length && pattern [ length - 1 ] != L'\\' && pattern [ length - 1 ] != L'/' )
		pattern [ length++ ] = L'\\';

	pattern [ length++ ] = L'*';
	pattern [ length ] = 0;

	WIN32_FIND_DATAW found = { };
	HANDLE search = FindFirstFileW ( pattern, &found );

	if ( search == INVALID_HANDLE_VALUE )
		return false;

	do {

		if ( found.cFileName [ 0 ] == L'.' && ( !found.cFileName [ 1 ] || ( found.cFileName [ 1 ] == L'.' && !found.cFileName [ 2 ] ) ) )
			continue;

		folder_entry& item = out.emplace ( );

		item.name.set ( found.cFileName );
		item.folder = ( found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) != 0;

	} while ( FindNextFileW ( search, &found ) );

	FindClose ( search );

	return true;

}

#elif defined ( __linux__ )

#include "platform/syscalls/syscalls.h"
#include "platform/process/process.h"
#include "base/utf8/utf8.h"

using namespace platform::kernel;

int64_t platform::open_read ( const wchar_t* path ) {

	char bytes [ 2048 ];

	if ( !path_bytes ( path, bytes, sizeof ( bytes ) ) )
		return no_file;

	long handle = call ( OPENAT, HERE, reinterpret_cast < long > ( bytes ), READ_ONLY | CLOSE_ON_EXEC );

	return failed ( handle ) ? no_file : handle;

}

int64_t platform::open_write ( const wchar_t* path ) {

	char bytes [ 2048 ];

	if ( !path_bytes ( path, bytes, sizeof ( bytes ) ) )
		return no_file;

	long handle = call ( OPENAT, HERE, reinterpret_cast < long > ( bytes ), WRITE_ONLY | CREATE | TRUNCATE | CLOSE_ON_EXEC, 0644 );

	return failed ( handle ) ? no_file : handle;

}

int64_t platform::open_keep ( const wchar_t* path ) {

	char bytes [ 2048 ];

	if ( !path_bytes ( path, bytes, sizeof ( bytes ) ) )
		return no_file;

	long handle = call ( OPENAT, HERE, reinterpret_cast < long > ( bytes ), WRITE_ONLY | CREATE | CLOSE_ON_EXEC, 0644 );

	return failed ( handle ) ? no_file : handle;

}

int64_t platform::file_size ( int64_t file ) {

	file_status status = { };

	if ( failed ( call ( FSTAT, static_cast < long > ( file ), reinterpret_cast < long > ( &status ) ) ) )
		return -1;

	return status.size ( );

}

int64_t platform::read ( int64_t file, void* into, uint64_t size ) {

	uint64_t total = 0;

	while ( total < size ) {

		uint64_t chunk = size - total > 0x40000000ull ? 0x40000000ull : size - total;
		long done = call ( READ, static_cast < long > ( file ), reinterpret_cast < long > ( static_cast < uint8_t* > ( into ) + total ), static_cast < long > ( chunk ) );

		if ( done == -4 )
			continue;

		if ( failed ( done ) )
			return total ? static_cast < int64_t > ( total ) : -1;

		if ( !done )
			break;

		total += static_cast < uint64_t > ( done );

	}

	return static_cast < int64_t > ( total );

}

int64_t platform::write ( int64_t file, const void* from, uint64_t size ) {

	uint64_t total = 0;

	while ( total < size ) {

		uint64_t chunk = size - total > 0x40000000ull ? 0x40000000ull : size - total;
		long done = call ( WRITE, static_cast < long > ( file ), reinterpret_cast < long > ( static_cast < const uint8_t* > ( from ) + total ), static_cast < long > ( chunk ) );

		if ( done == -4 )
			continue;

		if ( failed ( done ) || !done )
			return total ? static_cast < int64_t > ( total ) : -1;

		total += static_cast < uint64_t > ( done );

	}

	return static_cast < int64_t > ( total );

}

int64_t platform::read_some ( int64_t file, void* into, uint32_t size ) {

	while ( true ) {

		long done = call ( READ, static_cast < long > ( file ), reinterpret_cast < long > ( into ), static_cast < long > ( size ) );

		if ( done != -4 )
			return failed ( done ) ? -1 : done;

	}

}

bool platform::flush ( int64_t file ) {

	return !failed ( call ( FSYNC, static_cast < long > ( file ) ) );

}

void platform::close ( int64_t file ) {

	if ( file != no_file )
		call ( CLOSE, static_cast < long > ( file ) );

}

bool platform::map_file ( const wchar_t* path, bool private_copy, mapping& out ) {

	out = mapping ( );

	int64_t handle = open_read ( path );

	if ( handle == no_file )
		return false;

	int64_t size = file_size ( handle );

	if ( size <= 0 ) {

		close ( handle );

		return false;

	}

	long view = call ( MMAP, 0, static_cast < long > ( size ), PROTECT_READ | ( private_copy ? PROTECT_WRITE : 0 ), MAP_PRIVATE, static_cast < long > ( handle ), 0 );

	close ( handle );

	if ( failed ( view ) )
		return false;

	out.data = reinterpret_cast < const uint8_t* > ( view );
	out.size = static_cast < uint64_t > ( size );

	return true;

}

void platform::unmap_file ( mapping& item ) {

	if ( item.data )
		call ( MUNMAP, reinterpret_cast < long > ( item.data ), static_cast < long > ( item.size ) );

	item = mapping ( );

}

bool platform::exists ( const wchar_t* path ) {

	char bytes [ 2048 ];
	file_status status = { };

	return path_bytes ( path, bytes, sizeof ( bytes ) ) && !failed ( call ( STATAT, HERE, reinterpret_cast < long > ( bytes ), reinterpret_cast < long > ( &status ), 0 ) );

}

bool platform::is_folder ( const wchar_t* path ) {

	char bytes [ 2048 ];
	file_status status = { };

	return path_bytes ( path, bytes, sizeof ( bytes ) ) && !failed ( call ( STATAT, HERE, reinterpret_cast < long > ( bytes ), reinterpret_cast < long > ( &status ), 0 ) ) && status.directory ( );

}

bool platform::make_folder ( const wchar_t* path ) {

	char bytes [ 2048 ];

	if ( !path_bytes ( path, bytes, sizeof ( bytes ) ) )
		return false;

	long result = call ( MKDIRAT, HERE, reinterpret_cast < long > ( bytes ), 0755 );

	return !failed ( result ) || result == -17;

}

bool platform::remove_file ( const wchar_t* path ) {

	char bytes [ 2048 ];

	return path_bytes ( path, bytes, sizeof ( bytes ) ) && !failed ( call ( UNLINKAT, HERE, reinterpret_cast < long > ( bytes ), 0 ) );

}

bool platform::replace_file ( const wchar_t* from, const wchar_t* to ) {

	char source [ 2048 ];
	char target [ 2048 ];

	return path_bytes ( from, source, sizeof ( source ) ) && path_bytes ( to, target, sizeof ( target ) ) && !failed ( call ( RENAMEAT, HERE, reinterpret_cast < long > ( source ), HERE, reinterpret_cast < long > ( target ) ) );

}

int32_t platform::environment ( const wchar_t* name, wchar_t* out, int32_t room ) {

	char key [ 256 ];
	int32_t key_length = base::utf8_from_wide ( name, -1, key, sizeof ( key ) ) - 1;
	char** block = environment_block ( );

	if ( key_length <= 0 || !block )
		return 0;

	for ( char** entry = block; *entry; entry++ ) {

		const char* text = *entry;
		int32_t i = 0;

		while ( i < key_length && text [ i ] == key [ i ] )
			i++;

		if ( i != key_length || text [ i ] != '=' )
			continue;

		int32_t made = base::wide_from_utf8 ( text + i + 1, -1, out, room );

		if ( made <= 0 || out [ made - 1 ] != 0 )
			return 0;

		return made - 1;

	}

	return 0;

}

int32_t platform::settings_folder ( wchar_t* out, int32_t room ) {

	int32_t length = environment ( L"XDG_CONFIG_HOME", out, room - 16 );
	const wchar_t* tail = L"/plumb";

	if ( !length ) {

		length = environment ( L"HOME", out, room - 24 );

		if ( !length )
			return 0;

		tail = L"/.config/plumb";

		const wchar_t* config = L"/.config";
		int32_t mark = length;

		for ( int32_t i = 0; config [ i ]; i++ )
			out [ mark++ ] = config [ i ];

		out [ mark ] = 0;
		make_folder ( out );

	}

	for ( int32_t i = 0; tail [ i ]; i++ )
		out [ length++ ] = tail [ i ];

	out [ length ] = 0;

	return length;

}

wchar_t platform::path_separator ( ) {

	return L'/';

}

bool platform::list_folder ( const wchar_t* path, base::list < folder_entry >& out ) {

	out.clear ( );

	char bytes [ 2048 ];

	if ( !path_bytes ( path, bytes, sizeof ( bytes ) ) )
		return false;

	long handle = call ( OPENAT, HERE, reinterpret_cast < long > ( bytes ), READ_ONLY | 0x10000 | CLOSE_ON_EXEC );

	if ( failed ( handle ) )
		return false;

	alignas ( 8 ) char entries [ 8192 ];

	while ( true ) {

		long got = call ( LIST, handle, reinterpret_cast < long > ( entries ), sizeof ( entries ) );

		if ( got <= 0 )
			break;

		for ( long at = 0; at < got; ) {

			uint16_t record = *reinterpret_cast < const uint16_t* > ( entries + at + 16 );
			uint8_t kind = static_cast < uint8_t > ( entries [ at + 18 ] );
			const char* name = entries + at + 19;

			at += record;

			if ( name [ 0 ] == '.' && ( !name [ 1 ] || ( name [ 1 ] == '.' && !name [ 2 ] ) ) )
				continue;

			wchar_t wide [ 512 ];

			if ( base::wide_from_utf8 ( name, -1, wide, 512 ) <= 0 )
				continue;

			folder_entry& item = out.emplace ( );

			item.name.set ( wide );
			item.folder = kind == 4;

		}

	}

	call ( CLOSE, handle );

	return true;

}

#endif
