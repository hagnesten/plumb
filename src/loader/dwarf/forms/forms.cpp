#include "loader/dwarf/forms/forms.h"
#include "loader/dwarf/constants/constants.h"
#include "loader/dwarf/abbrev/abbrev.h"

void loader::dwarf::assign_attribute ( die_view& out, uint32_t name, const form_value& value ) {

	switch ( name ) {

		case at_name: out.name = value; break;
		case at_linkage_name: out.linkage = value; break;
		case at_type: out.type = value; break;
		case at_specification: out.specification = value; break;
		case at_abstract_origin: out.origin = value; break;
		case at_containing_type: out.containing = value; break;
		case at_signature: out.signature = value; break;
		case at_low_pc: out.low_pc = value; break;
		case at_high_pc: out.high_pc = value; break;
		case at_entry_pc: out.entry_pc = value; break;
		case at_ranges: out.ranges = value; break;
		case at_location: out.location = value; break;
		case at_frame_base: out.frame_base = value; break;
		case at_const_value: out.const_value = value; break;
		case at_byte_size: out.byte_size = value; break;
		case at_bit_size: out.bit_size = value; break;
		case at_bit_offset: out.bit_offset = value; break;
		case at_data_bit_offset: out.data_bit_offset = value; break;
		case at_data_member_location: out.member_location = value; break;
		case at_upper_bound: out.upper_bound = value; break;
		case at_lower_bound: out.lower_bound = value; break;
		case at_count: out.count = value; break;
		case at_decl_file: out.decl_file = value; break;
		case at_decl_line: out.decl_line = value; break;
		case at_call_file: out.call_file = value; break;
		case at_call_line: out.call_line = value; break;
		case at_encoding: out.encoding = value; break;
		case at_inline: out.inline_kind = value; break;
		case at_stmt_list: out.stmt_list = value; break;
		case at_comp_dir: out.comp_dir = value; break;
		case at_producer: out.producer = value; break;
		case at_language: out.language = value; break;
		case at_str_offsets_base: out.str_offsets_base = value; break;
		case at_addr_base: out.addr_base = value; break;
		case at_rnglists_base: out.rnglists_base = value; break;
		case at_loclists_base: out.loclists_base = value; break;
		case at_gnu_ranges_base: out.gnu_ranges_base = value; break;
		case at_external: out.external = value.number != 0; break;
		case at_declaration: out.declaration = value.number != 0; break;
		case at_artificial: out.artificial = value.number != 0; break;

		case at_mips_linkage_name:
			if ( !out.linkage.present ( ) )
				out.linkage = value;
			break;

		case at_gnu_addr_base:
			if ( !out.addr_base.present ( ) )
				out.addr_base = value;
			break;

		default:
			break;

	}

}

bool loader::dwarf::read_form ( cursor& c, const unit& owner, uint32_t form, int64_t implicit, form_value& out ) {

	out = form_value ( );

	uint32_t address_size = owner.shape.address_size;
	uint32_t offset_size = owner.shape.offset_size;
	uint64_t local = owner.where == part::TYPES ? types_bit : 0;

	for ( int32_t depth = 0; depth < 4; depth++ ) {

		out.form = static_cast < uint16_t > ( form );

		switch ( form ) {

			case form_addr:
				out.kind = value_kind::ADDRESS;
				out.number = c.sized ( address_size );
				return !c.failed;

			case form_block1:
			case form_block2:
			case form_block4:
			case form_block:
			case form_exprloc: {

				uint64_t length = form == form_block1 ? c.u8 ( ) : ( form == form_block2 ? c.u16 ( ) : ( form == form_block4 ? c.u32 ( ) : c.uleb ( ) ) );

				out.kind = value_kind::BLOCK;
				out.length = length;
				out.block = c.take ( length );

				return !c.failed;

			}

			case form_data1:
			case form_data2:
			case form_data4:
			case form_data8: {

				uint32_t width = form == form_data1 ? 1 : ( form == form_data2 ? 2 : ( form == form_data4 ? 4 : 8 ) );

				out.kind = value_kind::CONSTANT;
				out.width = static_cast < uint8_t > ( width );
				out.number = c.sized ( width );

				return !c.failed;

			}

			case form_data16:
				out.kind = value_kind::BLOCK;
				out.width = 16;
				out.length = 16;
				out.block = c.take ( 16 );
				return !c.failed;

			case form_string:
				out.kind = value_kind::STRING;
				out.block = c.cstring ( out.length );
				return !c.failed;

			case form_flag:
				out.kind = value_kind::FLAG;
				out.number = c.u8 ( );
				return !c.failed;

			case form_flag_present:
				out.kind = value_kind::FLAG;
				out.number = 1;
				return true;

			case form_sdata:
				out.kind = value_kind::SIGNED;
				out.width = 8;
				out.number = static_cast < uint64_t > ( c.sleb ( ) );
				return !c.failed;

			case form_udata:
				out.kind = value_kind::CONSTANT;
				out.width = 8;
				out.number = c.uleb ( );
				return !c.failed;

			case form_implicit_const:
				out.kind = value_kind::SIGNED;
				out.width = 8;
				out.number = static_cast < uint64_t > ( implicit );
				return true;

			case form_strp:
				out.kind = value_kind::STRP;
				out.number = c.sized ( offset_size );
				return !c.failed;

			case form_line_strp:
				out.kind = value_kind::LINE_STRP;
				out.number = c.sized ( offset_size );
				return !c.failed;

			case form_strp_sup:
			case form_gnu_strp_alt:
			case form_gnu_ref_alt:
				out.kind = value_kind::FOREIGN;
				out.number = c.sized ( offset_size );
				return !c.failed;

			case form_ref_sup4:
				out.kind = value_kind::FOREIGN;
				out.number = c.u32 ( );
				return !c.failed;

			case form_ref_sup8:
				out.kind = value_kind::FOREIGN;
				out.number = c.u64 ( );
				return !c.failed;

			case form_ref1:
			case form_ref2:
			case form_ref4:
			case form_ref8:
			case form_ref_udata: {

				uint64_t value = form == form_ref1 ? c.u8 ( ) : ( form == form_ref2 ? c.u16 ( ) : ( form == form_ref4 ? c.u32 ( ) : ( form == form_ref8 ? c.u64 ( ) : c.uleb ( ) ) ) );

				out.kind = value_kind::REFERENCE;
				out.number = ( ( owner.shape.offset + value ) & ~types_bit ) | local;

				return !c.failed;

			}

			case form_ref_addr:
				out.kind = value_kind::REFERENCE;
				out.number = c.sized ( owner.shape.version <= 2 ? address_size : offset_size ) & ~types_bit;
				return !c.failed;

			case form_ref_sig8:
				out.kind = value_kind::SIGNATURE;
				out.number = c.u64 ( );
				return !c.failed;

			case form_sec_offset:
				out.kind = value_kind::OFFSET;
				out.number = c.sized ( offset_size );
				return !c.failed;

			case form_strx:
			case form_gnu_str_index:
				out.kind = value_kind::STRX;
				out.number = c.uleb ( );
				return !c.failed;

			case form_strx1:
			case form_strx2:
			case form_strx3:
			case form_strx4:
				out.kind = value_kind::STRX;
				out.number = c.sized ( form - form_strx1 + 1 );
				return !c.failed;

			case form_addrx:
			case form_gnu_addr_index:
				out.kind = value_kind::ADDRX;
				out.number = c.uleb ( );
				return !c.failed;

			case form_addrx1:
			case form_addrx2:
			case form_addrx3:
			case form_addrx4:
				out.kind = value_kind::ADDRX;
				out.number = c.sized ( form - form_addrx1 + 1 );
				return !c.failed;

			case form_llvm_addrx_offset:
				out.kind = value_kind::ADDRX;
				out.number = c.uleb ( );
				out.length = c.u32 ( );
				return !c.failed;

			case form_loclistx:
				out.kind = value_kind::LOCLISTX;
				out.number = c.uleb ( );
				return !c.failed;

			case form_rnglistx:
				out.kind = value_kind::RNGLISTX;
				out.number = c.uleb ( );
				return !c.failed;

			case form_indirect:
				form = static_cast < uint32_t > ( c.uleb ( ) );

				if ( c.failed || form == form_indirect || form == form_implicit_const )
					return false;

				continue;

			default:
				return false;

		}

	}

	return false;

}

bool loader::dwarf::skip_die ( const context& state, cursor& c, const unit& owner, const abbrev& item ) {

	if ( !item.valid )
		return false;

	if ( !item.variable )
		return c.skip ( skip_size ( item, owner.shape ) );

	form_value value;

	for ( uint32_t k = 0; k < item.count; k++ ) {

		const abbrev_spec& spec = state.specs [ item.first + k ];

		if ( !read_form ( c, owner, spec.form, spec.implicit, value ) )
			return false;

	}

	return true;

}

bool loader::dwarf::read_die ( const context& state, int32_t index, die_view& out ) {

	out = die_view ( );

	int32_t owner_index = unit_of ( state, index );

	if ( owner_index < 0 )
		return false;

	const unit& owner = state.units [ static_cast < size_t > ( owner_index ) ];
	uint64_t key = state.die_keys [ static_cast < size_t > ( index ) ];
	const section_data& source = state.section ( owner.where );
	cursor c ( source.data, source.size, key & ~types_bit, state.big );

	c.uleb ( );

	const abbrev& item = state.abbrevs [ state.die_abbrevs [ static_cast < size_t > ( index ) ] ];

	out.index = index;
	out.unit = owner_index;
	out.tag = item.tag;
	out.children = item.children;

	for ( uint32_t k = 0; k < item.count; k++ ) {

		const abbrev_spec& spec = state.specs [ item.first + k ];
		form_value value;

		if ( !read_form ( c, owner, spec.form, spec.implicit, value ) )
			return false;

		assign_attribute ( out, spec.name, value );

	}

	return true;

}

bool loader::dwarf::text_of ( const context& state, const unit& owner, const form_value& value, const uint8_t*& text, uint64_t& length ) {

	text = nullptr;
	length = 0;

	switch ( value.kind ) {

		case value_kind::STRING:
			text = value.block;
			length = value.length;
			return text != nullptr;

		case value_kind::STRP: {

			const section_data& source = state.section ( part::STR );

			text = section_string ( source.data, source.size, value.number, length );

			return text != nullptr;

		}

		case value_kind::LINE_STRP: {

			const section_data& source = state.section ( part::LINE_STR );

			text = section_string ( source.data, source.size, value.number, length );

			return text != nullptr;

		}

		case value_kind::STRX: {

			const section_data& offsets = state.section ( part::STR_OFFSETS );
			uint64_t size = owner.shape.offset_size;

			if ( !offsets.data || value.number > ( offsets.size / size ) )
				return false;

			uint64_t at = owner.str_offsets_base + value.number * size;

			if ( at < owner.str_offsets_base || at + size > offsets.size )
				return false;

			cursor c ( offsets.data, offsets.size, at, state.big );
			uint64_t where = c.sized ( static_cast < uint32_t > ( size ) );
			const section_data& source = state.section ( part::STR );

			text = section_string ( source.data, source.size, where, length );

			return text != nullptr;

		}

		default:
			return false;

	}

}

bool loader::dwarf::address_index ( const context& state, const unit& owner, uint64_t index, uint64_t& out ) {

	const section_data& source = state.section ( part::ADDR );
	uint64_t size = owner.shape.address_size;

	out = 0;

	if ( !source.data || !size || index > source.size / size )
		return false;

	uint64_t at = owner.addr_base + index * size;

	if ( at < owner.addr_base || at + size > source.size )
		return false;

	cursor c ( source.data, source.size, at, state.big );

	out = c.sized ( static_cast < uint32_t > ( size ) );

	return !c.failed;

}

bool loader::dwarf::address_of ( const context& state, const unit& owner, const form_value& value, uint64_t& out ) {

	out = 0;

	if ( value.kind == value_kind::ADDRESS ) {

		out = value.number;

		return true;

	}

	if ( value.kind != value_kind::ADDRX )
		return false;

	if ( !address_index ( state, owner, value.number, out ) )
		return false;

	if ( value.form == form_llvm_addrx_offset )
		out += value.length;

	return true;

}

bool loader::dwarf::unsigned_of ( const form_value& value, uint64_t& out ) {

	out = 0;

	if ( value.kind != value_kind::CONSTANT && value.kind != value_kind::SIGNED && value.kind != value_kind::FLAG )
		return false;

	out = value.number;

	return true;

}

int64_t loader::dwarf::signed_of ( const form_value& value, bool extend ) {

	if ( value.kind == value_kind::SIGNED || !extend || value.width >= 8 || !value.width )
		return static_cast < int64_t > ( value.number );

	uint32_t shift = 64 - value.width * 8u;

	return static_cast < int64_t > ( value.number << shift ) >> shift;

}

int32_t loader::dwarf::target_of ( const context& state, const form_value& value ) {

	if ( value.kind == value_kind::REFERENCE )
		return die_at ( state, value.number );

	if ( value.kind == value_kind::SIGNATURE )
		return state.signatures.find ( value.number );

	return -1;

}

bool loader::dwarf::section_offset ( const form_value& value, uint64_t& out ) {

	out = value.number;

	return value.kind == value_kind::OFFSET || ( value.kind == value_kind::CONSTANT && ( value.width == 4 || value.width == 8 ) );

}
