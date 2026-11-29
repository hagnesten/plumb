#include "loader/dwarf/sections/sections.h"
#include "base/inflate/inflate.h"
#include "base/strings/strings.h"

const loader::dwarf::part_name loader::dwarf::part_names [ 13 ] = {
	{ L"info", loader::dwarf::part::INFO },
	{ L"abbrev", loader::dwarf::part::ABBREV },
	{ L"str", loader::dwarf::part::STR },
	{ L"line_str", loader::dwarf::part::LINE_STR },
	{ L"str_offsets", loader::dwarf::part::STR_OFFSETS },
	{ L"str_offs", loader::dwarf::part::STR_OFFSETS },
	{ L"addr", loader::dwarf::part::ADDR },
	{ L"ranges", loader::dwarf::part::RANGES },
	{ L"rnglists", loader::dwarf::part::RNGLISTS },
	{ L"loc", loader::dwarf::part::LOC },
	{ L"loclists", loader::dwarf::part::LOCLISTS },
	{ L"line", loader::dwarf::part::LINE },
	{ L"types", loader::dwarf::part::TYPES },
};

const wchar_t* loader::dwarf::after_prefix ( const wchar_t* name, const wchar_t* prefix ) {

	int32_t i = 0;

	for ( ; prefix [ i ]; i++ ) {

		if ( name [ i ] != prefix [ i ] )
			return nullptr;

	}

	return name + i;

}

bool loader::dwarf::unit_part ( loader::dwarf::part which ) {

	return which == loader::dwarf::part::INFO || which == loader::dwarf::part::TYPES;

}

int32_t loader::dwarf::part_of ( const wchar_t* name, bool& zdebug ) {

	zdebug = false;

	if ( !name )
		return -1;

	const wchar_t* comma = nullptr;

	for ( const wchar_t* at = name; *at; at++ ) {

		if ( *at == L',' )
			comma = at;

	}

	if ( comma )
		name = comma + 1;

	const wchar_t* rest = after_prefix ( name, L".debug_" );

	if ( !rest )
		rest = after_prefix ( name, L"__debug_" );

	if ( !rest ) {

		rest = after_prefix ( name, L".zdebug_" );

		if ( !rest )
			rest = after_prefix ( name, L"__zdebug_" );

		zdebug = rest != nullptr;

	}

	if ( !rest )
		return -1;

	for ( const loader::dwarf::part_name& item : part_names ) {

		if ( base::same_text ( rest, item.suffix ) )
			return static_cast < int32_t > ( item.which );

	}

	return -1;

}

bool loader::dwarf::unpack_elf ( const uint8_t* data, uint64_t size, bool big, bool wide, base::list < uint8_t >& out ) {

	uint64_t header = wide ? 24 : 12;

	if ( !data || size < header )
		return false;

	cursor c ( data, size, 0, big );
	uint32_t type = c.u32 ( );
	uint64_t expected = 0;

	if ( wide ) {

		c.u32 ( );
		expected = c.u64 ( );

	} else
		expected = c.u32 ( );

	if ( type != 1 || c.failed )
		return false;

	return base::inflate_zlib ( data + header, size - header, out, expected );

}

bool loader::dwarf::unpack_zdebug ( const uint8_t* data, uint64_t size, base::list < uint8_t >& out ) {

	if ( !data || size < 12 || data [ 0 ] != 'Z' || data [ 1 ] != 'L' || data [ 2 ] != 'I' || data [ 3 ] != 'B' )
		return false;

	cursor c ( data, size, 4, true );
	uint64_t expected = c.u64 ( );

	return base::inflate_zlib ( data + 12, size - 12, out, expected );

}

void loader::dwarf::load_sections ( context& state, const input* list, int32_t count ) {

	for ( int32_t i = 0; i < part_count; i++ )
		state.parts [ i ] = section_data ( );

	base::list < int32_t > merged;

	merged.fill ( part_count, -1 );

	for ( int32_t i = 0; i < count; i++ ) {

		const input& item = list [ i ];
		bool zdebug = false;
		int32_t which = part_of ( item.name, zdebug );

		if ( which < 0 || !item.data || !item.size )
			continue;

		const uint8_t* data = item.data;
		uint64_t size = item.size;

		if ( item.compressed || ( zdebug && size >= 4 && data [ 0 ] == 'Z' && data [ 1 ] == 'L' && data [ 2 ] == 'I' && data [ 3 ] == 'B' ) ) {

			base::list < uint8_t > unpacked;
			bool good = item.compressed ? unpack_elf ( data, size, state.big, state.address_size == 8, unpacked ) : unpack_zdebug ( data, size, unpacked );

			if ( !good ) {

				problem ( state, L"Section could not be decompressed", static_cast < uint64_t > ( i ) );

				continue;

			}

			state.owned.push ( base::move ( unpacked ) );
			data = state.owned.back ( ).data ( );
			size = state.owned.back ( ).size ( );

		}

		section_data& slot = state.parts [ which ];

		if ( !slot.data ) {

			slot.data = data;
			slot.size = size;

			continue;

		}

		if ( !unit_part ( static_cast < part > ( which ) ) )
			continue;

		if ( merged [ static_cast < size_t > ( which ) ] < 0 ) {

			base::list < uint8_t > joined;

			joined.resize ( static_cast < size_t > ( slot.size ) );

			for ( uint64_t k = 0; k < slot.size; k++ )
				joined [ static_cast < size_t > ( k ) ] = slot.data [ k ];

			merged [ static_cast < size_t > ( which ) ] = state.owned.count ( );
			state.owned.push ( base::move ( joined ) );

		}

		base::list < uint8_t >& joined = state.owned [ static_cast < size_t > ( merged [ static_cast < size_t > ( which ) ] ) ];
		size_t start = joined.size ( );

		joined.resize ( start + static_cast < size_t > ( size ) );

		for ( uint64_t k = 0; k < size; k++ )
			joined [ start + static_cast < size_t > ( k ) ] = data [ k ];

		slot.data = joined.data ( );
		slot.size = joined.size ( );

	}

}
