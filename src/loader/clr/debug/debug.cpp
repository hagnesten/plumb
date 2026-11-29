#include "loader/clr/debug/debug.h"
#include "loader/binary/binary.h"
#include "loader/symbols/symbols.h"
#include "platform/files/files.h"
#include "base/inflate/inflate.h"
#include "base/sort/sort.h"

platform::lock loader::clr::debug_guard;

void loader::clr::release_debug ( const model& source ) {

	delete source.debug;
	source.debug = nullptr;
	source.debug_tried = false;

}

const loader::clr::debug_names* loader::clr::debug_of ( const model& source ) {

	debug_guard.enter ( );

	if ( !source.debug_tried ) {

		debug_names* made = new debug_names ( );

		source.debug_tried = true;

		if ( load_debug_names ( source, *made ) )
			source.debug = made;
		else
			delete made;

	}

	const debug_names* found = source.debug;

	debug_guard.leave ( );

	return found;

}

const char* loader::clr::local_debug_name ( const model& source, int32_t method, int32_t slot ) {

	const debug_names* names = debug_of ( source );

	if ( !names || method < 0 || slot < 0 )
		return nullptr;

	uint32_t row = static_cast < uint32_t > ( method + 1 );
	int32_t low = 0;
	int32_t high = names->locals.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const debug_local& item = names->locals [ static_cast < size_t > ( middle ) ];

		if ( item.method < row || ( item.method == row && item.slot < static_cast < uint32_t > ( slot ) ) )
			low = middle + 1;
		else if ( item.method > row || item.slot > static_cast < uint32_t > ( slot ) )
			high = middle - 1;
		else
			return names->text.data ( ) + item.name;

	}

	return nullptr;

}

bool loader::clr::read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( !path || !path [ 0 ] || !platform::exists ( path ) )
		return false;

	int64_t handle = platform::open_read ( path );

	if ( handle == platform::no_file )
		return false;

	int64_t size = platform::file_size ( handle );

	if ( size <= 0 || size > ( 1ll << 30 ) ) {

		platform::close ( handle );

		return false;

	}

	out.resize ( static_cast < size_t > ( size ) );

	int64_t got = platform::read ( handle, out.data ( ), static_cast < uint64_t > ( size ) );

	platform::close ( handle );

	if ( got != size ) {

		out.clear ( );

		return false;

	}

	return true;

}

bool loader::clr::embedded_pdb ( const binary& file, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( file.directory_count <= 6 || !file.directories [ 6 ].address )
		return false;

	uint64_t at = 0;

	if ( !file.offset_of ( file.base + file.directories [ 6 ].address, at ) )
		return false;

	uint32_t count = file.directories [ 6 ].size / 28;

	for ( uint32_t i = 0; i < count && i < 64; i++ ) {

		uint64_t entry = at + static_cast < uint64_t > ( i ) * 28;

		if ( entry + 28 > file.size || file.read32 ( entry + 12 ) != 17 )
			continue;

		uint32_t length = file.read32 ( entry + 16 );
		uint32_t raw = file.read32 ( entry + 24 );

		if ( length < 8 || static_cast < uint64_t > ( raw ) + length > file.size || file.read32 ( raw ) != 0x4244504Du )
			continue;

		uint32_t expanded = file.read32 ( raw + 4 );

		if ( !expanded || expanded > ( 1u << 28 ) )
			continue;

		if ( base::inflate ( file.data + raw + 8, length - 8, out, expanded ) && out.count ( ) == static_cast < int32_t > ( expanded ) )
			return true;

		out.clear ( );

	}

	return false;

}

uint32_t loader::clr::pdb_read16 ( const uint8_t* data, uint64_t size, uint64_t at ) {

	if ( at + 2 > size )
		return 0;

	return static_cast < uint32_t > ( data [ at ] ) | ( static_cast < uint32_t > ( data [ at + 1 ] ) << 8 );

}

uint32_t loader::clr::pdb_read32 ( const uint8_t* data, uint64_t size, uint64_t at ) {

	if ( at + 4 > size )
		return 0;

	return pdb_read16 ( data, size, at ) | ( pdb_read16 ( data, size, at + 2 ) << 16 );

}

uint32_t loader::clr::pdb_cell ( const uint8_t* data, uint64_t size, uint64_t at, uint32_t width ) {

	return width == 4 ? pdb_read32 ( data, size, at ) : pdb_read16 ( data, size, at );

}

int32_t loader::clr::add_debug_text ( debug_names& out, const char* text, uint64_t limit ) {

	int32_t start = out.text.count ( );

	for ( uint64_t i = 0; i < limit && text [ i ] && i < 1024; i++ )
		out.text.push ( text [ i ] );

	out.text.push ( 0 );

	return start;

}

bool loader::clr::read_portable ( const binary& file, const uint8_t* data, uint64_t size, debug_names& out ) {

	if ( size < 32 || pdb_read32 ( data, size, 0 ) != 0x424A5342u )
		return false;

	uint32_t version_length = pdb_read32 ( data, size, 12 );

	if ( version_length > 256 || 20 + static_cast < uint64_t > ( version_length ) > size )
		return false;

	uint32_t streams = pdb_read16 ( data, size, 18 + version_length );
	uint64_t cursor = 20 + version_length;
	uint64_t pdb_at = 0;
	uint64_t tables_at = 0;
	portable_tables layout;

	for ( uint32_t s = 0; s < streams && s < 16; s++ ) {

		uint32_t offset = pdb_read32 ( data, size, cursor );
		uint32_t length = pdb_read32 ( data, size, cursor + 4 );
		char name [ 33 ] = { };
		int32_t used = 0;

		cursor += 8;

		while ( used < 32 && cursor + static_cast < uint64_t > ( used ) < size && data [ cursor + used ] ) {

			name [ used ] = static_cast < char > ( data [ cursor + used ] );
			used++;

		}

		cursor += static_cast < uint64_t > ( ( used + 4 ) & ~3 );

		if ( static_cast < uint64_t > ( offset ) + length > size )
			continue;

		if ( name [ 0 ] == '#' && name [ 1 ] == 'P' && name [ 2 ] == 'd' && name [ 3 ] == 'b' && !name [ 4 ] )
			pdb_at = offset;
		else if ( name [ 0 ] == '#' && ( name [ 1 ] == '~' || name [ 1 ] == '-' ) && !name [ 2 ] )
			tables_at = offset;
		else if ( name [ 0 ] == '#' && name [ 1 ] == 'S' && name [ 2 ] == 't' && name [ 3 ] == 'r' ) {

			layout.strings = offset;
			layout.strings_size = length;

		}

	}

	if ( !pdb_at || !tables_at || !layout.strings )
		return false;

	if ( file.debug_known ) {

		for ( int32_t i = 0; i < 16; i++ ) {

			if ( pdb_at + static_cast < uint64_t > ( i ) >= size || data [ pdb_at + i ] != file.debug_guid [ i ] )
				return false;

		}

	}

	uint64_t referenced = static_cast < uint64_t > ( pdb_read32 ( data, size, pdb_at + 24 ) ) | ( static_cast < uint64_t > ( pdb_read32 ( data, size, pdb_at + 28 ) ) << 32 );
	uint64_t row_at = pdb_at + 32;

	for ( int32_t i = 0; i < 64; i++ ) {

		if ( !( ( referenced >> i ) & 1 ) )
			continue;

		layout.rows [ i ] = pdb_read32 ( data, size, row_at );
		row_at += 4;

	}

	layout.heap_sizes = tables_at + 6 < size ? data [ tables_at + 6 ] : 0;

	uint64_t valid = static_cast < uint64_t > ( pdb_read32 ( data, size, tables_at + 8 ) ) | ( static_cast < uint64_t > ( pdb_read32 ( data, size, tables_at + 12 ) ) << 32 );
	uint64_t position = tables_at + 24;
	uint32_t pdb_rows [ 64 ] = { };

	for ( int32_t i = 0; i < 64; i++ ) {

		if ( !( ( valid >> i ) & 1 ) )
			continue;

		pdb_rows [ i ] = pdb_read32 ( data, size, position );
		layout.rows [ i ] = pdb_rows [ i ];
		position += 4;

	}

	uint32_t strings = ( layout.heap_sizes & 1 ) ? 4 : 2;
	uint32_t guids = ( layout.heap_sizes & 2 ) ? 4 : 2;
	uint32_t blobs = ( layout.heap_sizes & 4 ) ? 4 : 2;
	auto index = [ & ] ( int32_t which ) {

		return layout.rows [ which ] > 0xFFFF ? 4u : 2u;

	};

	layout.row_sizes [ 0x30 ] = blobs + guids + blobs + guids;
	layout.row_sizes [ 0x31 ] = index ( 0x30 ) + blobs;
	layout.row_sizes [ 0x32 ] = index ( 0x06 ) + index ( 0x35 ) + index ( 0x33 ) + index ( 0x34 ) + 8;
	layout.row_sizes [ 0x33 ] = 4 + strings;

	for ( int32_t i = 0; i < 0x34; i++ ) {

		if ( !pdb_rows [ i ] )
			continue;

		if ( i < 0x30 )
			return false;

		layout.offsets [ i ] = position;
		position += static_cast < uint64_t > ( pdb_rows [ i ] ) * layout.row_sizes [ i ];

	}

	if ( position > size || !pdb_rows [ 0x32 ] || !pdb_rows [ 0x33 ] )
		return false;

	uint32_t scope_rows = pdb_rows [ 0x32 ];
	uint32_t variable_rows = pdb_rows [ 0x33 ];
	uint32_t method_width = index ( 0x06 );
	uint32_t import_width = index ( 0x35 );
	uint32_t variable_width = index ( 0x33 );

	for ( uint32_t r = 1; r <= scope_rows; r++ ) {

		uint64_t row = layout.offsets [ 0x32 ] + static_cast < uint64_t > ( r - 1 ) * layout.row_sizes [ 0x32 ];
		uint32_t method = pdb_cell ( data, size, row, method_width );
		uint32_t first = pdb_cell ( data, size, row + method_width + import_width, variable_width );
		uint32_t last = variable_rows + 1;

		for ( uint32_t k = r + 1; k <= scope_rows; k++ ) {

			uint64_t next = layout.offsets [ 0x32 ] + static_cast < uint64_t > ( k - 1 ) * layout.row_sizes [ 0x32 ];
			uint32_t start = pdb_cell ( data, size, next + method_width + import_width, variable_width );

			if ( start ) {

				last = start;

				break;

			}

		}

		for ( uint32_t v = first; v && v < last && v <= variable_rows; v++ ) {

			uint64_t at = layout.offsets [ 0x33 ] + static_cast < uint64_t > ( v - 1 ) * layout.row_sizes [ 0x33 ];
			uint32_t attributes = pdb_read16 ( data, size, at );
			uint32_t slot = pdb_read16 ( data, size, at + 2 );
			uint32_t name = pdb_cell ( data, size, at + 4, strings );

			if ( ( attributes & 1 ) || name >= layout.strings_size )
				continue;

			debug_local& item = out.locals.emplace ( );

			item.method = method;
			item.slot = slot;
			item.name = add_debug_text ( out, reinterpret_cast < const char* > ( data + layout.strings + name ), layout.strings_size - name );

		}

	}

	out.portable = true;

	return true;

}

bool loader::clr::read_windows_managed ( const binary& file, const uint8_t* data, uint64_t size, debug_names& out ) {

	msf container;

	container.data = data;
	container.size = size;

	base::list < uint8_t > info;
	base::list < uint8_t > dbi;

	if ( size < 64 || !container.open ( ) || !container.stream ( 1, info ) || info.size ( ) < 28 || !container.stream ( 3, dbi ) || dbi.size ( ) < 64 )
		return false;

	if ( file.debug_known && __builtin_memcmp ( info.data ( ) + 12, file.debug_guid, 16 ) )
		return false;

	uint32_t module_bytes = get32 ( dbi, 24 );
	base::list < uint8_t > module;

	for ( size_t at = 64; at + 64 <= 64 + static_cast < size_t > ( module_bytes ) && at + 64 <= dbi.size ( ); ) {

		uint16_t stream = get16 ( dbi, at + 34 );
		uint32_t symbol_bytes = get32 ( dbi, at + 36 );
		size_t text = at + 64;
		int32_t strings = 0;

		while ( text < dbi.size ( ) && strings < 2 ) {

			if ( !dbi [ text ] )
				strings++;

			text++;

		}

		at = ( text + 3 ) & ~static_cast < size_t > ( 3 );

		if ( stream == 0xFFFF || symbol_bytes < 4 || !container.stream ( stream, module ) )
			continue;

		size_t end = symbol_bytes < module.size ( ) ? static_cast < size_t > ( symbol_bytes ) : module.size ( );
		size_t cursor = 4;
		uint32_t method = 0;
		int32_t depth = 0;

		while ( cursor + 4 <= end ) {

			uint16_t length = get16 ( module, cursor );
			uint16_t kind = get16 ( module, cursor + 2 );
			size_t next = cursor + 2 + length;

			if ( length < 2 || next > end )
				break;

			if ( ( kind == 0x112A || kind == 0x112B ) && cursor + 32 <= next ) {

				uint32_t token = get32 ( module, cursor + 28 );

				method = ( token >> 24 ) == 0x06 ? token & 0xFFFFFF : 0;
				depth = 1;

			} else if ( kind == 0x1103 && depth > 0 )
				depth++;
			else if ( kind == 0x0006 && depth > 0 ) {

				if ( --depth == 0 )
					method = 0;

			} else if ( kind == 0x1120 && method && cursor + 21 <= next ) {

				uint32_t slot = get32 ( module, cursor + 4 );
				size_t name = cursor + 20;

				debug_local& item = out.locals.emplace ( );

				item.method = method;
				item.slot = slot;
				item.name = add_debug_text ( out, reinterpret_cast < const char* > ( module.data ( ) + name ), next - name );

			}

			cursor = next;

		}

	}

	return !out.locals.empty ( );

}

bool loader::clr::load_debug_names ( const model& source, debug_names& out ) {

	const binary* file = source.file;

	if ( !file )
		return false;

	base::list < uint8_t > bytes;
	bool found = false;
	const wchar_t* path = file->path.get ( );
	wchar_t sibling [ 700 ];
	int32_t length = 0;
	int32_t dot = -1;

	for ( ; path [ length ] && length < 690; length++ ) {

		sibling [ length ] = path [ length ];

		if ( path [ length ] == L'.' )
			dot = length;
		else if ( path [ length ] == L'\\' || path [ length ] == L'/' )
			dot = -1;

	}

	if ( dot > 0 )
		length = dot;

	const wchar_t* extension = L".pdb";

	for ( int32_t i = 0; extension [ i ]; i++ )
		sibling [ length++ ] = extension [ i ];

	sibling [ length ] = 0;

	const wchar_t* candidates [ 2 ] = { sibling, file->debug_path.get ( ) };

	for ( const wchar_t* candidate : candidates ) {

		if ( found || !read_bytes ( candidate, bytes ) )
			continue;

		found = read_portable ( *file, bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), out ) || read_windows_managed ( *file, bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), out );

	}

	if ( !found && embedded_pdb ( *file, bytes ) ) {

		found = read_portable ( *file, bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), out );
		out.embedded = found;

	}

	if ( !found )
		return false;

	base::sort ( out.locals.data ( ), out.locals.count ( ), [ ] ( const debug_local& a, const debug_local& b ) { return a.method < b.method || ( a.method == b.method && a.slot < b.slot ); } );

	return true;

}
