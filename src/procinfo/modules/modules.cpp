#include "procinfo/modules/modules.h"
#include "procinfo/native/native.h"
#include "loader/pe_resources/pe_resources.h"

#if defined ( _WIN32 )

#include <windows.h>
#include <tlhelp32.h>

bool procinfo::file_version ( const wchar_t* path, module_row& row ) {

	HANDLE file = CreateFileW ( path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr );

	if ( file == INVALID_HANDLE_VALUE )
		return false;

	LARGE_INTEGER size = { };
	bool found = false;

	GetFileSizeEx ( file, &size );

	HANDLE mapping = size.QuadPart > 0 ? CreateFileMappingW ( file, nullptr, PAGE_READONLY, 0, 0, nullptr ) : nullptr;

	if ( mapping ) {

		const uint8_t* bytes = static_cast < const uint8_t* > ( MapViewOfFile ( mapping, FILE_MAP_READ, 0, 0, 0 ) );

		if ( bytes ) {

			loader::pe_view view;
			base::list < loader::resource_entry > entries;
			loader::version_data version;

			if ( loader::open_pe ( bytes, static_cast < uint64_t > ( size.QuadPart ), view ) && loader::list_resources ( view, entries ) && loader::read_version ( view, entries, version ) ) {

				if ( version.fixed )
					loader::version_text ( version.file, row.version );
				else
					loader::version_value ( version, L"FileVersion", row.version );

				loader::version_value ( version, L"CompanyName", row.company );
				loader::version_value ( version, L"FileDescription", row.description );
				found = true;

			}

			UnmapViewOfFile ( bytes );

		}

		CloseHandle ( mapping );

	}

	CloseHandle ( file );

	return found;

}

bool procinfo::file_icon ( const wchar_t* path, int32_t edge, loader::picture& out ) {

	HANDLE file = CreateFileW ( path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr );

	if ( file == INVALID_HANDLE_VALUE )
		return false;

	LARGE_INTEGER size = { };
	bool found = false;

	GetFileSizeEx ( file, &size );

	HANDLE mapping = size.QuadPart > 0 ? CreateFileMappingW ( file, nullptr, PAGE_READONLY, 0, 0, nullptr ) : nullptr;

	if ( mapping ) {

		const uint8_t* bytes = static_cast < const uint8_t* > ( MapViewOfFile ( mapping, FILE_MAP_READ, 0, 0, 0 ) );

		if ( bytes ) {

			loader::pe_view view;
			base::list < loader::resource_entry > entries;
			loader::picture image;

			if ( loader::open_pe ( bytes, static_cast < uint64_t > ( size.QuadPart ), view ) && loader::list_resources ( view, entries ) && loader::best_icon ( view, entries, edge, image ) ) {

				loader::scale_square ( image, edge, out );
				loader::premultiply ( out );
				found = true;

			}

			UnmapViewOfFile ( bytes );

		}

		CloseHandle ( mapping );

	}

	CloseHandle ( file );

	return found;

}

int32_t procinfo::list_modules ( uint32_t id, base::list < module_row >& out, bool versions ) {

	out.clear ( );

	HANDLE snap = INVALID_HANDLE_VALUE;

	for ( int32_t attempt = 0; attempt < 4 && snap == INVALID_HANDLE_VALUE; attempt++ ) {

		snap = CreateToolhelp32Snapshot ( TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, id );

		if ( snap == INVALID_HANDLE_VALUE && GetLastError ( ) != ERROR_BAD_LENGTH )
			break;

	}

	if ( snap == INVALID_HANDLE_VALUE )
		return 0;

	MODULEENTRY32W item = { };

	item.dwSize = sizeof ( item );

	for ( BOOL more = Module32FirstW ( snap, &item ); more; more = Module32NextW ( snap, &item ) ) {

		module_row& made = out.emplace ( );

		made.base = reinterpret_cast < uint64_t > ( item.modBaseAddr );
		made.size = item.modBaseSize;
		made.name.set ( item.szModule );
		made.path.set ( item.szExePath );

		if ( versions )
			file_version ( item.szExePath, made );

	}

	CloseHandle ( snap );

	return out.count ( );

}

#elif defined ( __linux__ )

bool procinfo::file_version ( const wchar_t* path, module_row& row ) {

	return false;

}

bool procinfo::file_icon ( const wchar_t* path, int32_t edge, loader::picture& out ) {

	return false;

}

int32_t procinfo::list_modules ( uint32_t id, base::list < module_row >& out, bool versions ) {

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

		const char* line_end = at;
		const char* file = nullptr;

		while ( *line_end && *line_end != '\n' ) {

			if ( !file && *line_end == '/' )
				file = line_end;

			line_end++;

		}

		if ( file ) {

			wchar_t wide [ 512 ];
			int32_t k = 0;

			for ( const char* c = file; c < line_end && k < 511; c++ )
				wide [ k++ ] = static_cast < wchar_t > ( static_cast < uint8_t > ( *c ) );

			wide [ k ] = 0;

			bool merged = false;

			if ( !out.empty ( ) ) {

				module_row& last = out.back ( );
				const wchar_t* a = last.path.get ( );
				int32_t i = 0;

				while ( a [ i ] && a [ i ] == wide [ i ] )
					i++;

				if ( !a [ i ] && !wide [ i ] && start >= last.base ) {

					last.size = end - last.base;
					merged = true;

				}

			}

			if ( !merged ) {

				module_row& made = out.emplace ( );

				made.base = start;
				made.size = end - start;
				made.path.set ( wide );
				made.name.set ( leaf_name ( wide ) );

			}

		}

		at = *line_end ? line_end + 1 : line_end;

	}

	return out.count ( );

}

#endif
