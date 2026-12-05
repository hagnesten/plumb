#include "procinfo/memory/memory.h"
#include "procinfo/native/native.h"
#include "base/strings/strings.h"

#if defined ( _WIN32 )

#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>

int32_t procinfo::list_regions ( uint32_t id, base::list < region_row >& out ) {

	out.clear ( );

	void* process = open_target ( id, false );

	if ( !process )
		return 0;

	uint64_t at = 0;
	uint64_t named_base = ~0ull;
	base::text named;

	for ( int32_t guard = 0; guard < 400000; guard++ ) {

		MEMORY_BASIC_INFORMATION info = { };

		if ( !VirtualQueryEx ( static_cast < HANDLE > ( process ), reinterpret_cast < void* > ( at ), &info, sizeof ( info ) ) )
			break;

		uint64_t base_at = reinterpret_cast < uint64_t > ( info.BaseAddress );
		uint64_t size = static_cast < uint64_t > ( info.RegionSize );

		if ( info.State != MEM_FREE ) {

			region_row& made = out.emplace ( );
			base::writer protect;

			made.base = base_at;
			made.size = size;
			made.allocation = reinterpret_cast < uint64_t > ( info.AllocationBase );
			made.state.set ( info.State == MEM_COMMIT ? L"Commit" : L"Reserve" );
			made.type.set ( info.Type == MEM_IMAGE ? L"Image" : ( info.Type == MEM_MAPPED ? L"Mapped" : L"Private" ) );

			if ( info.State == MEM_COMMIT )
				protect_text ( info.Protect, protect );

			made.protect.set ( protect.text ( ) );

			if ( info.Type == MEM_IMAGE || info.Type == MEM_MAPPED ) {

				if ( named_base != made.allocation ) {

					wchar_t device [ 600 ];
					DWORD length = K32GetMappedFileNameW ( static_cast < HANDLE > ( process ), reinterpret_cast < void* > ( base_at ), device, 600 );

					named.set ( L"" );

					if ( length ) {

						base::text full;

						device [ length < 600 ? length : 599 ] = 0;
						device_to_dos ( device, full );
						named.set ( info.Type == MEM_IMAGE ? leaf_name ( full.get ( ) ) : full.get ( ) );

					}

					named_base = made.allocation;

				}

				made.owner.set ( named.get ( ) );

			}

		}

		if ( base_at + size <= at || !size )
			break;

		at = base_at + size;

	}

	close_target ( process );

	return out.count ( );

}

int32_t procinfo::list_heaps ( uint32_t id, base::list < heap_row >& out ) {

	out.clear ( );

	HANDLE snap = CreateToolhelp32Snapshot ( TH32CS_SNAPHEAPLIST, id );

	if ( snap == INVALID_HANDLE_VALUE )
		return 0;

	HEAPLIST32 item = { };

	item.dwSize = sizeof ( item );

	for ( BOOL more = Heap32ListFirst ( snap, &item ); more && out.count ( ) < 4096; more = Heap32ListNext ( snap, &item ) ) {

		heap_row& made = out.emplace ( );

		made.base = static_cast < uint64_t > ( item.th32HeapID );
		made.flags.set ( item.dwFlags & HF32_DEFAULT ? L"Default heap" : L"Heap" );

	}

	CloseHandle ( snap );

	return out.count ( );

}

#elif defined ( __linux__ )

int32_t procinfo::list_regions ( uint32_t id, base::list < region_row >& out ) {

	out.clear ( );

	char path [ 64 ];
	base::list < char > maps;

	proc_path ( id, "maps", path, 64 );

	if ( !read_file ( path, maps ) )
		return 0;

	const char* at = maps.data ( );

	auto hex = [ & ] ( ) {

		uint64_t value = 0;

		while ( ( *at >= '0' && *at <= '9' ) || ( *at >= 'a' && *at <= 'f' ) ) {

			value = ( value << 4 ) | static_cast < uint64_t > ( *at <= '9' ? *at - '0' : *at - 'a' + 10 );
			at++;

		}

		return value;

	};

	while ( *at ) {

		uint64_t start = hex ( );

		if ( *at == '-' )
			at++;

		uint64_t end = hex ( );

		while ( *at == ' ' )
			at++;

		wchar_t protect [ 5 ] = { };

		for ( int32_t i = 0; i < 4 && at [ i ]; i++ )
			protect [ i ] = static_cast < wchar_t > ( at [ i ] >= 'a' && at [ i ] <= 'z' && at [ i ] != 'p' && at [ i ] != 's' ? at [ i ] - 32 : at [ i ] );

		bool shared = at [ 3 ] == 's';
		const char* line_end = at;
		const char* name = nullptr;
		int32_t spaces = 0;

		while ( *line_end && *line_end != '\n' ) {

			if ( *line_end == ' ' && line_end [ 1 ] != ' ' )
				spaces++;

			if ( !name && spaces >= 5 && *line_end != ' ' )
				name = line_end;

			line_end++;

		}

		region_row& made = out.emplace ( );

		made.base = start;
		made.size = end - start;
		made.allocation = start;
		made.state.set ( L"Commit" );
		made.protect.set ( protect );

		if ( name ) {

			wchar_t wide [ 512 ];
			int32_t k = 0;

			for ( const char* c = name; c < line_end && k < 511; c++ )
				wide [ k++ ] = static_cast < wchar_t > ( static_cast < uint8_t > ( *c ) );

			wide [ k ] = 0;
			made.owner.set ( wide [ 0 ] == L'/' ? leaf_name ( wide ) : wide );
			made.type.set ( wide [ 0 ] == L'/' ? ( protect [ 2 ] == L'X' || !shared ? L"Image" : L"Mapped" ) : L"Private" );

		} else
			made.type.set ( L"Private" );

		at = *line_end ? line_end + 1 : line_end;

	}

	return out.count ( );

}

int32_t procinfo::list_heaps ( uint32_t id, base::list < heap_row >& out ) {

	out.clear ( );

	base::list < region_row > regions;

	list_regions ( id, regions );

	for ( const region_row& area : regions ) {

		if ( base::compare_folded ( area.owner.get ( ), L"[heap]" ) == 0 ) {

			heap_row& made = out.emplace ( );

			made.base = area.base;
			made.flags.set ( L"Program heap" );

		}

	}

	return out.count ( );

}

#endif
