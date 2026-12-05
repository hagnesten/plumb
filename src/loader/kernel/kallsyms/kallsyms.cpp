#include "loader/kernel/kallsyms/kallsyms.h"
#include "base/strings/strings.h"

uint16_t loader::kallsyms_reader::u16 ( uint64_t at ) const {

	if ( at + 2 > size )
		return 0;

	return big ? static_cast < uint16_t > ( data [ at ] << 8 | data [ at + 1 ] ) : static_cast < uint16_t > ( data [ at ] | data [ at + 1 ] << 8 );

}

uint32_t loader::kallsyms_reader::u32 ( uint64_t at ) const {

	if ( at + 4 > size )
		return 0;

	uint32_t value = 0;

	for ( int32_t i = 0; i < 4; i++ )
		value |= static_cast < uint32_t > ( data [ at + static_cast < uint64_t > ( big ? 3 - i : i ) ] ) << ( i * 8 );

	return value;

}

uint64_t loader::kallsyms_reader::u64 ( uint64_t at ) const {

	if ( at + 8 > size )
		return 0;

	uint64_t value = 0;

	for ( int32_t i = 0; i < 8; i++ )
		value |= static_cast < uint64_t > ( data [ at + static_cast < uint64_t > ( big ? 7 - i : i ) ] ) << ( i * 8 );

	return value;

}

uint64_t loader::kallsyms_reader::word ( uint64_t at ) const {

	return wide ? u64 ( at ) : u32 ( at );

}

bool loader::kallsyms_tokens ( const kallsyms_reader& r, uint64_t digits, kallsyms_layout& out ) {

	uint64_t start = digits;

	for ( int32_t k = 0; k < 0x30; k++ ) {

		if ( start < 2 || r.data [ start - 1 ] )
			return false;

		uint64_t s = start - 1;

		while ( s > 0 && r.data [ s - 1 ] && start - s < 80 )
			s--;

		if ( s == start - 1 || start - s >= 80 )
			return false;

		start = s;

	}

	uint64_t at = start;

	for ( int32_t i = 0; i < 256; i++ ) {

		out.token_offset [ i ] = at - start;

		uint64_t length = 0;

		while ( at < r.size && r.data [ at ] ) {

			if ( r.data [ at ] < 0x20 || r.data [ at ] > 0x7E || ++length > 64 )
				return false;

			at++;

		}

		if ( !length || at >= r.size )
			return false;

		at++;

	}

	for ( int32_t k = 0; k < 10; k++ ) {

		uint64_t place = start + out.token_offset [ 0x30 + k ];

		if ( r.data [ place ] != '0' + k || r.data [ place + 1 ] )
			return false;

	}

	for ( uint64_t index = at; index < at + 16 && index + 512 <= r.size; index++ ) {

		bool same = true;

		for ( int32_t i = 0; i < 256 && same; i++ )
			same = r.u16 ( index + static_cast < uint64_t > ( i ) * 2 ) == out.token_offset [ i ];

		if ( same ) {

			out.token_table = start;
			out.token_index = index;

			return true;

		}

	}

	return false;

}

uint64_t loader::kallsyms_walk ( const kallsyms_reader& r, uint64_t at, uint32_t entries ) {

	for ( uint32_t i = 0; i < entries; i++ ) {

		if ( at >= r.size )
			return 0;

		uint64_t length = r.data [ at ];

		if ( length & 0x80 ) {

			if ( at + 1 >= r.size )
				return 0;

			length = ( length & 0x7F ) | static_cast < uint64_t > ( r.data [ at + 1 ] ) << 7;
			at += 2;

		} else
			at++;

		if ( !length )
			return 0;

		at += length;

	}

	return at <= r.size ? at : 0;

}

bool loader::kallsyms_markers ( const kallsyms_reader& r, kallsyms_layout& out ) {

	uint64_t w = static_cast < uint64_t > ( out.marker_size );
	uint64_t end = out.markers;
	uint64_t previous = ~0ull;
	uint32_t count = 0;

	for ( uint64_t at = end; at >= w && count < 0x10000; ) {

		at -= w;

		uint64_t value = w == 8 ? r.u64 ( at ) : r.u32 ( at );

		if ( value >= previous )
			return false;

		count++;

		if ( !value ) {

			out.markers = at;
			out.marker_count = count;

			return true;

		}

		previous = value;

	}

	return false;

}

bool loader::kallsyms_count ( const kallsyms_reader& r, kallsyms_layout& out ) {

	uint64_t w = static_cast < uint64_t > ( out.marker_size );
	uint32_t m = out.marker_count;
	uint64_t last = w == 8 ? r.u64 ( out.markers + ( m - 1 ) * w ) : r.u32 ( out.markers + ( m - 1 ) * w );
	uint64_t align = r.wide ? 8 : 4;
	uint32_t low = ( m - 1 ) * 256 + 1;
	uint32_t high = m * 256;

	if ( out.markers < last + 8 )
		return false;

	uint64_t top = ( out.markers - last - 4 ) & ~3ull;
	uint64_t floor = top > 0x40000 ? top - 0x40000 : 0;

	for ( uint64_t s = top; s >= floor && s + 4 <= r.size; s -= 4 ) {

		uint32_t value = r.u32 ( s );

		if ( value >= low && value <= high ) {

			uint64_t names = ( s + 4 + align - 1 ) & ~( align - 1 );

			if ( names + last <= out.markers ) {

				bool good = kallsyms_walk ( r, names, ( m - 1 ) * 256 ) == names + last;

				if ( good && m > 1 ) {

					uint64_t second = w == 8 ? r.u64 ( out.markers + w ) : r.u32 ( out.markers + w );

					good = kallsyms_walk ( r, names, 256 ) == names + second;

				}

				uint64_t end = good ? kallsyms_walk ( r, names, value ) : 0;

				if ( good && end && end <= out.markers && out.markers - end < align ) {

					out.count = value;
					out.count_at = s;
					out.names = names;

					return true;

				}

			}

		}

		if ( s < 4 )
			break;

	}

	return false;

}

bool loader::kernel_address ( const kallsyms_reader& r, uint64_t value ) {

	return r.wide ? ( value >> 48 ) == 0xFFFF : value >= 0x80000000ull;

}

bool loader::kallsyms_addresses ( const kallsyms_reader& r, kallsyms_layout& out ) {

	uint64_t align = r.wide ? 8 : 4;
	uint64_t span = static_cast < uint64_t > ( out.count ) * 4;
	uint64_t span_aligned = ( span + align - 1 ) & ~( align - 1 );

	auto sorted = [ & ] ( uint64_t offsets, uint64_t base ) {

		if ( !kernel_address ( r, base ) || offsets + span > r.size )
			return false;

		uint64_t previous = 0;
		uint32_t backwards = 0;

		for ( uint32_t i = 0; i < out.count; i++ ) {

			int32_t delta = static_cast < int32_t > ( r.u32 ( offsets + static_cast < uint64_t > ( i ) * 4 ) );
			uint64_t address = delta >= 0 ? base + static_cast < uint64_t > ( delta ) : base - 1 - static_cast < uint64_t > ( delta );

			if ( address < previous )
				backwards++;

			previous = address;

		}

		return backwards <= out.count / 100;

	};

	uint64_t after = ( out.token_index + 512 + align - 1 ) & ~( align - 1 );
	uint64_t base_after = after + span_aligned;

	if ( base_after + align <= r.size && sorted ( after, r.word ( base_after ) ) ) {

		out.offsets = after;
		out.relative_base = r.word ( base_after );

		return true;

	}

	if ( out.count_at >= align + span_aligned ) {

		uint64_t base_at = out.count_at - align;
		uint64_t before = base_at - span_aligned;

		if ( sorted ( before, r.word ( base_at ) ) ) {

			out.offsets = before;
			out.relative_base = r.word ( base_at );

			return true;

		}

	}

	uint64_t table = static_cast < uint64_t > ( out.count ) * align;

	if ( out.count_at >= table ) {

		uint64_t start = out.count_at - table;
		uint64_t previous = 0;
		uint32_t backwards = 0;
		uint32_t outside = 0;

		for ( uint32_t i = 0; i < out.count; i++ ) {

			uint64_t address = r.word ( start + static_cast < uint64_t > ( i ) * align );

			backwards += address < previous ? 1 : 0;
			outside += kernel_address ( r, address ) ? 0 : 1;
			previous = address;

		}

		if ( backwards <= out.count / 100 && outside <= out.count / 10 ) {

			out.offsets = start;
			out.absolute = true;

			return true;

		}

	}

	return false;

}

bool loader::kallsyms_find ( const kallsyms_reader& r, kallsyms_layout& out ) {

	static const uint8_t digits [ 20 ] = { '0', 0, '1', 0, '2', 0, '3', 0, '4', 0, '5', 0, '6', 0, '7', 0, '8', 0, '9', 0 };

	for ( uint64_t at = 1; at + 20 <= r.size; at++ ) {

		if ( r.data [ at ] != '0' || r.data [ at - 1 ] || r.data [ at + 1 ] || r.data [ at + 2 ] != '1' )
			continue;

		bool match = true;

		for ( int32_t k = 3; k < 20 && match; k++ )
			match = r.data [ at + static_cast < uint64_t > ( k ) ] == digits [ k ];

		if ( !match )
			continue;

		kallsyms_layout layout;

		if ( !kallsyms_tokens ( r, at, layout ) )
			continue;

		for ( int32_t w = 4; w <= 8; w += 4 ) {

			for ( uint64_t pad = 0; pad <= 4; pad += 4 ) {

				kallsyms_layout trial = layout;

				trial.marker_size = w;
				trial.markers = layout.token_table - pad;

				if ( trial.markers % static_cast < uint64_t > ( w ) || !kallsyms_markers ( r, trial ) || !kallsyms_count ( r, trial ) || !kallsyms_addresses ( r, trial ) )
					continue;

				out = trial;

				return true;

			}

		}

	}

	return false;

}

bool loader::kallsyms_read ( const kallsyms_reader& r, base::list < kallsyms_symbol >& out, kallsyms_layout& layout ) {

	out.clear ( );

	if ( !kallsyms_find ( r, layout ) )
		return false;

	out.reserve ( layout.count );

	uint64_t at = layout.names;
	wchar_t text [ 1024 ];

	for ( uint32_t i = 0; i < layout.count; i++ ) {

		uint64_t length = r.data [ at ];

		if ( length & 0x80 ) {

			length = ( length & 0x7F ) | static_cast < uint64_t > ( r.data [ at + 1 ] ) << 7;
			at += 2;

		} else
			at++;

		int32_t n = 0;

		for ( uint64_t k = 0; k < length; k++ ) {

			uint64_t token = layout.token_table + layout.token_offset [ r.data [ at + k ] ];

			while ( token < r.size && r.data [ token ] && n < 1023 )
				text [ n++ ] = static_cast < wchar_t > ( r.data [ token++ ] );

		}

		at += length;
		text [ n ] = 0;

		kallsyms_symbol& item = out.emplace ( );

		item.kind = n ? text [ 0 ] : L'?';
		item.name.set ( n ? text + 1 : text );

		if ( layout.absolute )
			item.address = r.word ( layout.offsets + static_cast < uint64_t > ( i ) * ( r.wide ? 8 : 4 ) );
		else {

			int32_t delta = static_cast < int32_t > ( r.u32 ( layout.offsets + static_cast < uint64_t > ( i ) * 4 ) );

			item.address = delta >= 0 ? layout.relative_base + static_cast < uint64_t > ( delta ) : layout.relative_base - 1 - static_cast < uint64_t > ( delta );

		}

		if ( !r.wide )
			item.address &= 0xFFFFFFFFull;

	}

	return true;

}

int32_t loader::kallsyms_apply ( binary& file, bool big ) {

	kallsyms_reader r;
	kallsyms_layout layout;
	base::list < kallsyms_symbol > found;

	r.data = file.data;
	r.size = file.size;
	r.big = big;
	r.wide = file.wide ( );

	if ( !kallsyms_read ( r, found, layout ) )
		return 0;

	uint64_t last_function = ~0ull;
	int32_t added = 0;

	for ( const kallsyms_symbol& item : found ) {

		int32_t place = file.section_at ( item.address );

		if ( place < 0 )
			continue;

		bool code = file.sections [ static_cast < size_t > ( place ) ].execute && ( item.kind == L't' || item.kind == L'T' || item.kind == L'w' || item.kind == L'W' );
		bool padding = base::starts_with ( item.name.get ( ), base::text_length ( item.name.get ( ) ), L"__pfx_" );

		if ( code && !padding && item.address != last_function ) {

			symbol& made = file.functions.emplace ( );

			made.name.set ( item.name.get ( ) );
			made.address = item.address;
			made.type = symbol_kind::DEBUG;
			last_function = item.address;

		} else if ( !code ) {

			symbol& made = file.labels.emplace ( );

			made.name.set ( item.name.get ( ) );
			made.address = item.address;
			made.type = symbol_kind::DEBUG;

		}

		added++;

	}

	base::writer line;

	line.add ( L"Recovered " ).grouped ( static_cast < uint64_t > ( layout.count ) ).add ( L" kernel symbols from kallsyms, relative to 0x" ).hex ( layout.absolute ? found [ 0 ].address : layout.relative_base ).add ( L"." );
	file.notes.push ( base::text ( line.text ( ) ) );

	return added;

}