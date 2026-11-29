#include "loader/dwarf/units/units.h"
#include "loader/dwarf/abbrev/abbrev.h"
#include "loader/dwarf/forms/forms.h"
#include "loader/dwarf/constants/constants.h"

bool loader::dwarf::c_language ( uint32_t language ) {

	return language == 0x01 || language == 0x02 || language == 0x0C || language == 0x1D || language == 0x2C;

}

bool loader::dwarf::read_header ( context& state, part which, cursor& c, unit& out, uint64_t& next ) {

	uint64_t start = c.at;
	uint64_t length = c.u32 ( );
	uint8_t offset_size = 4;

	next = c.size;

	if ( c.failed )
		return false;

	if ( length == 0xFFFFFFFFull ) {

		length = c.u64 ( );
		offset_size = 8;

	} else if ( length >= 0xFFFFFFF0ull ) {

		problem ( state, L"Reserved unit length", start );

		return false;

	}

	if ( c.failed )
		return false;

	uint64_t body = c.at;
	uint64_t end = length > c.size - body ? c.size : body + length;

	next = end;
	out = unit ( );
	out.where = which;
	out.shape.offset = start;
	out.shape.offset_size = offset_size;
	out.end = end;
	out.shape.version = c.u16 ( );

	if ( out.shape.version < 2 || out.shape.version > 5 ) {

		problem ( state, L"Unsupported DWARF version", start );

		return false;

	}

	uint64_t abbrev_offset = 0;

	if ( out.shape.version >= 5 ) {

		out.unit_type = c.u8 ( );
		out.shape.address_size = c.u8 ( );
		abbrev_offset = c.sized ( offset_size );

		switch ( out.unit_type ) {

			case ut_compile:
			case ut_partial:
				break;

			case ut_skeleton:
			case ut_split_compile:
				out.signature = c.u64 ( );
				break;

			case ut_type:
			case ut_split_type:
				out.signature = c.u64 ( );
				out.type_offset = c.sized ( offset_size );
				break;

			default:
				problem ( state, L"Unknown unit type", start );
				return false;

		}

	} else {

		abbrev_offset = c.sized ( offset_size );
		out.shape.address_size = c.u8 ( );
		out.unit_type = ut_compile;

		if ( which == part::TYPES ) {

			out.unit_type = ut_type;
			out.signature = c.u64 ( );
			out.type_offset = c.sized ( offset_size );

		}

	}

	if ( c.failed || c.at > end ) {

		problem ( state, L"Truncated unit header", start );

		return false;

	}

	uint8_t size = out.shape.address_size;

	if ( size != 1 && size != 2 && size != 4 && size != 8 ) {

		problem ( state, L"Bad address size", start );

		return false;

	}

	out.die_start = c.at;
	out.table = load_table ( state, abbrev_offset );

	if ( out.table < 0 ) {

		problem ( state, L"Missing abbreviation table", start );

		return false;

	}

	return true;

}

bool loader::dwarf::index_dies ( context& state, unit& owner ) {

	const section_data& source = state.section ( owner.where );
	cursor c ( source.data, owner.end, owner.die_start, state.big );
	base::list < int32_t > stack;
	uint64_t local = owner.where == part::TYPES ? types_bit : 0;

	owner.first_die = state.die_keys.count ( );

	while ( c.at < owner.end ) {

		uint64_t offset = c.at;
		uint64_t code = c.uleb ( );

		if ( c.failed )
			return false;

		if ( !code ) {

			if ( !stack.empty ( ) )
				stack.pop ( );

			continue;

		}

		int32_t index = find_abbrev ( state, owner.table, code );

		if ( index < 0 ) {

			problem ( state, L"Unknown abbreviation code", offset );

			return false;

		}

		const abbrev& item = state.abbrevs [ static_cast < size_t > ( index ) ];

		if ( !skip_die ( state, c, owner, item ) ) {

			problem ( state, L"Unreadable attribute", offset );

			return false;

		}

		int32_t die = state.die_keys.count ( );

		if ( die >= entry_limit ) {

			problem ( state, L"Too many entries", offset );

			return false;

		}

		state.die_keys.push ( offset | local );
		state.die_parents.push ( stack.empty ( ) ? -1 : stack.back ( ) );
		state.die_abbrevs.push ( static_cast < uint32_t > ( index ) );
		owner.die_count++;

		if ( item.children ) {

			if ( stack.count ( ) >= nesting_limit ) {

				problem ( state, L"Entries nested too deeply", offset );

				return false;

			}

			stack.push ( die );

		}

	}

	return true;

}

void loader::dwarf::scan_part ( context& state, part which ) {

	const section_data& source = state.section ( which );

	if ( !source.data || !source.size )
		return;

	cursor c ( source.data, source.size, 0, state.big );

	for ( uint32_t n = 0; n < ( 1u << 24 ) && c.at < source.size; n++ ) {

		uint64_t start = c.at;
		uint64_t next = source.size;
		unit item;
		bool good = read_header ( state, which, c, item, next );

		if ( next <= start )
			break;

		if ( good ) {

			item.broken = !index_dies ( state, item );

			if ( item.die_count )
				state.units.push ( item );

		}

		c = cursor ( source.data, source.size, next, state.big );

	}

}

void loader::dwarf::setup_unit ( context& state, unit& owner ) {

	die_view root;
	bool readable = owner.die_count > 0 && read_die ( state, owner.first_die, root );
	uint64_t value = 0;
	bool v5 = owner.shape.version >= 5;
	uint64_t wide = owner.shape.offset_size == 8 ? 1 : 0;

	if ( readable && unsigned_of ( root.language, value ) )
		owner.language = static_cast < uint32_t > ( value );

	owner.c_family = c_language ( owner.language );

	if ( readable && root.str_offsets_base.present ( ) )
		owner.str_offsets_base = root.str_offsets_base.number;
	else if ( v5 && state.section ( part::STR_OFFSETS ).data )
		owner.str_offsets_base = wide ? 16 : 8;

	if ( readable && root.addr_base.present ( ) )
		owner.addr_base = root.addr_base.number;
	else if ( v5 )
		owner.addr_base = wide ? 16 : 8;

	owner.has_rnglists_base = readable && root.rnglists_base.present ( );
	owner.rnglists_base = owner.has_rnglists_base ? root.rnglists_base.number : ( wide ? 20 : 12 );
	owner.has_loclists_base = readable && root.loclists_base.present ( );
	owner.loclists_base = owner.has_loclists_base ? root.loclists_base.number : ( wide ? 20 : 12 );

	if ( readable && root.gnu_ranges_base.present ( ) )
		owner.ranges_base = root.gnu_ranges_base.number;

	if ( readable && !address_of ( state, owner, root.low_pc, owner.base_address ) )
		owner.base_address = 0;

	if ( readable && root.stmt_list.present ( ) && section_offset ( root.stmt_list, value ) ) {

		owner.has_lines = true;
		owner.stmt_list = value;

	}

	if ( readable )
		text_of ( state, owner, root.comp_dir, owner.comp_dir, owner.comp_dir_length );

	if ( !state.out )
		return;

	owner.info = state.out->units.count ( );

	unit_info& info = state.out->units.emplace ( );
	const uint8_t* text = nullptr;
	uint64_t length = 0;

	info.offset = owner.shape.offset;
	info.language = owner.language;
	info.version = owner.shape.version;
	info.unit_type = owner.unit_type;
	info.address_size = owner.shape.address_size;
	info.wide = owner.shape.offset_size == 8;
	info.broken = owner.broken;

	if ( readable && text_of ( state, owner, root.name, text, length ) )
		make_text ( state, text, length, info.name );

	if ( readable && text_of ( state, owner, root.producer, text, length ) )
		make_text ( state, text, length, info.producer );

	if ( owner.comp_dir )
		make_text ( state, owner.comp_dir, owner.comp_dir_length, info.comp_dir );

}

void loader::dwarf::index_units ( context& state ) {

	scan_part ( state, part::INFO );
	scan_part ( state, part::TYPES );

	for ( unit& owner : state.units )
		setup_unit ( state, owner );

	for ( const unit& owner : state.units ) {

		if ( owner.unit_type != ut_type && owner.unit_type != ut_split_type )
			continue;

		uint64_t local = owner.where == part::TYPES ? types_bit : 0;
		int32_t die = die_at ( state, ( owner.shape.offset + owner.type_offset ) | local );

		if ( die >= 0 && state.signatures.find ( owner.signature ) < 0 )
			state.signatures.add ( owner.signature, die );

	}

	if ( state.out )
		state.out->entries = state.die_keys.count ( );

}
