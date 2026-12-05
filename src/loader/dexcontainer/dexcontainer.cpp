#include "loader/dexcontainer/dexcontainer.h"

const wchar_t* const loader::dex_oat_isas [ 9 ] = { L"none", L"arm", L"arm64", L"thumb2", L"x86", L"x86-64", L"mips", L"mips64", L"riscv64" };

uint64_t loader::dex_raw ( const uint8_t* data, uint64_t size, uint64_t at, uint32_t width ) {

	if ( at > size || width > size - at )
		return 0;

	uint64_t value = 0;

	for ( uint32_t k = 0; k < width; k++ )
		value |= static_cast < uint64_t > ( data [ at + k ] ) << ( k * 8 );

	return value;

}

void loader::dex_span_name ( base::writer& out, int32_t index ) {

	out.add ( L"classes" );

	if ( index > 0 )
		out.number ( index + 1 );

	out.add ( L".dex" );

}

bool loader::dex_span_add ( base::list < dex_span >& out, const uint8_t* data, uint64_t size, uint64_t at, uint64_t limit, const wchar_t* name ) {

	if ( at >= size || limit > size || at >= limit || !dex_any_header ( data + at, limit - at ) )
		return false;

	for ( const dex_span& item : out ) {

		if ( item.offset == at )
			return false;

	}

	dex_span& made = out.emplace ( );

	made.offset = at;
	made.size = dex_declared_size ( data + at, limit - at );
	made.extent = dex_extent ( data + at, limit - at );

	if ( name )
		made.name.set ( name );
	else {

		base::writer text;

		dex_span_name ( text, out.count ( ) - 1 );
		made.name.set ( text.text ( ) );

	}

	return true;

}

void loader::dex_carve ( const uint8_t* data, uint64_t size, uint64_t from, uint64_t to, base::list < dex_span >& out ) {

	to = base::min ( to, size );

	for ( uint64_t at = ( from + 3 ) & ~3ull; at + 0x70 <= to; ) {

		if ( dex_span_add ( out, data, size, at, size, nullptr ) ) {

			at = ( at + base::max ( out.back ( ).size, static_cast < uint64_t > ( 4 ) ) + 3 ) & ~3ull;

			continue;

		}

		at += 4;

	}

}

bool loader::dex_vdex_spans ( const uint8_t* data, uint64_t size, base::list < dex_span >& out, base::writer& kind ) {

	if ( size < 28 || data [ 0 ] != 'v' || data [ 1 ] != 'd' || data [ 2 ] != 'e' || data [ 3 ] != 'x' || data [ 7 ] != 0 )
		return false;

	for ( int32_t i = 4; i < 7; i++ ) {

		if ( data [ i ] < '0' || data [ i ] > '9' )
			return false;

	}

	uint32_t version = static_cast < uint32_t > ( ( data [ 4 ] - '0' ) * 100 + ( data [ 5 ] - '0' ) * 10 + ( data [ 6 ] - '0' ) );

	kind.add ( L"vdex " );

	for ( int32_t i = 4; i < 7; i++ )
		kind.add ( static_cast < wchar_t > ( data [ i ] ) );

	kind.add ( L" container" );

	if ( version >= 27 ) {

		uint32_t sections = static_cast < uint32_t > ( dex_raw ( data, size, 8, 4 ) );
		uint64_t dex_at = 0;
		uint64_t dex_size = 0;
		uint32_t count = 0;

		if ( !sections || sections > 64 || 12 + sections * 12ull > size )
			return false;

		for ( uint32_t s = 0; s < sections; s++ ) {

			uint64_t at = 12 + s * 12ull;
			uint32_t type = static_cast < uint32_t > ( dex_raw ( data, size, at, 4 ) );
			uint64_t offset = dex_raw ( data, size, at + 4, 4 );
			uint64_t length = dex_raw ( data, size, at + 8, 4 );

			if ( type == 0 )
				count = static_cast < uint32_t > ( length / 4 );
			else if ( type == 1 ) {

				dex_at = offset;
				dex_size = length;

			}

		}

		if ( !dex_size || dex_at + dex_size > size )
			return false;

		uint64_t end = dex_at + dex_size;

		for ( uint64_t at = dex_at; at < end && static_cast < uint32_t > ( out.count ( ) ) < base::max ( count, 1u ); ) {

			if ( !dex_span_add ( out, data, size, at, end, nullptr ) )
				break;

			at = ( at + base::max ( out.back ( ).size, static_cast < uint64_t > ( 4 ) ) + 3 ) & ~3ull;

		}

		return !out.empty ( );

	}

	if ( version >= 19 ) {

		uint32_t count = static_cast < uint32_t > ( dex_raw ( data, size, 12, 4 ) );

		if ( data [ 8 ] == '0' && data [ 9 ] == '0' && data [ 10 ] == '0' )
			return false;

		if ( !count || count > 4096 )
			return false;

		uint64_t head = 28 + count * 4ull;
		uint64_t dex_size = dex_raw ( data, size, head, 4 );
		uint64_t shared_size = dex_raw ( data, size, head + 4, 4 );
		uint64_t begin = head + 12;
		uint64_t end = begin + dex_size;
		uint64_t shared_end = base::min ( end + shared_size, size );

		if ( end > size )
			return false;

		for ( uint64_t at = begin + 4; at < end && static_cast < uint32_t > ( out.count ( ) ) < count; ) {

			if ( !dex_span_add ( out, data, size, at, shared_end, nullptr ) )
				break;

			at = ( ( at + base::max ( out.back ( ).size, static_cast < uint64_t > ( 4 ) ) + 3 ) & ~3ull ) + 4;

		}

		return !out.empty ( );

	}

	if ( version == 6 ) {

		uint32_t count = static_cast < uint32_t > ( dex_raw ( data, size, 8, 4 ) );
		uint64_t dex_size = dex_raw ( data, size, 12, 4 );
		uint64_t begin = 24 + count * 4ull;
		uint64_t end = base::min ( begin + dex_size, size );

		for ( uint64_t at = begin; at < end && static_cast < uint32_t > ( out.count ( ) ) < count; ) {

			if ( !dex_span_add ( out, data, size, at, end, nullptr ) )
				break;

			at = ( at + base::max ( out.back ( ).size, static_cast < uint64_t > ( 4 ) ) + 3 ) & ~3ull;

		}

		return !out.empty ( );

	}

	dex_carve ( data, size, 12, size, out );

	return !out.empty ( );

}

bool loader::dex_elf_symbol ( const uint8_t* data, uint64_t size, const char* name, uint64_t& offset ) {

	if ( size < 0x34 || data [ 0 ] != 0x7F || data [ 1 ] != 'E' || data [ 2 ] != 'L' || data [ 3 ] != 'F' || data [ 5 ] != 1 )
		return false;

	bool wide = data [ 4 ] == 2;
	uint64_t table = wide ? dex_raw ( data, size, 0x28, 8 ) : dex_raw ( data, size, 0x20, 4 );
	uint64_t entry = dex_raw ( data, size, wide ? 0x3A : 0x2E, 2 );
	uint64_t count = dex_raw ( data, size, wide ? 0x3C : 0x30, 2 );

	if ( !table || entry < ( wide ? 64u : 40u ) || count > 4096 || table + entry * count > size )
		return false;

	auto field = [ & ] ( uint64_t section, uint32_t wide_at, uint32_t narrow_at ) {

		uint64_t at = table + section * entry;

		return wide ? dex_raw ( data, size, at + wide_at, 8 ) : dex_raw ( data, size, at + narrow_at, 4 );

	};

	for ( uint64_t s = 0; s < count; s++ ) {

		uint64_t at = table + s * entry;
		uint32_t type = static_cast < uint32_t > ( dex_raw ( data, size, at + 4, 4 ) );

		if ( type != 2 && type != 11 )
			continue;

		uint64_t symbols = field ( s, 0x18, 0x10 );
		uint64_t length = field ( s, 0x20, 0x14 );
		uint64_t link = dex_raw ( data, size, at + ( wide ? 0x28 : 0x18 ), 4 );
		uint64_t step = field ( s, 0x38, 0x24 );

		if ( link >= count || step < ( wide ? 24u : 16u ) || symbols + length > size )
			continue;

		uint64_t strings = field ( link, 0x18, 0x10 );
		uint64_t strings_size = field ( link, 0x20, 0x14 );

		for ( uint64_t k = 0; k + step <= length; k += step ) {

			uint64_t symbol = symbols + k;
			uint64_t text = strings + dex_raw ( data, size, symbol, 4 );
			bool same = text < size && text < strings + strings_size;

			for ( uint32_t c = 0; same; c++ ) {

				if ( text + c >= size || data [ text + c ] != static_cast < uint8_t > ( name [ c ] ) ) {

					same = false;

					break;

				}

				if ( !name [ c ] )
					break;

			}

			if ( !same )
				continue;

			uint64_t value = wide ? dex_raw ( data, size, symbol + 8, 8 ) : dex_raw ( data, size, symbol + 4, 4 );

			for ( uint64_t h = 0; h < count; h++ ) {

				uint32_t kind = static_cast < uint32_t > ( dex_raw ( data, size, table + h * entry + 4, 4 ) );
				uint64_t address = field ( h, 0x10, 0x0C );
				uint64_t start = field ( h, 0x18, 0x10 );
				uint64_t span = field ( h, 0x20, 0x14 );

				if ( kind == 8 || !address || value < address || value >= address + span )
					continue;

				offset = start + ( value - address );

				return offset < size;

			}

			offset = value;

			return value < size;

		}

	}

	return false;

}

bool loader::dex_oat_record ( const uint8_t* data, uint64_t size, uint64_t oat, uint64_t at, uint64_t& dex, uint32_t& length ) {

	length = static_cast < uint32_t > ( dex_raw ( data, size, at, 4 ) );

	if ( !length || length > 4096 || at + 12 + length > size )
		return false;

	for ( uint32_t k = 0; k < length; k++ ) {

		uint8_t c = data [ at + 4 + k ];

		if ( c < 0x20 || c > 0x7E )
			return false;

	}

	dex = oat + dex_raw ( data, size, at + 8 + length, 4 );

	return dex < size && dex_any_header ( data + dex, size - dex );

}

bool loader::dex_oat_spans ( const uint8_t* data, uint64_t size, base::list < dex_span >& out, base::writer& kind ) {

	uint64_t oat = 0;

	if ( !dex_elf_symbol ( data, size, "oatdata", oat ) || oat + 32 > size )
		return false;

	if ( data [ oat ] != 'o' || data [ oat + 1 ] != 'a' || data [ oat + 2 ] != 't' || data [ oat + 3 ] != '\n' )
		return false;

	uint32_t isa = static_cast < uint32_t > ( dex_raw ( data, size, oat + 12, 4 ) );
	uint32_t count = static_cast < uint32_t > ( dex_raw ( data, size, oat + 20, 4 ) );

	if ( !count || count > 4096 )
		return false;

	kind.add ( L"OAT " );

	for ( int32_t i = 4; i < 7; i++ )
		kind.add ( static_cast < wchar_t > ( data [ oat + i ] >= '0' && data [ oat + i ] <= '9' ? data [ oat + i ] : '?' ) );

	kind.add ( L" file (" ).add ( data [ 4 ] == 2 ? L"ELF64" : L"ELF32" ).add ( L", " ).add ( isa < 9 ? dex_oat_isas [ isa ] : L"unknown" ).add ( L")" );

	uint64_t starts [ 2 ] = { oat + dex_raw ( data, size, oat + 24, 4 ), oat + 72 + dex_raw ( data, size, oat + 68, 4 ) };

	for ( uint64_t first : starts ) {

		uint64_t at = first;
		uint64_t dex = 0;
		uint32_t length = 0;

		if ( !dex_oat_record ( data, size, oat, at, dex, length ) )
			continue;

		while ( static_cast < uint32_t > ( out.count ( ) ) < count ) {

			wchar_t name [ 260 ];
			const uint8_t* text = data + at + 4;
			uint32_t slash = 0;

			for ( uint32_t k = 0; k < length; k++ ) {

				if ( text [ k ] == '/' || text [ k ] == ':' || text [ k ] == '!' )
					slash = k + 1;

			}

			uint32_t shown = base::min ( length - slash, 259u );

			for ( uint32_t k = 0; k < shown; k++ )
				name [ k ] = static_cast < wchar_t > ( text [ slash + k ] );

			name [ shown ] = 0;

			if ( !dex_span_add ( out, data, size, dex, size, name ) )
				break;

			uint64_t classes = dex_raw ( data, size, dex + 96, 4 );
			uint64_t from = at + 12 + length;
			uint64_t until = base::min ( from + 64 + classes * 4, size );
			bool next = false;

			for ( uint64_t probe = from; probe < until && !next; probe++ ) {

				uint64_t found = 0;
				uint32_t span = 0;

				if ( dex_oat_record ( data, size, oat, probe, found, span ) && found != dex ) {

					at = probe;
					dex = found;
					length = span;
					next = true;

				}

			}

			if ( !next )
				break;

		}

		if ( !out.empty ( ) )
			break;

	}

	if ( out.empty ( ) ) {

		uint64_t last = 0;

		if ( !dex_elf_symbol ( data, size, "oatlastword", last ) || last <= oat )
			last = size;

		dex_carve ( data, size, oat, last, out );

	}

	return !out.empty ( );

}

bool loader::dex_oat_file ( const uint8_t* data, uint64_t size ) {

	base::list < dex_span > spans;
	base::writer kind;

	return dex_oat_spans ( data, size, spans, kind );

}

bool loader::dex_container_spans ( const uint8_t* data, uint64_t size, base::list < dex_span >& out, base::writer& kind ) {

	out.clear ( );
	kind.clear ( );

	if ( dex_vdex_spans ( data, size, out, kind ) )
		return true;

	out.clear ( );
	kind.clear ( );

	if ( dex_oat_spans ( data, size, out, kind ) )
		return true;

	out.clear ( );
	kind.clear ( );

	if ( dex_odex_spans ( data, size, out, kind ) )
		return true;

	out.clear ( );
	kind.clear ( );

	return false;

}

bool loader::dex_odex_spans ( const uint8_t* data, uint64_t size, base::list < dex_span >& out, base::writer& kind ) {

	if ( size < 0x28 + 0x70 || data [ 0 ] != 'd' || data [ 1 ] != 'e' || data [ 2 ] != 'y' || data [ 3 ] != '\n' || data [ 7 ] != 0 )
		return false;

	uint64_t dex_at = dex_raw ( data, size, 8, 4 );
	uint64_t dex_size = dex_raw ( data, size, 12, 4 );
	uint64_t deps_size = dex_raw ( data, size, 20, 4 );
	uint64_t opt_size = dex_raw ( data, size, 28, 4 );

	if ( dex_at < 0x28 || !dex_size || dex_at + dex_size > size || !dex_span_add ( out, data, size, dex_at, dex_at + dex_size, L"classes.dex" ) )
		return false;

	kind.add ( L"Dalvik odex " );

	for ( int32_t i = 4; i < 7; i++ )
		kind.add ( static_cast < wchar_t > ( data [ i ] >= '0' && data [ i ] <= '9' ? data [ i ] : '?' ) );

	kind.add ( L" (" ).grouped ( deps_size ).add ( L" bytes of dependencies, " ).grouped ( opt_size ).add ( L" bytes of optimizer data)" );

	return true;

}