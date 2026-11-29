#include "loader/minidump/images/images.h"

bool loader::minidump_view::bytes ( uint64_t address, uint8_t* out, uint32_t count ) const {

	const base::list < section >& sections = file->sections;

	if ( last < 0 || last >= sections.count ( ) || address < sections [ static_cast < size_t > ( last ) ].address || address - sections [ static_cast < size_t > ( last ) ].address >= sections [ static_cast < size_t > ( last ) ].raw ) {

		last = -1;

		for ( int32_t i = 1; i < sections.count ( ); i++ ) {

			const section& item = sections [ static_cast < size_t > ( i ) ];

			if ( item.raw && address >= item.address && address - item.address < item.raw ) {

				last = i;

				break;

			}

		}

		if ( last < 0 )
			return false;

	}

	const section& item = sections [ static_cast < size_t > ( last ) ];
	uint64_t delta = address - item.address;

	if ( count > item.raw - delta || item.offset + delta + count > file->size )
		return false;

	for ( uint32_t i = 0; i < count; i++ )
		out [ i ] = file->data [ item.offset + delta + i ];

	return true;

}

uint16_t loader::minidump_view::u16 ( uint64_t address ) const {

	uint8_t b [ 2 ] = { };

	if ( !bytes ( address, b, 2 ) )
		return 0;

	return static_cast < uint16_t > ( b [ 0 ] | ( b [ 1 ] << 8 ) );

}

uint32_t loader::minidump_view::u32 ( uint64_t address ) const {

	uint8_t b [ 4 ] = { };

	if ( !bytes ( address, b, 4 ) )
		return 0;

	return static_cast < uint32_t > ( b [ 0 ] ) | ( static_cast < uint32_t > ( b [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( b [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( b [ 3 ] ) << 24 );

}

uint64_t loader::minidump_view::u64 ( uint64_t address ) const {

	return static_cast < uint64_t > ( u32 ( address ) ) | ( static_cast < uint64_t > ( u32 ( address + 4 ) ) << 32 );

}

bool loader::minidump_view::name ( uint64_t address, base::text& out ) const {

	wchar_t buffer [ 260 ];
	int32_t length = 0;

	while ( length < 259 ) {

		uint8_t c = 0;

		if ( !bytes ( address + static_cast < uint64_t > ( length ), &c, 1 ) || !c )
			break;

		buffer [ length++ ] = static_cast < wchar_t > ( c );

	}

	buffer [ length ] = 0;
	out.set ( buffer );

	return length > 0;

}

bool loader::minidump_code_at ( const binary& file, uint64_t address ) {

	int32_t owner = file.section_at ( address );

	return owner > 0 && file.sections [ static_cast < size_t > ( owner ) ].type == kind::CODE && file.sections [ static_cast < size_t > ( owner ) ].raw;

}

void loader::minidump_name_pe_sections ( binary& file, const crash_module& module, const minidump_view& view, uint64_t table, uint16_t count ) {

	for ( uint16_t s = 0; s < count && s < 96; s++ ) {

		uint64_t at = table + static_cast < uint64_t > ( s ) * 40;
		uint8_t raw_name [ 8 ] = { };

		if ( !view.bytes ( at, raw_name, 8 ) )
			break;

		uint32_t virtual_size = view.u32 ( at + 8 );
		uint64_t start = module.base + view.u32 ( at + 12 );
		uint64_t end = start + ( virtual_size ? virtual_size : view.u32 ( at + 16 ) );
		uint32_t flags = view.u32 ( at + 36 );
		base::writer label;

		label.add ( module.name.get ( ) ).add ( L" " );

		for ( int32_t k = 0; k < 8 && raw_name [ k ]; k++ )
			label.add ( static_cast < wchar_t > ( raw_name [ k ] ) );

		for ( int32_t i = 1; i < file.sections.count ( ); i++ ) {

			section& item = file.sections [ static_cast < size_t > ( i ) ];

			if ( item.address < start || item.address >= end )
				continue;

			crash_section_name ( item, label.text ( ) );

			if ( item.flags )
				continue;

			item.execute = ( flags & 0x20000000u ) != 0;
			item.read = true;
			item.write = ( flags & 0x80000000u ) != 0;
			item.type = item.execute || ( flags & 0x20u ) ? kind::CODE : ( item.write ? kind::DATA : kind::CONSTANT );

		}

	}

}

void loader::minidump_read_exports ( binary& file, const minidump_view& view, uint64_t base, uint32_t rva, uint32_t length ) {

	uint64_t at = base + rva;
	uint32_t function_count = base::min ( view.u32 ( at + 20 ), 65536u );
	uint32_t name_count = base::min ( view.u32 ( at + 24 ), 65536u );
	uint64_t functions = base + view.u32 ( at + 28 );
	uint64_t names = base + view.u32 ( at + 32 );
	uint64_t ordinals = base + view.u32 ( at + 36 );
	bool main = base == file.base;

	for ( uint32_t n = 0; n < name_count; n++ ) {

		uint16_t index = view.u16 ( ordinals + static_cast < uint64_t > ( n ) * 2 );
		uint32_t target = index < function_count ? view.u32 ( functions + static_cast < uint64_t > ( index ) * 4 ) : 0;
		base::text label;

		if ( !target || ( target >= rva && target < rva + length ) || !view.name ( base + view.u32 ( names + static_cast < uint64_t > ( n ) * 4 ), label ) )
			continue;

		uint64_t address = base + target;

		if ( main ) {

			exported& item = file.exports.emplace ( );

			item.name = label;
			item.address = address;
			item.ordinal = view.u32 ( at + 16 ) + index;

		}

		if ( minidump_code_at ( file, address ) ) {

			symbol& item = file.functions.emplace ( );

			item.name = base::move ( label );
			item.address = address;
			item.type = symbol_kind::EXPORT;

		} else
			crash_add_label ( file, label.get ( ), address );

	}

}

void loader::minidump_read_imports ( binary& file, const minidump_view& view, uint64_t base, uint32_t rva, bool plus ) {

	uint32_t step = plus ? 8 : 4;

	for ( int32_t index = 0; index < 4096; index++ ) {

		uint64_t at = base + rva + static_cast < uint64_t > ( index ) * 20;
		uint8_t probe [ 20 ];

		if ( !view.bytes ( at, probe, 20 ) )
			break;

		uint32_t lookup = view.u32 ( at );
		uint32_t name_rva = view.u32 ( at + 12 );
		uint32_t thunk = view.u32 ( at + 16 );

		if ( !lookup && !name_rva && !thunk )
			break;

		int32_t owner_index = file.modules.count ( );
		module& owner = file.modules.emplace ( );

		if ( !view.name ( base + name_rva, owner.name ) )
			owner.name.set ( L"(unnamed)" );

		owner.first = file.imports.count ( );

		if ( !lookup ) {

			owner.count = 0;

			continue;

		}

		for ( uint32_t k = 0; k < 65536; k++ ) {

			uint64_t entry = base + lookup + static_cast < uint64_t > ( k ) * step;
			uint64_t value = plus ? view.u64 ( entry ) : view.u32 ( entry );

			if ( !value )
				break;

			import& item = file.imports.emplace ( );
			bool ordinal = plus ? ( value >> 63 ) != 0 : ( value >> 31 ) != 0;

			item.owner = owner_index;
			item.slot = base + thunk + static_cast < uint64_t > ( k ) * step;

			if ( ordinal ) {

				item.by_ordinal = true;
				item.ordinal = static_cast < uint32_t > ( value & 0xFFFF );

			} else {

				uint64_t hint = base + static_cast < uint32_t > ( value & 0x7FFFFFFF );

				item.ordinal = view.u16 ( hint );
				view.name ( hint + 2, item.name );

			}

		}

		file.modules [ static_cast < size_t > ( owner_index ) ].count = file.imports.count ( ) - file.modules [ static_cast < size_t > ( owner_index ) ].first;

	}

}

bool loader::minidump_read_image ( binary& file, crash_image& image, int32_t index, bool main ) {

	crash_module& module = image.modules [ static_cast < size_t > ( index ) ];
	minidump_view view;
	uint64_t base = module.base;

	view.file = &file;

	if ( module.unloaded || view.u16 ( base ) != 0x5A4D )
		return false;

	uint32_t header = view.u32 ( base + 0x3C );

	if ( header < 4 || header > 0x1000 || view.u32 ( base + header ) != 0x00004550u )
		return false;

	uint64_t file_header = base + header + 4;
	uint16_t count = view.u16 ( file_header + 2 );
	uint16_t optional_size = view.u16 ( file_header + 16 );
	uint64_t optional = file_header + 20;
	uint16_t magic = view.u16 ( optional );

	if ( magic != 0x10B && magic != 0x20B )
		return false;

	bool plus = magic == 0x20B;
	uint32_t fixed = plus ? 112 : 96;
	uint32_t entry_rva = view.u32 ( optional + 16 );
	uint32_t listed = view.u32 ( optional + ( plus ? 108 : 92 ) );
	uint32_t room = optional_size > fixed ? ( optional_size - fixed ) / 8 : 0;
	int32_t directories = static_cast < int32_t > ( base::min ( base::min ( listed, room ), 16u ) );
	uint32_t export_rva = directories > 0 ? view.u32 ( optional + fixed ) : 0;
	uint32_t export_size = directories > 0 ? view.u32 ( optional + fixed + 4 ) : 0;
	uint32_t import_rva = directories > 1 ? view.u32 ( optional + fixed + 8 ) : 0;

	module.mapped = true;
	minidump_name_pe_sections ( file, module, view, optional + optional_size, count );

	if ( main ) {

		file.stamp = view.u32 ( file_header + 4 );
		file.characteristics = view.u16 ( file_header + 18 );
		file.subsystem = view.u16 ( optional + 68 );
		file.dll_flags = view.u16 ( optional + 70 );
		file.dll = ( file.characteristics & 0x2000 ) != 0;
		file.directory_count = directories;

		for ( int32_t i = 0; i < directories; i++ ) {

			file.directories [ i ].address = view.u32 ( optional + fixed + static_cast < uint64_t > ( i ) * 8 );
			file.directories [ i ].size = view.u32 ( optional + fixed + static_cast < uint64_t > ( i ) * 8 + 4 );

		}

	}

	if ( entry_rva && minidump_code_at ( file, base + entry_rva ) ) {

		symbol& start = file.functions.emplace ( );
		wchar_t label [ 64 ];

		if ( main )
			start.name.set ( file.dll ? L"DllEntryPoint" : L"start" );
		else {

			base::writer text;

			crash_label_text ( module.name.get ( ), label, 48 );
			text.add ( label ).add ( L"_entry" );
			start.name.set ( text.text ( ) );

		}

		start.address = base + entry_rva;
		start.type = main ? symbol_kind::ENTRY : symbol_kind::EXPORT;

		if ( main )
			image.entry_point = start.address;

	}

	if ( export_rva && export_size )
		minidump_read_exports ( file, view, base, export_rva, export_size );

	if ( main && import_rva )
		minidump_read_imports ( file, view, base, import_rva, plus );

	return true;

}
