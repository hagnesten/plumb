#include "gauge/process/process.h"
#include "base/strings/strings.h"

#if defined ( _WIN32 )

#include <windows.h>
#include <tlhelp32.h>

int32_t gauge::list_processes ( base::list < process_entry >& out ) {

	out.clear ( );

	HANDLE snap = CreateToolhelp32Snapshot ( TH32CS_SNAPPROCESS, 0 );

	if ( snap == INVALID_HANDLE_VALUE )
		return 0;

	PROCESSENTRY32W item = { };

	item.dwSize = sizeof ( item );

	for ( BOOL more = Process32FirstW ( snap, &item ); more; more = Process32NextW ( snap, &item ) ) {

		if ( !item.th32ProcessID )
			continue;

		process_entry& made = out.emplace ( );

		made.id = item.th32ProcessID;
		made.name.set ( item.szExeFile );

	}

	CloseHandle ( snap );

	return out.count ( );

}

bool gauge::open_process ( process_handle& target, uint32_t id, const wchar_t* name ) {

	close_process ( target );

	HANDLE handle = OpenProcess ( PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION, FALSE, id );

	if ( !handle )
		handle = OpenProcess ( PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, id );

	if ( !handle )
		return false;

	BOOL emulated = FALSE;

	IsWow64Process ( handle, &emulated );
	target.handle = handle;
	target.id = id;
	target.wide = !emulated;
	target.name.set ( name ? name : L"" );

	return true;

}

void gauge::close_process ( process_handle& target ) {

	if ( target.handle )
		CloseHandle ( static_cast < HANDLE > ( target.handle ) );

	target.handle = nullptr;
	target.id = 0;

}

bool gauge::process_open ( const process_handle& target ) {

	return target.handle != nullptr;

}

bool gauge::process_alive ( const process_handle& target ) {

	DWORD code = 0;

	return target.handle && GetExitCodeProcess ( static_cast < HANDLE > ( target.handle ), &code ) && code == STILL_ACTIVE;

}

int32_t gauge::process_regions ( void* context, base::list < region >& out ) {

	process_handle& target = *static_cast < process_handle* > ( context );
	uint64_t at = 0;

	out.clear ( );

	for ( int32_t guard = 0; guard < 400000; guard++ ) {

		MEMORY_BASIC_INFORMATION info = { };

		if ( !VirtualQueryEx ( static_cast < HANDLE > ( target.handle ), reinterpret_cast < void* > ( at ), &info, sizeof ( info ) ) )
			break;

		uint64_t base = reinterpret_cast < uint64_t > ( info.BaseAddress );
		uint64_t size = static_cast < uint64_t > ( info.RegionSize );
		DWORD protect = info.Protect & 0xFF;

		if ( info.State == MEM_COMMIT && !( info.Protect & PAGE_GUARD ) && protect != PAGE_NOACCESS && protect != 0 ) {

			region& item = out.emplace ( );

			item.base = base;
			item.size = size;
			item.writable = protect == PAGE_READWRITE || protect == PAGE_WRITECOPY || protect == PAGE_EXECUTE_READWRITE || protect == PAGE_EXECUTE_WRITECOPY;
			item.executable = protect == PAGE_EXECUTE || protect == PAGE_EXECUTE_READ || protect == PAGE_EXECUTE_READWRITE || protect == PAGE_EXECUTE_WRITECOPY;
			item.image = info.Type == MEM_IMAGE;

		}

		if ( base + size <= at || !size )
			break;

		at = base + size;

	}

	return out.count ( );

}

bool gauge::process_read ( void* context, uint64_t address, void* out, size_t size ) {

	process_handle& target = *static_cast < process_handle* > ( context );
	SIZE_T done = 0;

	return ReadProcessMemory ( static_cast < HANDLE > ( target.handle ), reinterpret_cast < const void* > ( address ), out, size, &done ) && done == size;

}

bool gauge::process_write ( void* context, uint64_t address, const void* data, size_t size ) {

	process_handle& target = *static_cast < process_handle* > ( context );
	HANDLE handle = static_cast < HANDLE > ( target.handle );
	void* at = reinterpret_cast < void* > ( address );
	SIZE_T done = 0;

	if ( WriteProcessMemory ( handle, at, data, size, &done ) && done == size )
		return true;

	DWORD old = 0;

	if ( !VirtualProtectEx ( handle, at, size, PAGE_EXECUTE_READWRITE, &old ) )
		return false;

	bool ok = WriteProcessMemory ( handle, at, data, size, &done ) && done == size;

	VirtualProtectEx ( handle, at, size, old, &old );

	return ok;

}

int32_t gauge::process_modules ( void* context, base::list < module_span >& out ) {

	process_handle& target = *static_cast < process_handle* > ( context );

	out.clear ( );

	HANDLE snap = CreateToolhelp32Snapshot ( TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, target.id );

	if ( snap == INVALID_HANDLE_VALUE )
		return 0;

	MODULEENTRY32W item = { };

	item.dwSize = sizeof ( item );

	for ( BOOL more = Module32FirstW ( snap, &item ); more; more = Module32NextW ( snap, &item ) ) {

		module_span& span = out.emplace ( );

		span.name.set ( item.szModule );
		span.base = reinterpret_cast < uint64_t > ( item.modBaseAddr );
		span.size = item.modBaseSize;

	}

	CloseHandle ( snap );

	return out.count ( );

}

#elif defined ( __linux__ )

#include "platform/syscalls/syscalls.h"

bool gauge::read_proc_file ( uint32_t id, const char* leaf, base::list < char >& out ) {

	char path [ 64 ];
	char digits [ 12 ];
	int32_t length = 0;
	int32_t count = 0;
	uint32_t value = id;

	do {

		digits [ count++ ] = static_cast < char > ( '0' + value % 10 );
		value /= 10;

	} while ( value );

	for ( const char* at = "/proc/"; *at; at++ )
		path [ length++ ] = *at;

	while ( count )
		path [ length++ ] = digits [ --count ];

	path [ length++ ] = '/';

	for ( ; *leaf && length < 62; leaf++ )
		path [ length++ ] = *leaf;

	path [ length ] = 0;
	out.clear ( );

	long file = platform::kernel::call ( platform::kernel::OPENAT, platform::kernel::HERE, reinterpret_cast < long > ( path ), platform::kernel::READ_ONLY | platform::kernel::CLOSE_ON_EXEC );

	if ( file < 0 )
		return false;

	char buffer [ 4096 ];

	for ( ;; ) {

		long got = platform::kernel::call ( platform::kernel::READ, file, reinterpret_cast < long > ( buffer ), sizeof ( buffer ) );

		if ( got <= 0 )
			break;

		for ( long i = 0; i < got; i++ )
			out.push ( buffer [ i ] );

	}

	platform::kernel::call ( platform::kernel::CLOSE, file );
	out.push ( 0 );

	return true;

}

uint64_t gauge::parse_hex_field ( const char*& at ) {

	uint64_t value = 0;

	for ( ;; at++ ) {

		char c = *at;
		int32_t digit = c >= '0' && c <= '9' ? c - '0' : ( c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1 );

		if ( digit < 0 )
			break;

		value = ( value << 4 ) | static_cast < uint64_t > ( digit );

	}

	return value;

}

int32_t gauge::list_processes ( base::list < process_entry >& out ) {

	out.clear ( );

	long folder = platform::kernel::call ( platform::kernel::OPENAT, platform::kernel::HERE, reinterpret_cast < long > ( "/proc" ), platform::kernel::READ_ONLY | 0x10000 | platform::kernel::CLOSE_ON_EXEC );

	if ( folder < 0 )
		return 0;

	char buffer [ 8192 ];
	base::list < char > comm;

	for ( ;; ) {

		long got = platform::kernel::call ( platform::kernel::LIST, folder, reinterpret_cast < long > ( buffer ), sizeof ( buffer ) );

		if ( got <= 0 )
			break;

		for ( long at = 0; at < got; ) {

			uint16_t record = 0;

			__builtin_memcpy ( &record, buffer + at + 16, 2 );

			const char* name = buffer + at + 19;
			uint32_t id = 0;
			bool number = *name != 0;

			for ( const char* c = name; *c; c++ ) {

				if ( *c < '0' || *c > '9' ) {

					number = false;

					break;

				}

				id = id * 10 + static_cast < uint32_t > ( *c - '0' );

			}

			if ( number && read_proc_file ( id, "comm", comm ) ) {

				process_entry& made = out.emplace ( );
				wchar_t wide [ 64 ];
				int32_t k = 0;

				for ( ; comm [ static_cast < size_t > ( k ) ] && comm [ static_cast < size_t > ( k ) ] != '\n' && k < 63; k++ )
					wide [ k ] = static_cast < wchar_t > ( static_cast < uint8_t > ( comm [ static_cast < size_t > ( k ) ] ) );

				wide [ k ] = 0;
				made.id = id;
				made.name.set ( wide );

			}

			at += record ? record : got;

		}

	}

	platform::kernel::call ( platform::kernel::CLOSE, folder );

	return out.count ( );

}

bool gauge::open_process ( process_handle& target, uint32_t id, const wchar_t* name ) {

	base::list < char > maps;

	close_process ( target );

	if ( !read_proc_file ( id, "maps", maps ) || maps.count ( ) <= 1 )
		return false;

	target.id = id;
	target.handle = reinterpret_cast < void* > ( static_cast < uintptr_t > ( id ) );
	target.wide = true;
	target.name.set ( name ? name : L"" );

	return true;

}

void gauge::close_process ( process_handle& target ) {

	target.handle = nullptr;
	target.id = 0;

}

bool gauge::process_open ( const process_handle& target ) {

	return target.handle != nullptr;

}

bool gauge::process_alive ( const process_handle& target ) {

	base::list < char > status;

	return target.id && read_proc_file ( target.id, "stat", status );

}

int32_t gauge::process_regions ( void* context, base::list < region >& out ) {

	process_handle& target = *static_cast < process_handle* > ( context );
	base::list < char > maps;

	out.clear ( );

	if ( !read_proc_file ( target.id, "maps", maps ) )
		return 0;

	const char* at = maps.data ( );

	while ( *at ) {

		uint64_t start = parse_hex_field ( at );

		if ( *at == '-' )
			at++;

		uint64_t end = parse_hex_field ( at );

		while ( *at == ' ' )
			at++;

		bool readable = at [ 0 ] == 'r';
		bool writable = at [ 1 ] == 'w';
		bool executable = at [ 2 ] == 'x';
		const char* line_end = at;

		while ( *line_end && *line_end != '\n' )
			line_end++;

		bool image = false;

		for ( const char* c = at; c < line_end; c++ ) {

			if ( *c == '/' ) {

				image = true;

				break;

			}

		}

		bool special = false;

		for ( const char* c = at; c + 6 < line_end; c++ ) {

			if ( c [ 0 ] == '[' && c [ 1 ] == 'v' && ( c [ 2 ] == 'v' || c [ 2 ] == 's' ) )
				special = true;

		}

		if ( readable && !special && end > start ) {

			region& item = out.emplace ( );

			item.base = start;
			item.size = end - start;
			item.writable = writable;
			item.executable = executable;
			item.image = image;

		}

		at = *line_end ? line_end + 1 : line_end;

	}

	return out.count ( );

}

bool gauge::process_read ( void* context, uint64_t address, void* out, size_t size ) {

	process_handle& target = *static_cast < process_handle* > ( context );
	uint64_t local [ 2 ] = { reinterpret_cast < uint64_t > ( out ), size };
	uint64_t remote [ 2 ] = { address, size };

	return platform::kernel::call ( platform::kernel::VM_READ, static_cast < long > ( target.id ), reinterpret_cast < long > ( local ), 1, reinterpret_cast < long > ( remote ), 1, 0 ) == static_cast < long > ( size );

}

bool gauge::process_write ( void* context, uint64_t address, const void* data, size_t size ) {

	process_handle& target = *static_cast < process_handle* > ( context );
	uint64_t local [ 2 ] = { reinterpret_cast < uint64_t > ( data ), size };
	uint64_t remote [ 2 ] = { address, size };

	return platform::kernel::call ( platform::kernel::VM_WRITE, static_cast < long > ( target.id ), reinterpret_cast < long > ( local ), 1, reinterpret_cast < long > ( remote ), 1, 0 ) == static_cast < long > ( size );

}

int32_t gauge::process_modules ( void* context, base::list < module_span >& out ) {

	process_handle& target = *static_cast < process_handle* > ( context );
	base::list < char > maps;

	out.clear ( );

	if ( !read_proc_file ( target.id, "maps", maps ) )
		return 0;

	const char* at = maps.data ( );

	while ( *at ) {

		uint64_t start = parse_hex_field ( at );

		if ( *at == '-' )
			at++;

		uint64_t end = parse_hex_field ( at );
		const char* line_end = at;
		const char* path = nullptr;

		while ( *line_end && *line_end != '\n' ) {

			if ( !path && *line_end == '/' )
				path = line_end;

			line_end++;

		}

		if ( path ) {

			const char* leaf = path;

			for ( const char* c = path; c < line_end; c++ ) {

				if ( *c == '/' )
					leaf = c + 1;

			}

			wchar_t name [ 128 ];
			int32_t k = 0;

			for ( const char* c = leaf; c < line_end && k < 127; c++ )
				name [ k++ ] = static_cast < wchar_t > ( static_cast < uint8_t > ( *c ) );

			name [ k ] = 0;

			if ( !out.empty ( ) && base::text_length ( out.back ( ).name.get ( ) ) == k && out.back ( ).base + out.back ( ).size <= end ) {

				bool same = true;

				for ( int32_t i = 0; i < k && same; i++ )
					same = out.back ( ).name.get ( ) [ i ] == name [ i ];

				if ( same ) {

					out.back ( ).size = end - out.back ( ).base;
					at = *line_end ? line_end + 1 : line_end;

					continue;

				}

			}

			module_span& span = out.emplace ( );

			span.name.set ( name );
			span.base = start;
			span.size = end - start;

		}

		at = *line_end ? line_end + 1 : line_end;

	}

	return out.count ( );

}

#endif

gauge::source gauge::process_source ( process_handle& target ) {

	source made;

	if ( !process_open ( target ) )
		return made;

	made.context = &target;
	made.regions = process_regions;
	made.read = process_read;
	made.write = process_write;
	made.modules = process_modules;
	made.threaded = true;
	made.pointer_size = target.wide ? 8 : 4;

	return made;

}
