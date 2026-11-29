#include "loader/dwarf/image/image.h"
#include "loader/dwarf/sections/sections.h"
#include "loader/dwarf/reader/reader.h"
#include "loader/elf/elf.h"

const loader::dwarf::relocation_rule loader::dwarf::relocation_rules [ 29 ] = {
	{ 62, 1, 8, loader::dwarf::patch::ABSOLUTE },
	{ 62, 17, 8, loader::dwarf::patch::ABSOLUTE },
	{ 62, 10, 4, loader::dwarf::patch::ABSOLUTE },
	{ 62, 11, 4, loader::dwarf::patch::ABSOLUTE },
	{ 62, 21, 4, loader::dwarf::patch::ABSOLUTE },
	{ 3, 1, 4, loader::dwarf::patch::ABSOLUTE },
	{ 3, 32, 4, loader::dwarf::patch::ABSOLUTE },
	{ 183, 257, 8, loader::dwarf::patch::ABSOLUTE },
	{ 183, 1028, 8, loader::dwarf::patch::ABSOLUTE },
	{ 183, 258, 4, loader::dwarf::patch::ABSOLUTE },
	{ 183, 259, 2, loader::dwarf::patch::ABSOLUTE },
	{ 40, 2, 4, loader::dwarf::patch::ABSOLUTE },
	{ 21, 38, 8, loader::dwarf::patch::ABSOLUTE },
	{ 21, 1, 4, loader::dwarf::patch::ABSOLUTE },
	{ 243, 1, 4, loader::dwarf::patch::ABSOLUTE },
	{ 243, 2, 8, loader::dwarf::patch::ABSOLUTE },
	{ 243, 33, 1, loader::dwarf::patch::ADD },
	{ 243, 34, 2, loader::dwarf::patch::ADD },
	{ 243, 35, 4, loader::dwarf::patch::ADD },
	{ 243, 36, 8, loader::dwarf::patch::ADD },
	{ 243, 37, 1, loader::dwarf::patch::SUBTRACT },
	{ 243, 38, 2, loader::dwarf::patch::SUBTRACT },
	{ 243, 39, 4, loader::dwarf::patch::SUBTRACT },
	{ 243, 40, 8, loader::dwarf::patch::SUBTRACT },
	{ 243, 52, 1, loader::dwarf::patch::SUBTRACT6 },
	{ 243, 53, 1, loader::dwarf::patch::SET6 },
	{ 243, 54, 1, loader::dwarf::patch::SET },
	{ 243, 55, 2, loader::dwarf::patch::SET },
	{ 243, 56, 4, loader::dwarf::patch::SET },
};

loader::dwarf::patch loader::dwarf::relocation_kind ( uint16_t machine, uint32_t type, uint32_t& width ) {

	width = 0;

	for ( const loader::dwarf::relocation_rule& rule : relocation_rules ) {

		if ( rule.machine == machine && rule.type == type ) {

			width = rule.width;

			return rule.kind;

		}

	}

	return loader::dwarf::patch::NONE;

}

uint64_t loader::dwarf::image_load_value ( const uint8_t* at, uint32_t width, bool big ) {

	uint64_t value = 0;

	for ( uint32_t i = 0; i < width; i++ )
		value |= static_cast < uint64_t > ( at [ i ] ) << ( big ? ( width - 1 - i ) * 8 : i * 8 );

	return value;

}

void loader::dwarf::image_store_value ( uint8_t* at, uint32_t width, bool big, uint64_t value ) {

	for ( uint32_t i = 0; i < width; i++ )
		at [ i ] = static_cast < uint8_t > ( value >> ( big ? ( width - 1 - i ) * 8 : i * 8 ) );

}

void loader::dwarf::image_copy_name ( const uint8_t* data, uint64_t size, uint64_t at, uint64_t limit, base::text& out ) {

	wchar_t buffer [ 64 ];
	int32_t n = 0;

	for ( ; at < size && at < limit && n < 63; at++ ) {

		if ( !data [ at ] )
			break;

		buffer [ n++ ] = static_cast < wchar_t > ( data [ at ] );

	}

	buffer [ n ] = 0;
	out.set ( buffer );

}

void loader::dwarf::relocate_elf ( const elf_view& view, const base::list < elf_header_entry >& headers, uint32_t target, base::list < uint8_t >& bytes ) {

	cursor c ( view.data, view.size, 0, view.big );

	for ( const elf_header_entry& table : headers ) {

		if ( ( table.type != 4 && table.type != 9 ) || table.info != target || table.link >= headers.size ( ) )
			continue;

		const elf_header_entry& symbols = headers [ table.link ];
		bool with_addend = table.type == 4;
		uint64_t step = table.entry_size ? table.entry_size : ( view.wide ? ( with_addend ? 24 : 16 ) : ( with_addend ? 12 : 8 ) );
		uint64_t symbol_step = symbols.entry_size ? symbols.entry_size : ( view.wide ? 24 : 16 );

		if ( step < ( view.wide ? 16u : 8u ) || table.offset >= view.size )
			continue;

		uint64_t total = base::min ( table.size, view.size - table.offset ) / step;

		for ( uint64_t k = 0; k < total; k++ ) {

			uint64_t at = table.offset + k * step;

			c.at = at;
			c.failed = false;

			uint64_t where = view.wide ? c.u64 ( ) : c.u32 ( );
			uint64_t info = view.wide ? c.u64 ( ) : c.u32 ( );
			int64_t addend = with_addend ? ( view.wide ? static_cast < int64_t > ( c.u64 ( ) ) : static_cast < int64_t > ( static_cast < int32_t > ( c.u32 ( ) ) ) ) : 0;
			uint64_t symbol = view.wide ? info >> 32 : info >> 8;
			uint32_t type = static_cast < uint32_t > ( view.wide ? info & 0xFFFFFFFFull : info & 0xFF );
			uint32_t width = 0;
			patch kind = relocation_kind ( view.machine, type, width );

			if ( c.failed || kind == patch::NONE || where > bytes.size ( ) || width > bytes.size ( ) - where )
				continue;

			uint64_t value = 0;

			if ( symbol ) {

				uint64_t entry = symbols.offset + symbol * symbol_step;

				if ( symbol * symbol_step >= symbols.size || entry + symbol_step > view.size )
					continue;

				c.at = entry;
				c.failed = false;

				uint16_t index = 0;

				if ( view.wide ) {

					c.at = entry + 6;
					index = c.u16 ( );
					value = c.u64 ( );

				} else {

					c.at = entry + 4;
					value = c.u32 ( );
					c.at = entry + 14;
					index = c.u16 ( );

				}

				if ( index && index < headers.size ( ) )
					value += headers [ index ].address;

			}

			uint8_t* spot = bytes.data ( ) + where;
			uint64_t existing = image_load_value ( spot, width, view.big );
			uint64_t amount = value + static_cast < uint64_t > ( with_addend ? addend : static_cast < int64_t > ( existing ) );

			switch ( kind ) {

				case patch::ABSOLUTE:
				case patch::SET:
					image_store_value ( spot, width, view.big, amount );
					break;

				case patch::ADD:
					image_store_value ( spot, width, view.big, existing + value + static_cast < uint64_t > ( addend ) );
					break;

				case patch::SUBTRACT:
					image_store_value ( spot, width, view.big, existing - value - static_cast < uint64_t > ( addend ) );
					break;

				case patch::SUBTRACT6:
					spot [ 0 ] = static_cast < uint8_t > ( ( spot [ 0 ] & 0xC0 ) | ( ( spot [ 0 ] - value - static_cast < uint64_t > ( addend ) ) & 0x3F ) );
					break;

				case patch::SET6:
					spot [ 0 ] = static_cast < uint8_t > ( ( spot [ 0 ] & 0xC0 ) | ( ( value + static_cast < uint64_t > ( addend ) ) & 0x3F ) );
					break;

				default:
					break;

			}

		}

	}

}

bool loader::dwarf::gather_elf ( const uint8_t* data, uint64_t size, image_sections& out ) {

	if ( !data || size < 52 || data [ 0 ] != 0x7F || data [ 1 ] != 'E' || data [ 2 ] != 'L' || data [ 3 ] != 'F' )
		return false;

	elf_view view;

	view.data = data;
	view.size = size;
	view.wide = data [ 4 ] == 2;
	view.big = data [ 5 ] == 2;

	if ( view.wide && size < 64 )
		return false;

	cursor c ( data, size, 16, view.big );

	view.type = c.u16 ( );
	view.machine = c.u16 ( );
	c.at = view.wide ? 40 : 32;

	uint64_t table = view.wide ? c.u64 ( ) : c.u32 ( );

	c.at = view.wide ? 58 : 46;

	uint64_t entry = c.u16 ( );
	uint64_t count = c.u16 ( );
	uint64_t names_index = c.u16 ( );
	uint64_t minimum = view.wide ? 64 : 40;

	if ( !table || table >= size || entry < minimum )
		return false;

	if ( !count || names_index == 0xFFFF ) {

		c.at = table + ( view.wide ? 32 : 20 );

		uint64_t first_size = view.wide ? c.u64 ( ) : c.u32 ( );

		c.at = table + ( view.wide ? 40 : 24 );

		uint64_t first_link = c.u32 ( );

		if ( !count )
			count = first_size;

		if ( names_index == 0xFFFF )
			names_index = first_link;

	}

	count = base::min ( count, ( size - table ) / entry );

	base::list < elf_header_entry > headers;

	for ( uint64_t i = 0; i < count; i++ ) {

		uint64_t at = table + i * entry;
		elf_header_entry& h = headers.emplace ( );

		c.at = at;
		c.failed = false;
		h.name = c.u32 ( );
		h.type = c.u32 ( );
		h.flags = view.wide ? c.u64 ( ) : c.u32 ( );
		h.address = view.wide ? c.u64 ( ) : c.u32 ( );
		h.offset = view.wide ? c.u64 ( ) : c.u32 ( );
		h.size = view.wide ? c.u64 ( ) : c.u32 ( );
		h.link = c.u32 ( );
		h.info = c.u32 ( );

		uint64_t alignment = view.wide ? c.u64 ( ) : c.u32 ( );

		h.entry_size = view.wide ? c.u64 ( ) : c.u32 ( );
		h.alignment = alignment;

	}

	if ( view.type == 1 ) {

		uint64_t cursor = relocatable_first;

		for ( elf_header_entry& h : headers ) {

			if ( !( h.flags & 2 ) || h.type == 0 || !h.size )
				continue;

			cursor = relocatable_place ( cursor, h.alignment );
			h.address = cursor;
			cursor += h.size;

		}

	}

	out.big = view.big;
	out.address_size = view.wide ? 8 : 4;
	out.relocatable = view.type == 1;
	out.lowest = ~0ull;

	uint64_t names_offset = names_index < headers.size ( ) ? headers [ names_index ].offset : 0;
	uint64_t names_size = names_index < headers.size ( ) ? headers [ names_index ].size : 0;

	for ( uint64_t i = 0; i < headers.size ( ); i++ ) {

		const elf_header_entry& h = headers [ i ];

		if ( ( h.flags & 2 ) && h.address && h.type != 0 )
			out.lowest = base::min ( out.lowest, h.address );

		if ( h.type == 8 || h.type == 0 || !names_offset || h.name >= names_size )
			continue;

		base::text name;
		bool zdebug = false;

		image_copy_name ( data, size, names_offset + h.name, names_offset + names_size, name );

		if ( part_of ( name.get ( ), zdebug ) < 0 || h.offset >= size )
			continue;

		image_section& item = out.items.emplace ( );

		item.name = base::move ( name );
		item.data = data + h.offset;
		item.size = base::min ( h.size, size - h.offset );
		item.compressed = ( h.flags & 0x800 ) != 0;

		if ( !out.relocatable )
			continue;

		bool relocated = false;

		for ( const elf_header_entry& other : headers )
			relocated = relocated || ( ( other.type == 4 || other.type == 9 ) && other.info == i );

		if ( !relocated )
			continue;

		base::list < uint8_t > bytes;

		if ( item.compressed ) {

			if ( !unpack_elf ( item.data, item.size, view.big, view.wide, bytes ) )
				continue;

		} else {

			bytes.resize ( static_cast < size_t > ( item.size ) );

			for ( uint64_t k = 0; k < item.size; k++ )
				bytes [ static_cast < size_t > ( k ) ] = item.data [ k ];

		}

		relocate_elf ( view, headers, static_cast < uint32_t > ( i ), bytes );
		out.owned.push ( base::move ( bytes ) );
		item.data = out.owned.back ( ).data ( );
		item.size = out.owned.back ( ).size ( );
		item.compressed = false;

	}

	if ( out.lowest == ~0ull )
		out.lowest = 0;

	return true;

}

bool loader::dwarf::gather_macho ( const loader::binary& file, image_sections& out ) {

	out.address_size = file.type == loader::format::MACHO64 ? 8 : 4;
	out.big = false;
	out.lowest = file.base;

	for ( const loader::section& item : file.sections ) {

		if ( item.type == loader::kind::HEADER && item.offset + 4 <= file.size ) {

			uint32_t magic = static_cast < uint32_t > ( image_load_value ( file.data + item.offset, 4, false ) );

			out.big = magic == 0xCEFAEDFEu || magic == 0xCFFAEDFEu;

			continue;

		}

		bool zdebug = false;

		if ( part_of ( item.name, zdebug ) < 0 || item.offset >= file.size || !item.raw )
			continue;

		image_section& made = out.items.emplace ( );

		made.name.set ( item.name );
		made.data = file.data + item.offset;
		made.size = base::min ( item.raw, file.size - item.offset );

	}

	return true;

}

bool loader::dwarf::gather_pe ( const uint8_t* data, uint64_t size, image_sections& out ) {

	if ( !data || size < 0x40 || data [ 0 ] != 'M' || data [ 1 ] != 'Z' )
		return false;

	cursor c ( data, size, 0x3C, false );
	uint64_t header = c.u32 ( );

	if ( header + 24 > size || data [ header ] != 'P' || data [ header + 1 ] != 'E' || data [ header + 2 ] || data [ header + 3 ] )
		return false;

	c.at = header + 6;

	uint64_t count = c.u16 ( );

	c.at = header + 12;

	uint64_t symbols = c.u32 ( );
	uint64_t symbol_count = c.u32 ( );
	uint64_t optional_size = c.u16 ( );

	c.at = header + 24;

	uint16_t magic = c.u16 ( );

	out.big = false;
	out.address_size = magic == 0x20B ? 8 : 4;
	c.at = header + 24 + ( magic == 0x20B ? 24 : 28 );
	out.lowest = magic == 0x20B ? c.u64 ( ) : c.u32 ( );

	uint64_t table = header + 24 + optional_size;
	uint64_t strings = symbols ? symbols + symbol_count * 18 : 0;

	for ( uint64_t i = 0; i < count && i < 96; i++ ) {

		uint64_t at = table + i * 40;

		if ( at + 40 > size )
			break;

		base::text name;

		if ( data [ at ] == '/' && strings ) {

			uint64_t offset = 0;

			for ( uint64_t k = 1; k < 8 && data [ at + k ] >= '0' && data [ at + k ] <= '9'; k++ )
				offset = offset * 10 + ( data [ at + k ] - '0' );

			image_copy_name ( data, size, strings + offset, size, name );

		} else
			image_copy_name ( data, size, at, at + 8, name );

		bool zdebug = false;

		if ( part_of ( name.get ( ), zdebug ) < 0 )
			continue;

		c.at = at + 8;

		uint64_t virtual_size = c.u32 ( );

		c.at = at + 16;

		uint64_t raw_size = c.u32 ( );
		uint64_t raw_offset = c.u32 ( );
		uint64_t length = virtual_size && virtual_size <= raw_size ? virtual_size : raw_size;

		if ( raw_offset >= size || !length )
			continue;

		image_section& made = out.items.emplace ( );

		made.name = base::move ( name );
		made.data = data + raw_offset;
		made.size = base::min ( length, size - raw_offset );

	}

	return true;

}

bool loader::dwarf::gather_image ( const loader::binary& file, image_sections& out ) {

	switch ( file.type ) {

		case loader::format::MACHO32:
		case loader::format::MACHO64:
			return gather_macho ( file, out );

		case loader::format::PE32:
		case loader::format::PE64:
			return gather_pe ( file.data, file.size, out );

		default:
			return gather_elf ( file.data, file.size, out );

	}

}
