#include "loader/dwarf/ranges/ranges.h"
#include "loader/dwarf/forms/forms.h"
#include "loader/dwarf/expressions/expressions.h"
#include "loader/dwarf/constants/constants.h"

namespace {

	constexpr uint32_t list_limit = 1u << 20;

	void add_range ( const loader::dwarf::context& state, const loader::dwarf::unit& owner, base::list < loader::dwarf::address_range >& out, uint64_t start, uint64_t end ) {

		if ( start >= end || loader::dwarf::tombstone ( state, owner, start ) )
			return;

		loader::dwarf::address_range& item = out.emplace ( );

		item.start = start;
		item.end = end;

	}

	void add_location ( const loader::dwarf::context& state, const loader::dwarf::unit& owner, base::list < loader::dwarf::ranged_location >& out, uint64_t start, uint64_t end, const uint8_t* expression, uint64_t length ) {

		if ( start >= end || loader::dwarf::tombstone ( state, owner, start ) )
			return;

		loader::dwarf::ranged_location& item = out.emplace ( );

		item.start = start;
		item.end = end;
		item.where = loader::dwarf::decode_location ( state, owner, expression, length );

	}

}

bool loader::dwarf::list_offset ( const context& state, const unit& owner, part which, uint64_t base, uint64_t index, uint64_t& out ) {

	const section_data& source = state.section ( which );
	uint64_t size = owner.shape.offset_size;

	out = 0;

	if ( !source.data || index > source.size / size )
		return false;

	uint64_t at = base + index * size;

	if ( at < base || at + size > source.size )
		return false;

	cursor c ( source.data, source.size, at, state.big );

	out = base + c.sized ( static_cast < uint32_t > ( size ) );

	return !c.failed;

}

bool loader::dwarf::read_ranges ( const context& state, const unit& owner, const form_value& value, base::list < address_range >& out ) {

	uint64_t offset = 0;
	bool v5 = owner.shape.version >= 5;

	if ( value.kind == value_kind::RNGLISTX ) {

		if ( !list_offset ( state, owner, part::RNGLISTS, owner.rnglists_base, value.number, offset ) )
			return false;

		v5 = true;

	} else if ( section_offset ( value, offset ) ) {

		if ( !v5 )
			offset += owner.ranges_base;

	} else
		return false;

	const section_data& source = state.section ( v5 ? part::RNGLISTS : part::RANGES );

	if ( !source.data || offset >= source.size )
		return false;

	cursor c ( source.data, source.size, offset, state.big );
	uint32_t size = owner.shape.address_size;
	uint64_t base = owner.base_address;
	uint64_t highest = size >= 8 ? ~0ull : ( 1ull << ( size * 8 ) ) - 1;

	if ( !v5 ) {

		for ( uint32_t n = 0; n < list_limit; n++ ) {

			uint64_t start = c.sized ( size );
			uint64_t end = c.sized ( size );

			if ( c.failed )
				return false;

			if ( !start && !end )
				return true;

			if ( start == highest ) {

				base = end;

				continue;

			}

			add_range ( state, owner, out, base + start, base + end );

		}

		return true;

	}

	for ( uint32_t n = 0; n < list_limit; n++ ) {

		uint8_t kind = c.u8 ( );
		uint64_t start = 0;
		uint64_t end = 0;

		if ( c.failed )
			return false;

		switch ( kind ) {

			case rle_end_of_list:
				return true;

			case rle_base_addressx:
				if ( !address_index ( state, owner, c.uleb ( ), base ) )
					return false;
				break;

			case rle_startx_endx:
				if ( !address_index ( state, owner, c.uleb ( ), start ) || !address_index ( state, owner, c.uleb ( ), end ) )
					return false;
				add_range ( state, owner, out, start, end );
				break;

			case rle_startx_length:
				if ( !address_index ( state, owner, c.uleb ( ), start ) )
					return false;
				end = start + c.uleb ( );
				add_range ( state, owner, out, start, end );
				break;

			case rle_offset_pair:
				start = c.uleb ( );
				end = c.uleb ( );
				add_range ( state, owner, out, base + start, base + end );
				break;

			case rle_base_address:
				base = c.sized ( size );
				break;

			case rle_start_end:
				start = c.sized ( size );
				end = c.sized ( size );
				add_range ( state, owner, out, start, end );
				break;

			case rle_start_length:
				start = c.sized ( size );
				end = start + c.uleb ( );
				add_range ( state, owner, out, start, end );
				break;

			default:
				return false;

		}

		if ( c.failed )
			return false;

	}

	return true;

}

bool loader::dwarf::read_locations ( const context& state, const unit& owner, const form_value& value, base::list < ranged_location >& out ) {

	uint64_t offset = 0;
	bool v5 = owner.shape.version >= 5;

	if ( value.kind == value_kind::LOCLISTX ) {

		if ( !list_offset ( state, owner, part::LOCLISTS, owner.loclists_base, value.number, offset ) )
			return false;

		v5 = true;

	} else if ( !section_offset ( value, offset ) )
		return false;

	const section_data& source = state.section ( v5 ? part::LOCLISTS : part::LOC );

	if ( !source.data || offset >= source.size )
		return false;

	cursor c ( source.data, source.size, offset, state.big );
	uint32_t size = owner.shape.address_size;
	uint64_t base = owner.base_address;
	uint64_t highest = size >= 8 ? ~0ull : ( 1ull << ( size * 8 ) ) - 1;

	if ( !v5 ) {

		for ( uint32_t n = 0; n < list_limit; n++ ) {

			uint64_t start = c.sized ( size );
			uint64_t end = c.sized ( size );

			if ( c.failed )
				return false;

			if ( !start && !end )
				return true;

			if ( start == highest ) {

				base = end;

				continue;

			}

			uint64_t length = c.u16 ( );
			const uint8_t* expression = c.take ( length );

			if ( c.failed )
				return false;

			add_location ( state, owner, out, base + start, base + end, expression, length );

		}

		return true;

	}

	for ( uint32_t n = 0; n < list_limit; n++ ) {

		uint8_t kind = c.u8 ( );
		uint64_t start = 0;
		uint64_t end = 0;
		bool ranged = true;

		if ( c.failed )
			return false;

		switch ( kind ) {

			case lle_end_of_list:
				return true;

			case lle_base_addressx:
				if ( !address_index ( state, owner, c.uleb ( ), base ) )
					return false;
				continue;

			case lle_base_address:
				base = c.sized ( size );
				continue;

			case lle_startx_endx:
				if ( !address_index ( state, owner, c.uleb ( ), start ) || !address_index ( state, owner, c.uleb ( ), end ) )
					return false;
				break;

			case lle_startx_length:
				if ( !address_index ( state, owner, c.uleb ( ), start ) )
					return false;
				end = start + c.uleb ( );
				break;

			case lle_offset_pair:
				start = base + c.uleb ( );
				end = base + c.uleb ( );
				break;

			case lle_default_location:
				ranged = false;
				break;

			case lle_start_end:
				start = c.sized ( size );
				end = c.sized ( size );
				break;

			case lle_start_length:
				start = c.sized ( size );
				end = start + c.uleb ( );
				break;

			default:
				return false;

		}

		uint64_t length = c.uleb ( );
		const uint8_t* expression = c.take ( length );

		if ( c.failed )
			return false;

		if ( ranged )
			add_location ( state, owner, out, start, end, expression, length );
		else {

			ranged_location& item = out.emplace ( );

			item.end = ~0ull;
			item.where = decode_location ( state, owner, expression, length );

		}

	}

	return true;

}

bool loader::dwarf::code_ranges ( const context& state, const unit& owner, const die_view& view, uint64_t& start, uint64_t& end, base::list < address_range >& extra ) {

	start = 0;
	end = 0;
	extra.clear ( );

	if ( view.ranges.present ( ) ) {

		base::list < address_range > all;

		if ( read_ranges ( state, owner, view.ranges, all ) && !all.empty ( ) ) {

			start = all [ 0 ].start;
			end = all [ 0 ].end;

			for ( size_t i = 1; i < all.size ( ); i++ )
				extra.push ( all [ i ] );

			return true;

		}

		return false;

	}

	uint64_t low = 0;

	if ( !address_of ( state, owner, view.low_pc, low ) )
		return false;

	uint64_t high = low;

	if ( view.high_pc.kind == value_kind::ADDRESS || view.high_pc.kind == value_kind::ADDRX ) {

		if ( !address_of ( state, owner, view.high_pc, high ) )
			return false;

	} else {

		uint64_t length = 0;

		if ( unsigned_of ( view.high_pc, length ) )
			high = low + length;

	}

	if ( high <= low || tombstone ( state, owner, low ) )
		return false;

	start = low;
	end = high;

	return true;

}
