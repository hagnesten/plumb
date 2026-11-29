#include "loader/golang/golang.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

namespace {

	constexpr uint32_t go_12 = 0xFFFFFFFBu;
	constexpr uint32_t go_116 = 0xFFFFFFFAu;
	constexpr uint32_t go_118 = 0xFFFFFFF0u;
	constexpr uint32_t go_120 = 0xFFFFFFF1u;

	bool known_magic ( uint32_t value ) {

		return value == go_12 || value == go_116 || value == go_118 || value == go_120;

	}

	bool plausible ( const loader::binary& file, uint64_t offset ) {

		if ( offset + 16 > file.size )
			return false;

		const uint8_t* at = file.data + offset;
		uint32_t magic = at [ 0 ] | ( at [ 1 ] << 8 ) | ( at [ 2 ] << 16 ) | ( static_cast < uint32_t > ( at [ 3 ] ) << 24 );

		return known_magic ( magic ) && at [ 4 ] == 0 && at [ 5 ] == 0 && ( at [ 6 ] == 1 || at [ 6 ] == 2 || at [ 6 ] == 4 ) && ( at [ 7 ] == 4 || at [ 7 ] == 8 );

	}

	using loader::go_reader_view;

	uint64_t word ( const go_reader_view& view, uint64_t at ) {

		uint64_t place = view.start + at;

		if ( place + view.pointer > view.limit )
			return 0;

		return view.pointer == 8 ? view.file->read64 ( place ) : view.file->read32 ( place );

	}

	uint32_t u32 ( const go_reader_view& view, uint64_t at ) {

		uint64_t place = view.start + at;

		return place + 4 <= view.limit ? view.file->read32 ( place ) : 0;

	}

	bool name_at ( const go_reader_view& view, uint64_t at, wchar_t* out, int32_t room ) {

		uint64_t place = view.start + at;
		int32_t length = 0;

		if ( place >= view.limit )
			return false;

		while ( place + static_cast < uint64_t > ( length ) < view.limit && length < room - 1 ) {

			uint8_t c = view.file->data [ place + static_cast < uint64_t > ( length ) ];

			if ( !c )
				break;

			if ( c < 0x20 || c > 0x7E )
				return false;

			out [ length ] = static_cast < wchar_t > ( c );
			length++;

		}

		out [ length ] = 0;

		return length > 0;

	}

}

bool loader::find_go_table ( const binary& file, go_table& out ) {

	const wchar_t* names [ 3 ] = { L".gopclntab", L"__gopclntab", L"runtime.pclntab" };

	for ( const section& item : file.sections ) {

		for ( const wchar_t* name : names ) {

			if ( base::same_text ( item.name, name ) && item.raw && plausible ( file, item.offset ) ) {

				out.offset = item.offset;
				out.size = item.raw;

				break;

			}

		}

		if ( out.size )
			break;

	}

	if ( !out.size && ( file.type == format::PE32 || file.type == format::PE64 || file.type == format::ELF32 || file.type == format::ELF64 || file.type == format::MACHO32 || file.type == format::MACHO64 ) ) {

		bool go_marker = false;
		const char* marker = "Go build";

		for ( const section& item : file.sections ) {

			if ( item.type != kind::CODE || !item.raw || go_marker )
				continue;

			for ( uint64_t at = item.offset; at + 8 <= item.offset + base::min ( item.raw, static_cast < uint64_t > ( 64 ) ) && at + 8 <= file.size && !go_marker; at++ ) {

				bool same = true;

				for ( int32_t k = 0; k < 8 && same; k++ )
					same = file.data [ at + static_cast < uint64_t > ( k ) ] == static_cast < uint8_t > ( marker [ k ] );

				go_marker = same;

			}

		}

		if ( !go_marker )
			return false;

		for ( const section& item : file.sections ) {

			if ( item.type == kind::CODE || !item.raw )
				continue;

			for ( uint64_t at = 0; at + 16 <= item.raw; at += 4 ) {

				if ( plausible ( file, item.offset + at ) ) {

					out.offset = item.offset + at;
					out.size = item.raw - at;

					break;

				}

			}

			if ( out.size )
				break;

		}

	}

	if ( !out.size )
		return false;

	const uint8_t* at = file.data + out.offset;

	out.magic = at [ 0 ] | ( at [ 1 ] << 8 ) | ( at [ 2 ] << 16 ) | ( static_cast < uint32_t > ( at [ 3 ] ) << 24 );
	out.quantum = at [ 6 ];
	out.pointer = at [ 7 ];

	return true;

}

int32_t loader::read_go_symbols ( binary& file ) {

	go_table table;

	if ( !find_go_table ( file, table ) )
		return 0;

	go_reader_view view = { &file, table.offset, base::min ( file.size, table.offset + table.size ), table.pointer };
	uint64_t p = table.pointer;
	uint64_t count = word ( view, 8 );
	uint64_t text_start = 0;
	uint64_t names_base = 0;
	uint64_t functions_base = 0;
	bool narrow = false;

	if ( table.magic == go_118 || table.magic == go_120 ) {

		text_start = word ( view, 8 + 2 * p );
		names_base = word ( view, 8 + 3 * p );
		functions_base = word ( view, 8 + 7 * p );
		narrow = true;

		if ( !text_start ) {

			for ( const section& item : file.sections ) {

				if ( base::same_text ( item.name, L".text" ) || base::same_text ( item.name, L"__text" ) ) {

					text_start = item.address;

					break;

				}

			}

		}

	} else if ( table.magic == go_116 ) {

		names_base = word ( view, 8 + 2 * p );
		functions_base = word ( view, 8 + 6 * p );

	} else
		functions_base = 8 + p;

	if ( !count || count > 4000000 || functions_base >= view.limit - view.start )
		return 0;

	base::list < uint64_t > known;

	for ( const symbol& item : file.functions )
		known.push ( item.address );

	base::sort ( known.data ( ), known.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	auto exists = [ & ] ( uint64_t address ) {

		int32_t low = 0;
		int32_t high = known.count ( ) - 1;

		while ( low <= high ) {

			int32_t middle = ( low + high ) / 2;

			if ( known [ static_cast < size_t > ( middle ) ] == address )
				return true;

			if ( known [ static_cast < size_t > ( middle ) ] < address )
				low = middle + 1;
			else
				high = middle - 1;

		}

		return false;

	};

	int32_t added = 0;
	wchar_t name [ 512 ];

	for ( uint64_t i = 0; i < count; i++ ) {

		uint64_t entry = 0;
		uint64_t function = 0;

		if ( narrow ) {

			entry = text_start + u32 ( view, functions_base + i * 8 );
			function = functions_base + u32 ( view, functions_base + i * 8 + 4 );

		} else {

			entry = word ( view, functions_base + i * 2 * p );
			function = ( table.magic == go_12 ? 0 : functions_base ) + word ( view, functions_base + i * 2 * p + p );

		}

		int32_t name_offset = static_cast < int32_t > ( u32 ( view, function + ( narrow ? 4 : p ) ) );

		if ( !entry || name_offset < 0 || !name_at ( view, names_base + static_cast < uint64_t > ( name_offset ), name, 512 ) )
			continue;

		if ( exists ( entry ) )
			continue;

		symbol& made = file.functions.emplace ( );

		made.name.set ( name );
		made.address = entry;
		made.type = symbol_kind::DEBUG;
		added++;

	}

	if ( added )
		file.notes.push ( base::text ( base::writer ( ).add ( L"Recovered " ).grouped ( static_cast < uint64_t > ( added ) ).add ( L" Go function names from the pclntab." ).text ( ) ) );

	return added;

}
