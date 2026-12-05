#include "loader/lines/table/table.h"
#include "platform/files/files.h"
#include "base/sort/sort.h"

bool loader::named_stream ( const base::list < uint8_t >& info, const char* wanted, uint32_t& stream ) {

	size_t at = 28;

	if ( info.size ( ) < at + 4 )
		return false;

	uint32_t buffer_size = get32 ( info, at );
	size_t buffer = at + 4;

	at = buffer + buffer_size;

	if ( at + 12 > info.size ( ) )
		return false;

	uint32_t capacity = get32 ( info, at + 4 );
	uint32_t present_words = get32 ( info, at + 8 );
	size_t present = at + 12;

	at = present + static_cast < size_t > ( present_words ) * 4;

	if ( at + 4 > info.size ( ) || present_words > 1024 )
		return false;

	uint32_t deleted_words = get32 ( info, at );

	at += 4 + static_cast < size_t > ( deleted_words ) * 4;

	for ( uint32_t bucket = 0; bucket < capacity && bucket < present_words * 32; bucket++ ) {

		if ( !( get32 ( info, present + ( bucket / 32 ) * 4 ) & ( 1u << ( bucket % 32 ) ) ) )
			continue;

		if ( at + 8 > info.size ( ) )
			return false;

		uint32_t key = get32 ( info, at );
		uint32_t value = get32 ( info, at + 4 );

		at += 8;

		size_t name = buffer + key;
		int32_t k = 0;

		while ( wanted [ k ] && name + static_cast < size_t > ( k ) < info.size ( ) && info [ name + static_cast < size_t > ( k ) ] == static_cast < uint8_t > ( wanted [ k ] ) )
			k++;

		if ( !wanted [ k ] && name + static_cast < size_t > ( k ) < info.size ( ) && !info [ name + static_cast < size_t > ( k ) ] ) {

			stream = value;

			return true;

		}

	}

	return false;

}

int32_t loader::add_source_file ( line_table& table, uint32_t key, const base::list < uint8_t >& names ) {

	for ( int32_t i = table.file_keys.count ( ) - 1; i >= 0; i-- ) {

		if ( table.file_keys [ static_cast < size_t > ( i ) ] == key )
			return i;

	}

	wchar_t path [ 520 ];
	int32_t length = 0;
	size_t at = 12 + static_cast < size_t > ( key );

	while ( at < names.size ( ) && names [ at ] && length < 519 )
		path [ length++ ] = static_cast < wchar_t > ( names [ at++ ] );

	path [ length ] = 0;
	table.file_keys.push ( key );
	table.files.emplace ( ).set ( path );

	return table.files.count ( ) - 1;

}

void loader::read_module_lines ( const base::list < uint8_t >& module, size_t from, size_t to, const base::list < uint32_t >& bases, const base::list < uint8_t >& names, line_table& out ) {

	size_t checksums = 0;
	size_t checksums_end = 0;

	for ( size_t at = from; at + 8 <= to; ) {

		uint32_t type = get32 ( module, at ) & 0x7FFFFFFFu;
		uint32_t length = get32 ( module, at + 4 );

		if ( at + 8 + length > to )
			break;

		if ( type == 0xF4 ) {

			checksums = at + 8;
			checksums_end = at + 8 + length;

		}

		at = ( at + 8 + length + 3 ) & ~static_cast < size_t > ( 3 );

	}

	if ( !checksums )
		return;

	for ( size_t at = from; at + 8 <= to; ) {

		uint32_t type = get32 ( module, at ) & 0x7FFFFFFFu;
		uint32_t length = get32 ( module, at + 4 );
		size_t body = at + 8;
		size_t end = body + length;

		if ( end > to )
			break;

		at = ( end + 3 ) & ~static_cast < size_t > ( 3 );

		if ( type != 0xF2 || length < 12 )
			continue;

		uint32_t start = get32 ( module, body );
		uint16_t segment = get16 ( module, body + 4 );
		bool columns = ( get16 ( module, body + 6 ) & 1 ) != 0;

		if ( !segment || segment > bases.count ( ) )
			continue;

		uint32_t section = bases [ static_cast < size_t > ( segment - 1 ) ];

		for ( size_t block = body + 12; block + 12 <= end; ) {

			uint32_t file_id = get32 ( module, block );
			uint32_t count = get32 ( module, block + 4 );
			uint32_t block_size = get32 ( module, block + 8 );

			if ( block_size < 12 || block + block_size > end || 12 + static_cast < uint64_t > ( count ) * ( columns ? 12 : 8 ) > block_size )
				break;

			int32_t file = -1;

			if ( checksums + file_id + 4 <= checksums_end )
				file = add_source_file ( out, get32 ( module, checksums + file_id ), names );

			for ( uint32_t k = 0; k < count; k++ ) {

				size_t entry = block + 12 + static_cast < size_t > ( k ) * 8;
				uint32_t line = get32 ( module, entry + 4 ) & 0xFFFFFFu;

				if ( !line || line >= 0xF00000u )
					continue;

				source_row& row = out.rows.emplace ( );

				row.rva = section + start + get32 ( module, entry );
				row.line = line;
				row.file = file;

			}

			block += block_size;

		}

	}

}

bool loader::read_pdb_lines ( const wchar_t* path, const uint8_t* guid, line_table& out ) {

	platform::mapping region;

	if ( !platform::map_file ( path, false, region ) )
		return false;

	msf container;
	base::list < uint8_t > info;
	base::list < uint8_t > dbi;
	base::list < uint8_t > headers;
	base::list < uint8_t > names;
	base::list < uint8_t > module;
	base::list < uint32_t > bases;
	bool ok = false;

	container.data = region.size >= 64 ? region.data : nullptr;
	container.size = region.size;

	if ( container.data && container.open ( ) && container.stream ( 1, info ) && info.size ( ) >= 28 && ( !guid || !__builtin_memcmp ( info.data ( ) + 12, guid, 16 ) ) && container.stream ( 3, dbi ) && dbi.size ( ) >= 64 ) {

		uint32_t names_stream = 0;

		if ( named_stream ( info, "/names", names_stream ) )
			container.stream ( names_stream, names );

		size_t optional = 64 + get32 ( dbi, 24 ) + get32 ( dbi, 28 ) + get32 ( dbi, 32 ) + get32 ( dbi, 36 ) + get32 ( dbi, 40 ) + get32 ( dbi, 52 );

		if ( get32 ( dbi, 48 ) >= 12 && optional + 12 <= dbi.size ( ) && container.stream ( get16 ( dbi, optional + 10 ), headers ) ) {

			for ( size_t at = 0; at + 40 <= headers.size ( ); at += 40 )
				bases.push ( get32 ( headers, at + 12 ) );

		}

		uint32_t module_bytes = get32 ( dbi, 24 );

		for ( size_t at = 64; at + 64 <= 64 + static_cast < size_t > ( module_bytes ) && at + 64 <= dbi.size ( ); ) {

			uint16_t stream = get16 ( dbi, at + 34 );
			uint32_t symbol_bytes = get32 ( dbi, at + 36 );
			uint32_t c11_bytes = get32 ( dbi, at + 40 );
			uint32_t c13_bytes = get32 ( dbi, at + 44 );
			size_t text = at + 64;
			int32_t strings = 0;

			while ( text < dbi.size ( ) && strings < 2 ) {

				if ( !dbi [ text ] )
					strings++;

				text++;

			}

			at = ( text + 3 ) & ~static_cast < size_t > ( 3 );

			if ( stream == 0xFFFF || !c13_bytes || !container.stream ( stream, module ) )
				continue;

			size_t from = static_cast < size_t > ( symbol_bytes ) + c11_bytes;
			size_t to = base::min ( from + c13_bytes, module.size ( ) );

			read_module_lines ( module, from, to, bases, names, out );

		}

		base::sort ( out.rows.data ( ), out.rows.count ( ), [ ] ( const source_row& a, const source_row& b ) { return a.rva < b.rva; } );
		out.pdb.set ( path );
		ok = !out.rows.empty ( );

	}

	platform::unmap_file ( region );

	return ok;

}

bool loader::load_lines ( const binary& file, line_table& out ) {

	base::list < base::text > candidates;

	pdb_candidates ( file, candidates );

	for ( const base::text& candidate : candidates ) {

		if ( exists ( candidate.get ( ) ) && read_pdb_lines ( candidate.get ( ), file.debug_known ? file.debug_guid : nullptr, out ) )
			return true;

	}

	return false;

}

const loader::source_row* loader::find_source_row ( const line_table& table, uint32_t rva ) {

	int32_t low = 0;
	int32_t high = table.rows.count ( ) - 1;
	int32_t found = -1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;

		if ( table.rows [ static_cast < size_t > ( middle ) ].rva <= rva ) {

			found = middle;
			low = middle + 1;

		} else
			high = middle - 1;

	}

	return found >= 0 ? &table.rows [ static_cast < size_t > ( found ) ] : nullptr;

}
