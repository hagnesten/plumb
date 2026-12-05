#include "loader/unreal/detect/detect.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

bool loader::unreal_find_text ( const binary& file, const uint8_t* text, uint32_t length, uint64_t& address ) {

	for ( const section& item : file.sections ) {

		if ( item.execute || !item.raw || item.offset >= file.size || item.type == kind::HEADER )
			continue;

		uint64_t end = base::min ( item.offset + item.raw, file.size );

		for ( uint64_t at = item.offset + 1; at + length < end; at++ ) {

			if ( file.data [ at ] != text [ 0 ] || file.data [ at - 1 ] || file.data [ at + length ] )
				continue;

			bool same = true;

			for ( uint32_t k = 1; k < length && same; k++ )
				same = file.data [ at + k ] == text [ k ];

			if ( same && file.address_of ( at, address ) )
				return true;

		}

	}

	return false;

}

bool loader::unreal_version ( const binary& file, wchar_t* out, int32_t room ) {

	static const char* const marks [ 2 ] = { "++UE5+Release-", "++UE4+Release-" };

	out [ 0 ] = 0;

	for ( const section& item : file.sections ) {

		if ( item.execute || !item.raw || item.offset >= file.size )
			continue;

		uint64_t end = base::min ( item.offset + item.raw, file.size );

		for ( int32_t wide = 0; wide < 2; wide++ ) {

			uint64_t step = wide ? 2 : 1;

			for ( int32_t m = 0; m < 2; m++ ) {

				const char* mark = marks [ m ];
				uint64_t length = 14;

				for ( uint64_t at = item.offset; at + length * step + 8 < end; at++ ) {

					bool same = true;

					for ( uint64_t k = 0; k < length && same; k++ )
						same = file.data [ at + k * step ] == static_cast < uint8_t > ( mark [ k ] ) && ( !wide || !file.data [ at + k * step + 1 ] );

					if ( !same )
						continue;

					int32_t n = 0;

					for ( uint64_t k = at + length * step; k < end && n < room - 1; k += step ) {

						uint8_t c = file.data [ k ];

						if ( !( ( c >= '0' && c <= '9' ) || c == '.' ) )
							break;

						out [ n++ ] = static_cast < wchar_t > ( c );

					}

					out [ n ] = 0;

					if ( n )
						return true;

				}

			}

		}

	}

	return false;

}

uint64_t loader::unreal_function_start ( const binary& file, uint64_t address ) {

	if ( file.type != format::PE64 || file.directory_count < 4 || !file.directories [ 3 ].address )
		return 0;

	uint64_t table = 0;

	if ( !file.offset_of ( file.base + file.directories [ 3 ].address, table ) )
		return 0;

	uint32_t count = file.directories [ 3 ].size / 12;
	uint32_t rva = static_cast < uint32_t > ( address - file.base );

	auto field = [ & ] ( uint64_t at ) {

		return at + 4 <= file.size ? static_cast < uint32_t > ( file.data [ at ] | file.data [ at + 1 ] << 8 | file.data [ at + 2 ] << 16 | static_cast < uint32_t > ( file.data [ at + 3 ] ) << 24 ) : 0u;

	};

	int32_t low = 0;
	int32_t high = static_cast < int32_t > ( count ) - 1;
	uint32_t begin = 0;
	uint32_t unwind = 0;
	bool found = false;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t at = table + static_cast < uint64_t > ( middle ) * 12;
		uint32_t start = field ( at );
		uint32_t stop = field ( at + 4 );

		if ( rva < start )
			high = middle - 1;
		else if ( rva >= stop )
			low = middle + 1;
		else {

			begin = start;
			unwind = field ( at + 8 );
			found = true;

			break;

		}

	}

	for ( int32_t depth = 0; found && depth < 8; depth++ ) {

		uint64_t info = 0;

		if ( !file.offset_of ( file.base + ( unwind & ~1u ), info ) || info + 4 > file.size )
			break;

		uint8_t flags = file.data [ info ] >> 3;
		uint8_t codes = file.data [ info + 2 ];

		if ( !( flags & 4 ) )
			break;

		uint64_t chained = info + 4 + ( ( static_cast < uint64_t > ( codes ) + 1 ) & ~1ull ) * 2;

		begin = field ( chained );
		unwind = field ( chained + 8 );

	}

	return found ? file.base + begin : 0;

}

int32_t loader::unreal_rip_targets ( const binary& file, uint64_t target, base::list < uint64_t >& sites ) {

	sites.clear ( );

	for ( const section& item : file.sections ) {

		if ( !item.execute || !item.raw || item.offset >= file.size )
			continue;

		uint64_t end = base::min ( item.offset + item.raw, file.size );

		for ( uint64_t at = item.offset; at + 7 <= end; at++ ) {

			uint8_t rex = file.data [ at ];

			if ( ( rex != 0x48 && rex != 0x4C ) || file.data [ at + 1 ] != 0x8D || ( file.data [ at + 2 ] & 0xC7 ) != 0x05 )
				continue;

			int32_t displacement = static_cast < int32_t > ( file.data [ at + 3 ] | file.data [ at + 4 ] << 8 | file.data [ at + 5 ] << 16 | static_cast < uint32_t > ( file.data [ at + 6 ] ) << 24 );
			uint64_t here = item.address + ( at - item.offset );

			if ( here + 7 + static_cast < uint64_t > ( static_cast < int64_t > ( displacement ) ) == target )
				sites.push ( here );

		}

	}

	return sites.count ( );

}

int32_t loader::unreal_callers ( const binary& file, uint64_t function, base::list < uint64_t >& sites ) {

	sites.clear ( );

	for ( const section& item : file.sections ) {

		if ( !item.execute || !item.raw || item.offset >= file.size )
			continue;

		uint64_t end = base::min ( item.offset + item.raw, file.size );

		for ( uint64_t at = item.offset; at + 5 <= end; at++ ) {

			if ( file.data [ at ] != 0xE8 )
				continue;

			int32_t displacement = static_cast < int32_t > ( file.data [ at + 1 ] | file.data [ at + 2 ] << 8 | file.data [ at + 3 ] << 16 | static_cast < uint32_t > ( file.data [ at + 4 ] ) << 24 );
			uint64_t here = item.address + ( at - item.offset );

			if ( here + 5 + static_cast < uint64_t > ( static_cast < int64_t > ( displacement ) ) == function && sites.count ( ) < 64 )
				sites.push ( here );

		}

	}

	return sites.count ( );

}

uint64_t loader::unreal_lea_rcx_before ( const binary& file, uint64_t site ) {

	uint64_t offset = 0;

	if ( !file.offset_of ( site, offset ) )
		return 0;

	for ( uint64_t back = 7; back <= 48 && back <= offset; back++ ) {

		uint64_t at = offset - back;

		if ( file.data [ at ] != 0x48 || file.data [ at + 1 ] != 0x8D || file.data [ at + 2 ] != 0x0D )
			continue;

		int32_t displacement = static_cast < int32_t > ( file.data [ at + 3 ] | file.data [ at + 4 ] << 8 | file.data [ at + 5 ] << 16 | static_cast < uint32_t > ( file.data [ at + 6 ] ) << 24 );

		return site - back + 7 + static_cast < uint64_t > ( static_cast < int64_t > ( displacement ) );

	}

	return 0;

}

uint64_t loader::unreal_object_array ( const binary& file ) {

	base::list < uint64_t > found;
	base::list < int32_t > votes;

	for ( const section& item : file.sections ) {

		if ( !item.execute || !item.raw || item.offset >= file.size )
			continue;

		uint64_t end = base::min ( item.offset + item.raw, file.size );

		for ( uint64_t at = item.offset; at + 15 <= end; at++ ) {

			const uint8_t* p = file.data + at;

			if ( p [ 0 ] != 0x48 || p [ 1 ] != 0x8B || p [ 2 ] != 0x05 || p [ 7 ] != 0x48 || p [ 8 ] != 0x8B || p [ 9 ] != 0x0C || p [ 10 ] != 0xC8 || ( p [ 11 ] != 0x48 && p [ 11 ] != 0x4C ) || p [ 12 ] != 0x8D || p [ 14 ] != 0xD1 )
				continue;

			int32_t displacement = static_cast < int32_t > ( p [ 3 ] | p [ 4 ] << 8 | p [ 5 ] << 16 | static_cast < uint32_t > ( p [ 6 ] ) << 24 );
			uint64_t target = item.address + ( at - item.offset ) + 7 + static_cast < uint64_t > ( static_cast < int64_t > ( displacement ) );
			bool known = false;

			for ( int32_t k = 0; k < found.count ( ) && !known; k++ ) {

				if ( found [ static_cast < size_t > ( k ) ] == target ) {

					votes [ static_cast < size_t > ( k ) ]++;
					known = true;

				}

			}

			if ( !known && found.count ( ) < 64 ) {

				found.push ( target );
				votes.push ( 1 );

			}

		}

	}

	int32_t best = -1;

	for ( int32_t k = 0; k < found.count ( ); k++ ) {

		if ( best < 0 || votes [ static_cast < size_t > ( k ) ] > votes [ static_cast < size_t > ( best ) ] )
			best = k;

	}

	return best >= 0 ? found [ static_cast < size_t > ( best ) ] - 0x10 : 0;

}

bool loader::unreal_detect ( const binary& file, unreal_globals& out ) {

	out = unreal_globals ( );

	static const uint8_t byte_property [ 12 ] = { 'B', 'y', 't', 'e', 'P', 'r', 'o', 'p', 'e', 'r', 't', 'y' };
	uint64_t text = 0;

	if ( file.type != format::PE64 || file.size < 0x1000000 || !unreal_find_text ( file, byte_property, 12, text ) )
		return false;

	out.engine = true;
	unreal_version ( file, out.version, 32 );

	base::list < uint64_t > sites;
	base::list < uint64_t > candidates;
	base::list < int32_t > votes;

	unreal_rip_targets ( file, text, sites );

	for ( uint64_t site : sites ) {

		uint64_t function = unreal_function_start ( file, site );
		base::list < uint64_t > calls;

		if ( !function )
			continue;

		unreal_callers ( file, function, calls );

		for ( uint64_t call : calls ) {

			uint64_t candidate = unreal_lea_rcx_before ( file, call );
			int32_t place = candidate ? file.section_at ( candidate ) : -1;

			if ( place < 0 || file.sections [ static_cast < size_t > ( place ) ].execute )
				continue;

			bool known = false;

			for ( int32_t k = 0; k < candidates.count ( ) && !known; k++ ) {

				if ( candidates [ static_cast < size_t > ( k ) ] == candidate ) {

					votes [ static_cast < size_t > ( k ) ]++;
					known = true;

				}

			}

			if ( !known ) {

				candidates.push ( candidate );
				votes.push ( 1 );

			}

			out.constructor = function;

		}

	}

	int32_t best = -1;

	for ( int32_t k = 0; k < candidates.count ( ); k++ ) {

		if ( best < 0 || votes [ static_cast < size_t > ( k ) ] > votes [ static_cast < size_t > ( best ) ] )
			best = k;

	}

	out.names = best >= 0 ? candidates [ static_cast < size_t > ( best ) ] : 0;
	out.objects = unreal_object_array ( file );

	return true;

}

bool loader::unreal_apply ( binary& file ) {

	unreal_globals globals;

	if ( !unreal_detect ( file, globals ) )
		return false;

	auto label = [ & ] ( uint64_t address, const wchar_t* text ) {

		if ( !address )
			return;

		symbol& made = file.labels.emplace ( );

		made.name.set ( text );
		made.address = address;
		made.type = symbol_kind::DEBUG;

	};

	label ( globals.names, L"GNames" );
	label ( globals.objects, L"GUObjectArray" );
	base::sort ( file.labels.data ( ), file.labels.count ( ), [ ] ( const symbol& a, const symbol& b ) { return a.address < b.address; } );

	if ( globals.constructor ) {

		bool known = false;

		for ( symbol& item : file.functions ) {

			if ( item.address == globals.constructor ) {

				item.name.set ( L"FNamePool::FNamePool" );
				known = true;

			}

		}

		if ( !known ) {

			symbol& made = file.functions.emplace ( );

			made.name.set ( L"FNamePool::FNamePool" );
			made.address = globals.constructor;
			made.type = symbol_kind::DEBUG;

		}

	}

	base::writer line;

	line.add ( L"Unreal Engine" ).add ( globals.version [ 0 ] ? L" " : L"" ).add ( globals.version );

	if ( globals.names )
		line.add ( L": FNamePool GNames at 0x" ).hex ( globals.names );

	if ( globals.objects )
		line.add ( globals.names ? L", GUObjectArray at 0x" : L": GUObjectArray at 0x" ).hex ( globals.objects );

	if ( !globals.names && !globals.objects )
		line.add ( L" binary; GNames and GUObjectArray weren't located" );

	line.add ( L"." );
	file.notes.push ( base::text ( line.text ( ) ) );

	return true;

}