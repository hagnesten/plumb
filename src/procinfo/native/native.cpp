#include "procinfo/native/native.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

#if defined ( _WIN32 )

#include <windows.h>

procinfo::native_calls procinfo::native;

bool procinfo::load_native ( ) {

	if ( native.ready )
		return native.query_system != nullptr;

	native.ready = true;

	HMODULE ntdll = GetModuleHandleW ( L"ntdll.dll" );

	if ( !ntdll )
		return false;

	native.query_process = reinterpret_cast < decltype ( native.query_process ) > ( GetProcAddress ( ntdll, "NtQueryInformationProcess" ) );
	native.query_thread = reinterpret_cast < decltype ( native.query_thread ) > ( GetProcAddress ( ntdll, "NtQueryInformationThread" ) );
	native.query_system = reinterpret_cast < decltype ( native.query_system ) > ( GetProcAddress ( ntdll, "NtQuerySystemInformation" ) );
	native.query_object = reinterpret_cast < decltype ( native.query_object ) > ( GetProcAddress ( ntdll, "NtQueryObject" ) );

	return native.query_system != nullptr;

}

bool procinfo::system_query ( int32_t kind, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( !load_native ( ) )
		return false;

	uint32_t size = 1u << 20;

	for ( int32_t attempt = 0; attempt < 8; attempt++ ) {

		uint32_t written = 0;

		out.resize ( size );

		long status = native.query_system ( kind, out.data ( ), size, &written );

		if ( status >= 0 ) {

			if ( written && written < size )
				out.resize ( written );

			return true;

		}

		if ( status != static_cast < long > ( 0xC0000004 ) )
			return false;

		size = written > size ? written + ( 1u << 16 ) : size * 2;

		if ( size > ( 256u << 20 ) )
			return false;

	}

	return false;

}

void* procinfo::open_target ( uint32_t id, bool duplicate ) {

	DWORD access = PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | ( duplicate ? PROCESS_DUP_HANDLE : 0 );
	HANDLE handle = OpenProcess ( access, FALSE, id );

	if ( !handle )
		handle = OpenProcess ( PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ | ( duplicate ? PROCESS_DUP_HANDLE : 0 ), FALSE, id );

	if ( !handle )
		handle = OpenProcess ( PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id );

	return handle;

}

void procinfo::close_target ( void* handle ) {

	if ( handle )
		CloseHandle ( static_cast < HANDLE > ( handle ) );

}

bool procinfo::read_target ( void* handle, uint64_t address, void* out, size_t size ) {

	SIZE_T done = 0;

	return handle && ReadProcessMemory ( static_cast < HANDLE > ( handle ), reinterpret_cast < const void* > ( address ), out, size, &done ) && done == size;

}

bool procinfo::read_unicode ( void* handle, uint64_t address, uint32_t length, base::text& out ) {

	out.set ( L"" );

	if ( !address || !length )
		return false;

	if ( length > 65534 )
		length = 65534;

	base::list < wchar_t > text;

	text.resize ( length / 2 + 1 );

	if ( !read_target ( handle, address, text.data ( ), length ) )
		return false;

	text [ length / 2 ] = 0;
	out.set ( text.data ( ) );

	return true;

}

void procinfo::device_to_dos ( const wchar_t* device, base::text& out ) {

	out.set ( device );

	wchar_t drive [ 3 ] = { L'A', L':', 0 };

	for ( wchar_t letter = L'A'; letter <= L'Z'; letter++ ) {

		wchar_t target [ 260 ];

		drive [ 0 ] = letter;

		if ( !QueryDosDeviceW ( drive, target, 260 ) )
			continue;

		int32_t length = base::text_length ( target );
		int32_t same = 0;

		while ( same < length && device [ same ] && base::fold_case ( device [ same ] ) == base::fold_case ( target [ same ] ) )
			same++;

		if ( length && same == length && ( device [ length ] == L'\\' || !device [ length ] ) ) {

			base::writer line;

			line.add ( drive ).add ( device + length );
			out.set ( line.text ( ) );

			return;

		}

	}

}

bool procinfo::process_path ( uint32_t id, base::text& out ) {

	out.set ( L"" );

	HANDLE handle = OpenProcess ( PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id );

	if ( !handle )
		return false;

	wchar_t path [ 1024 ];
	DWORD length = 1024;
	bool ok = QueryFullProcessImageNameW ( handle, 0, path, &length ) != FALSE;

	CloseHandle ( handle );

	if ( ok )
		out.set ( path );

	return ok;

}

int32_t procinfo::process_bits ( uint32_t id ) {

	HANDLE handle = OpenProcess ( PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id );

	if ( !handle )
		return 0;

	BOOL emulated = FALSE;
	bool ok = IsWow64Process ( handle, &emulated ) != FALSE;

	CloseHandle ( handle );

	return ok ? ( emulated ? 32 : 64 ) : 0;

}

uint32_t procinfo::current_process ( ) {

	return GetCurrentProcessId ( );

}

#elif defined ( __linux__ )

#include "platform/syscalls/syscalls.h"

void procinfo::proc_path ( uint32_t id, const char* leaf, char* out, int32_t room ) {

	char digits [ 12 ];
	int32_t count = 0;
	int32_t length = 0;
	uint32_t value = id;

	do {

		digits [ count++ ] = static_cast < char > ( '0' + value % 10 );
		value /= 10;

	} while ( value );

	for ( const char* at = "/proc/"; *at && length < room - 1; at++ )
		out [ length++ ] = *at;

	while ( count && length < room - 1 )
		out [ length++ ] = digits [ --count ];

	if ( leaf && *leaf && length < room - 1 )
		out [ length++ ] = '/';

	for ( ; leaf && *leaf && length < room - 1; leaf++ )
		out [ length++ ] = *leaf;

	out [ length ] = 0;

}

bool procinfo::read_file ( const char* path, base::list < char >& out ) {

	out.clear ( );

	long file = platform::kernel::call ( platform::kernel::OPENAT, platform::kernel::HERE, reinterpret_cast < long > ( path ), platform::kernel::READ_ONLY | platform::kernel::CLOSE_ON_EXEC );

	if ( file < 0 )
		return false;

	char buffer [ 4096 ];

	for ( ;; ) {

		long got = platform::kernel::call ( platform::kernel::READ, file, reinterpret_cast < long > ( buffer ), sizeof ( buffer ) );

		if ( got <= 0 || out.count ( ) > ( 4 << 20 ) )
			break;

		for ( long i = 0; i < got; i++ )
			out.push ( buffer [ i ] );

	}

	platform::kernel::call ( platform::kernel::CLOSE, file );
	out.push ( 0 );

	return true;

}

int32_t procinfo::list_directory ( const char* path, base::list < base::text >& names ) {

	names.clear ( );

	long folder = platform::kernel::call ( platform::kernel::OPENAT, platform::kernel::HERE, reinterpret_cast < long > ( path ), platform::kernel::READ_ONLY | 0x10000 | platform::kernel::CLOSE_ON_EXEC );

	if ( folder < 0 )
		return 0;

	char buffer [ 8192 ];

	for ( ;; ) {

		long got = platform::kernel::call ( platform::kernel::LIST, folder, reinterpret_cast < long > ( buffer ), sizeof ( buffer ) );

		if ( got <= 0 )
			break;

		for ( long at = 0; at < got; ) {

			uint16_t record = 0;

			__builtin_memcpy ( &record, buffer + at + 16, 2 );

			const char* name = buffer + at + 19;

			if ( !( name [ 0 ] == '.' && ( !name [ 1 ] || ( name [ 1 ] == '.' && !name [ 2 ] ) ) ) ) {

				wchar_t wide [ 256 ];
				int32_t k = 0;

				for ( ; name [ k ] && k < 255; k++ )
					wide [ k ] = static_cast < wchar_t > ( static_cast < uint8_t > ( name [ k ] ) );

				wide [ k ] = 0;
				names.emplace ( ).set ( wide );

			}

			at += record ? record : got;

		}

	}

	platform::kernel::call ( platform::kernel::CLOSE, folder );

	return names.count ( );

}

bool procinfo::read_link ( const char* path, base::text& out ) {

	char buffer [ 1024 ];
	long got = platform::kernel::call ( platform::kernel::READLINKAT, platform::kernel::HERE, reinterpret_cast < long > ( path ), reinterpret_cast < long > ( buffer ), 1023 );

	out.set ( L"" );

	if ( got <= 0 )
		return false;

	wchar_t wide [ 1024 ];

	for ( long i = 0; i < got; i++ )
		wide [ i ] = static_cast < wchar_t > ( static_cast < uint8_t > ( buffer [ i ] ) );

	wide [ got ] = 0;
	out.set ( wide );

	return true;

}

bool procinfo::process_path ( uint32_t id, base::text& out ) {

	char path [ 64 ];

	proc_path ( id, "exe", path, 64 );

	return read_link ( path, out );

}

int32_t procinfo::process_bits ( uint32_t id ) {

	char path [ 64 ];

	proc_path ( id, "exe", path, 64 );

	long file = platform::kernel::call ( platform::kernel::OPENAT, platform::kernel::HERE, reinterpret_cast < long > ( path ), platform::kernel::READ_ONLY | platform::kernel::CLOSE_ON_EXEC );

	if ( file < 0 )
		return 0;

	uint8_t head [ 5 ] = { };
	long got = platform::kernel::call ( platform::kernel::READ, file, reinterpret_cast < long > ( head ), 5 );

	platform::kernel::call ( platform::kernel::CLOSE, file );

	if ( got < 5 || head [ 0 ] != 0x7F || head [ 1 ] != 'E' )
		return 0;

	return head [ 4 ] == 2 ? 64 : 32;

}

uint32_t procinfo::current_process ( ) {

	return static_cast < uint32_t > ( platform::kernel::call ( platform::kernel::GETPID ) );

}

#endif
