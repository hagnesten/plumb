#include "loader/dwarf/abbrev/abbrev.h"
#include "loader/dwarf/constants/constants.h"
#include "base/sort/sort.h"

int32_t loader::dwarf::fixed_form_size ( uint32_t form, uint16_t& addresses, uint16_t& offsets, uint16_t& ref_addrs ) {

	switch ( form ) {

		case form_flag_present:
		case form_implicit_const:
			return 0;

		case form_data1:
		case form_ref1:
		case form_flag:
		case form_strx1:
		case form_addrx1:
			return 1;

		case form_data2:
		case form_ref2:
		case form_strx2:
		case form_addrx2:
			return 2;

		case form_strx3:
		case form_addrx3:
			return 3;

		case form_data4:
		case form_ref4:
		case form_strx4:
		case form_addrx4:
		case form_ref_sup4:
			return 4;

		case form_data8:
		case form_ref8:
		case form_ref_sig8:
		case form_ref_sup8:
			return 8;

		case form_data16:
			return 16;

		case form_addr:
			addresses++;
			return 0;

		case form_strp:
		case form_line_strp:
		case form_sec_offset:
		case form_strp_sup:
		case form_gnu_ref_alt:
		case form_gnu_strp_alt:
			offsets++;
			return 0;

		case form_ref_addr:
			ref_addrs++;
			return 0;

		case form_block:
		case form_block1:
		case form_block2:
		case form_block4:
		case form_string:
		case form_sdata:
		case form_udata:
		case form_ref_udata:
		case form_indirect:
		case form_exprloc:
		case form_strx:
		case form_addrx:
		case form_loclistx:
		case form_rnglistx:
		case form_gnu_addr_index:
		case form_gnu_str_index:
		case form_llvm_addrx_offset:
			return -1;

		default:
			return -2;

	}

}

uint64_t loader::dwarf::skip_size ( const abbrev& item, const unit_shape& shape ) {

	uint64_t ref_size = shape.version <= 2 ? shape.address_size : shape.offset_size;

	return item.fixed + static_cast < uint64_t > ( item.addresses ) * shape.address_size + static_cast < uint64_t > ( item.offsets ) * shape.offset_size + static_cast < uint64_t > ( item.ref_addrs ) * ref_size;

}

int32_t loader::dwarf::load_table ( context& state, uint64_t offset ) {

	int32_t known = state.table_index.find ( offset );

	if ( known >= 0 )
		return known;

	const section_data& source = state.section ( part::ABBREV );

	if ( !source.data || offset >= source.size )
		return -1;

	cursor c ( source.data, source.size, offset, state.big );
	abbrev_table table;

	table.offset = offset;
	table.first = static_cast < uint32_t > ( state.abbrevs.size ( ) );

	bool dense = true;
	uint64_t expected = 1;

	for ( uint32_t n = 0; n < ( 1u << 20 ); n++ ) {

		uint64_t code = c.uleb ( );

		if ( c.failed || !code )
			break;

		abbrev item;

		item.code = code;
		item.tag = static_cast < uint32_t > ( c.uleb ( ) );
		item.children = c.u8 ( ) != 0;
		item.first = static_cast < uint32_t > ( state.specs.size ( ) );

		bool closed = false;

		for ( uint32_t k = 0; k < 4096 && !c.failed; k++ ) {

			uint64_t name = c.uleb ( );
			uint64_t form = c.uleb ( );

			if ( !name && !form ) {

				closed = true;

				break;

			}

			abbrev_spec& spec = state.specs.emplace ( );

			spec.name = static_cast < uint16_t > ( name > 0xFFFF ? 0xFFFF : name );
			spec.form = static_cast < uint16_t > ( form > 0xFFFF ? 0xFFFF : form );

			if ( form == form_implicit_const )
				spec.implicit = c.sleb ( );

			int32_t size = fixed_form_size ( spec.form, item.addresses, item.offsets, item.ref_addrs );

			if ( size == -2 )
				item.valid = false;
			else if ( size < 0 )
				item.variable = true;
			else
				item.fixed += static_cast < uint32_t > ( size );

		}

		if ( !closed ) {

			item.valid = false;
			item.count = static_cast < uint32_t > ( state.specs.size ( ) ) - item.first;
			state.abbrevs.push ( item );

			break;

		}

		item.count = static_cast < uint32_t > ( state.specs.size ( ) ) - item.first;
		dense = dense && code == expected;
		expected++;
		state.abbrevs.push ( item );

	}

	table.count = static_cast < uint32_t > ( state.abbrevs.size ( ) ) - table.first;
	table.dense = dense;

	if ( !dense && table.count > 1 )
		base::sort ( state.abbrevs.data ( ) + table.first, static_cast < int32_t > ( table.count ), [ ] ( const abbrev& a, const abbrev& b ) { return a.code < b.code; } );

	int32_t index = state.tables.count ( );

	state.tables.push ( table );
	state.table_index.add ( offset, index );

	return index;

}

int32_t loader::dwarf::find_abbrev ( const context& state, int32_t table, uint64_t code ) {

	if ( table < 0 || table >= state.tables.count ( ) )
		return -1;

	const abbrev_table& owner = state.tables [ static_cast < size_t > ( table ) ];

	if ( owner.dense ) {

		if ( !code || code > owner.count )
			return -1;

		return static_cast < int32_t > ( owner.first + code - 1 );

	}

	uint32_t low = 0;
	uint32_t high = owner.count;

	while ( low < high ) {

		uint32_t middle = low + ( high - low ) / 2;

		if ( state.abbrevs [ owner.first + middle ].code < code )
			low = middle + 1;
		else
			high = middle;

	}

	if ( low < owner.count && state.abbrevs [ owner.first + low ].code == code )
		return static_cast < int32_t > ( owner.first + low );

	return -1;

}
