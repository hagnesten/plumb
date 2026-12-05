#include "analysis/syscalls/windows/windows.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

static analysis::windows_syscalls* host_table = nullptr;

int32_t analysis::windows_stub_number ( const loader::binary& library, uint64_t address ) {

	uint64_t offset = 0;

	if ( !library.offset_of ( address, offset ) || offset + 8 > library.size )
		return -1;

	const uint8_t* at = library.data + offset;

	if ( library.arch == loader::machine::X64 && at [ 0 ] == 0x4C && at [ 1 ] == 0x8B && at [ 2 ] == 0xD1 && at [ 3 ] == 0xB8 )
		return static_cast < int32_t > ( at [ 4 ] | ( at [ 5 ] << 8 ) | ( at [ 6 ] << 16 ) | ( static_cast < uint32_t > ( at [ 7 ] ) << 24 ) );

	if ( library.arch == loader::machine::X86 && at [ 0 ] == 0xB8 )
		return static_cast < int32_t > ( at [ 1 ] | ( at [ 2 ] << 8 ) | ( at [ 3 ] << 16 ) | ( static_cast < uint32_t > ( at [ 4 ] ) << 24 ) );

	if ( library.arch == loader::machine::ARM64 ) {

		uint32_t word = at [ 0 ] | ( at [ 1 ] << 8 ) | ( at [ 2 ] << 16 ) | ( static_cast < uint32_t > ( at [ 3 ] ) << 24 );

		if ( ( word & 0xFFE0001F ) == 0xD4000001 )
			return static_cast < int32_t > ( ( word >> 5 ) & 0xFFFF );

	}

	return -1;

}

int32_t analysis::windows_collect ( const loader::binary& library, windows_syscalls& out ) {

	int32_t added = 0;

	for ( const loader::exported& item : library.exports ) {

		const wchar_t* name = item.name.get ( );

		if ( !name || name [ 0 ] != L'N' || name [ 1 ] != L't' || !item.forward.empty ( ) )
			continue;

		int32_t number = windows_stub_number ( library, item.address );

		if ( number < 0 || number > 0xFFFF )
			continue;

		windows_entry entry;

		entry.number = number;
		entry.name = out.names.count ( );
		out.entries.push ( entry );
		out.names.push ( item.name );
		added++;

	}

	return added;

}

void analysis::windows_sort ( windows_syscalls& table ) {

	base::sort ( table.entries.data ( ), table.entries.count ( ), [ ] ( const windows_entry& a, const windows_entry& b ) { return a.number < b.number; } );

}

const analysis::windows_syscalls& analysis::windows_host_syscalls ( ) {

	if ( host_table )
		return *host_table;

	host_table = new windows_syscalls ( );
	host_table->loaded = true;

	wchar_t folder [ 300 ];
	int32_t length = platform::environment ( L"WINDIR", folder, 260 );

	if ( length <= 0 )
		return *host_table;

	const wchar_t* libraries [ 2 ] = { L"\\System32\\ntdll.dll", L"\\System32\\win32u.dll" };

	for ( const wchar_t* library : libraries ) {

		wchar_t path [ 400 ];

		base::copy_text ( folder, path, 300 );
		base::copy_text ( library, path + length, 100 );

		loader::binary file;
		base::writer problem;

		if ( file.open ( path, problem ) )
			windows_collect ( file, *host_table );

	}

	windows_sort ( *host_table );

	return *host_table;

}

const wchar_t* analysis::windows_syscall ( const windows_syscalls& table, int64_t number ) {

	int32_t low = 0;
	int32_t high = table.entries.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const windows_entry& entry = table.entries [ static_cast < size_t > ( middle ) ];
		int32_t value = entry.number;

		if ( value == number )
			return table.names [ static_cast < size_t > ( entry.name ) ].get ( );

		if ( value < number )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}