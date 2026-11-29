#include "loader/dos/ne/ne.h"
#include "loader/dos/segments/segments.h"
#include "base/sort/sort.h"

const wchar_t* loader::ne_target_name ( uint8_t target ) {

	switch ( target ) {

		case 1:
			return L"OS/2";

		case 2:
			return L"Windows";

		case 3:
			return L"European MS-DOS 4";

		case 4:
			return L"Windows 386";

		case 5:
			return L"Borland Operating System Services";

		default:
			return L"an unspecified system";

	}

}

bool loader::ne_read ( const binary& file, ne_info& out ) {

	out = ne_info ( );

	if ( file.size < 0x40 || file.read16 ( 0 ) != 0x5A4D )
		return false;

	uint64_t at = file.read32 ( 0x3C );

	if ( at < 0x40 || at + 0x40 > file.size || file.data [ at ] != 'N' || file.data [ at + 1 ] != 'E' )
		return false;

	out.at = at;
	out.linker = file.data [ at + 2 ];
	out.revision = file.data [ at + 3 ];
	out.entry_table = file.read16 ( at + 4 );
	out.entry_length = file.read16 ( at + 6 );
	out.flags = file.read16 ( at + 12 );
	out.auto_data = file.read16 ( at + 14 );
	out.heap = file.read16 ( at + 16 );
	out.stack = file.read16 ( at + 18 );
	out.ip = file.read16 ( at + 20 );
	out.cs = file.read16 ( at + 22 );
	out.sp = file.read16 ( at + 24 );
	out.ss = file.read16 ( at + 26 );
	out.segment_count = file.read16 ( at + 28 );
	out.module_count = file.read16 ( at + 30 );
	out.nonresident_size = file.read16 ( at + 32 );
	out.segment_table = file.read16 ( at + 34 );
	out.resource_table = file.read16 ( at + 36 );
	out.resident_table = file.read16 ( at + 38 );
	out.module_table = file.read16 ( at + 40 );
	out.import_table = file.read16 ( at + 42 );
	out.nonresident_table = file.read32 ( at + 44 );
	out.movable = file.read16 ( at + 48 );
	out.shift = file.read16 ( at + 50 );
	out.target = file.data [ at + 54 ];
	out.windows = file.read16 ( at + 62 );

	if ( !out.shift )
		out.shift = 9;

	if ( out.shift > 16 || out.segment_count > 254 || at + out.segment_table + static_cast < uint64_t > ( out.segment_count ) * 8 > file.size )
		return false;

	return true;

}

void loader::ne_read_segments ( const binary& file, const ne_info& info, base::list < ne_segment >& out ) {

	uint32_t paragraph = ne_first_paragraph;

	for ( uint32_t i = 0; i < info.segment_count; i++ ) {

		uint64_t at = info.at + info.segment_table + static_cast < uint64_t > ( i ) * 8;
		ne_segment& item = out.emplace ( );
		uint16_t length = file.read16 ( at + 2 );
		uint16_t alloc = file.read16 ( at + 6 );

		item.offset = static_cast < uint64_t > ( file.read16 ( at ) ) << info.shift;
		item.length = item.offset ? ( length ? length : 0x10000u ) : 0;
		item.flags = file.read16 ( at + 4 );
		item.alloc = alloc ? alloc : 0x10000u;
		item.paragraph = paragraph;

		if ( item.offset >= file.size ) {

			item.offset = 0;
			item.length = 0;

		} else if ( item.offset + item.length > file.size )
			item.length = static_cast < uint32_t > ( file.size - item.offset );

		paragraph += ( base::max ( item.length, item.alloc ) + 15 ) >> 4;

	}

}

void loader::ne_read_entries ( const binary& file, const ne_info& info, base::list < ne_entry >& out ) {

	uint64_t at = info.at + info.entry_table;
	uint64_t end = base::min ( at + info.entry_length, file.size );
	uint16_t ordinal = 1;

	while ( at + 2 <= end ) {

		uint8_t count = file.data [ at ];
		uint8_t type = file.data [ at + 1 ];

		at += 2;

		if ( !count )
			break;

		if ( !type ) {

			ordinal = static_cast < uint16_t > ( ordinal + count );

			continue;

		}

		uint64_t stride = type == 0xFF ? 6 : 3;

		for ( uint32_t k = 0; k < count && at + stride <= end; k++ ) {

			ne_entry& item = out.emplace ( );

			item.ordinal = ordinal++;
			item.flags = file.data [ at ];

			if ( type == 0xFF ) {

				item.segment = file.data [ at + 3 ];
				item.offset = file.read16 ( at + 4 );

			} else {

				item.segment = type == 0xFE ? 0 : type;
				item.offset = file.read16 ( at + 1 );

			}

			at += stride;

		}

	}

}

void loader::ne_read_names ( binary& file, uint64_t at, uint64_t end, base::list < ne_entry >& entries, const base::list < ne_segment >& segments, base::text& first ) {

	bool lead = true;

	end = base::min ( end, file.size );

	while ( at < end ) {

		base::text name;
		int32_t length = real_pascal ( file, at, name );

		if ( !length )
			break;

		uint16_t ordinal = file.read16 ( at + 1 + static_cast < uint64_t > ( length ) );

		at += 3 + static_cast < uint64_t > ( length );

		if ( lead ) {

			first = name;
			lead = false;

			continue;

		}

		for ( ne_entry& item : entries ) {

			if ( item.ordinal != ordinal || !item.segment || item.segment > segments.count ( ) )
				continue;

			const ne_segment& owner = segments [ static_cast < size_t > ( item.segment - 1 ) ];
			uint64_t address = static_cast < uint64_t > ( owner.paragraph ) * 16 + item.offset;
			exported& made = file.exports.emplace ( );

			made.name = name;
			made.ordinal = ordinal;
			made.address = address;
			item.named = true;

			if ( !( owner.flags & 1 ) ) {

				symbol& code = file.functions.emplace ( );

				code.name = name;
				code.address = address;
				code.type = symbol_kind::EXPORT;

			}

			break;

		}

	}

}

int32_t loader::ne_find_import ( const base::list < ne_import >& imports, uint16_t module, uint16_t value, bool by_name ) {

	for ( int32_t i = 0; i < imports.count ( ); i++ ) {

		const ne_import& item = imports [ static_cast < size_t > ( i ) ];

		if ( item.module == module && item.value == value && item.by_name == by_name )
			return i;

	}

	return -1;

}

void loader::ne_patch ( binary& file, uint64_t at, uint64_t limit, uint8_t source, uint32_t selector, uint32_t offset, bool additive ) {

	uint8_t* image = file.owned.data ( );

	auto word = [ & ] ( uint64_t where, uint32_t value, bool add ) {

		if ( where + 2 > limit )
			return;

		if ( add )
			value += file.read16 ( where );

		image [ where ] = static_cast < uint8_t > ( value );
		image [ where + 1 ] = static_cast < uint8_t > ( value >> 8 );

	};

	switch ( source ) {

		case 0:

			if ( at < limit )
				image [ at ] = static_cast < uint8_t > ( additive ? image [ at ] + offset : offset );

			break;

		case 2:
			word ( at, selector, false );
			break;

		case 3:
			word ( at, offset, additive );
			word ( at + 2, selector, false );
			break;

		case 5:
			word ( at, offset, additive );
			break;

		case 11:
			word ( at, offset, additive );
			word ( at + 2, 0, false );
			word ( at + 4, selector, false );
			break;

		case 13:
			word ( at, offset, additive );
			word ( at + 2, 0, false );
			break;

		default:
			break;

	}

}

int32_t loader::ne_relocate ( binary& file, const base::list < ne_segment >& segments, const base::list < ne_entry >& entries, base::list < ne_import >& imports, uint32_t import_paragraph, bool apply ) {

	int32_t applied = 0;

	for ( const ne_segment& owner : segments ) {

		if ( !( owner.flags & 0x0100 ) || !owner.offset )
			continue;

		uint64_t table = owner.offset + owner.length;

		if ( table + 2 > file.size )
			continue;

		uint32_t count = file.read16 ( table );
		uint64_t limit = owner.offset + owner.length;

		for ( uint32_t r = 0; r < count; r++ ) {

			uint64_t at = table + 2 + static_cast < uint64_t > ( r ) * 8;

			if ( at + 8 > file.size )
				break;

			uint8_t source = file.data [ at ];
			uint8_t flags = file.data [ at + 1 ];
			uint16_t where = file.read16 ( at + 2 );
			uint16_t first = file.read16 ( at + 4 );
			uint16_t second = file.read16 ( at + 6 );
			uint8_t target = flags & 3;
			bool additive = ( flags & 4 ) != 0;
			uint32_t selector = 0;
			uint32_t offset = 0;
			bool known = false;

			if ( target == 0 ) {

				uint32_t segment = first & 0xFF;

				offset = second;

				if ( segment == 0xFF ) {

					for ( const ne_entry& item : entries ) {

						if ( item.ordinal == second ) {

							segment = item.segment;
							offset = item.offset;

							break;

						}

					}

				}

				if ( segment && segment <= static_cast < uint32_t > ( segments.count ( ) ) ) {

					selector = segments [ static_cast < size_t > ( segment - 1 ) ].paragraph;
					known = true;

				}

			} else if ( target == 1 || target == 2 ) {

				bool by_name = target == 2;
				int32_t index = ne_find_import ( imports, first, second, by_name );

				if ( !apply ) {

					if ( index < 0 ) {

						ne_import& item = imports.emplace ( );

						item.module = first;
						item.value = second;
						item.by_name = by_name;

					}

					continue;

				}

				if ( index >= 0 ) {

					uint64_t address = imports [ static_cast < size_t > ( index ) ].address;

					selector = import_paragraph;
					offset = static_cast < uint32_t > ( address - static_cast < uint64_t > ( selector ) * 16 );
					known = true;

				}

			}

			if ( !apply || !known )
				continue;

			uint64_t spot = owner.offset + where;

			if ( additive ) {

				ne_patch ( file, spot, limit, source, selector, offset, true );
				applied++;

				continue;

			}

			for ( int32_t guard = 0; guard < 0x10000 && spot + 2 <= limit; guard++ ) {

				uint16_t next = file.read16 ( spot );

				ne_patch ( file, spot, limit, source, selector, offset, false );
				applied++;

				if ( next == 0xFFFF || source == 0 )
					break;

				spot = owner.offset + next;

			}

		}

	}

	return applied;

}

void loader::ne_imports ( binary& file, const ne_info& info, base::list < ne_import >& imports, uint32_t paragraph ) {

	base::sort ( imports.data ( ), imports.count ( ), [ ] ( const ne_import& a, const ne_import& b ) { return a.module < b.module || ( a.module == b.module && ( a.by_name < b.by_name || ( a.by_name == b.by_name && a.value < b.value ) ) ); } );

	for ( uint32_t m = 0; m < info.module_count; m++ ) {

		module& item = file.modules.emplace ( );
		uint16_t name_at = file.read16 ( info.at + info.module_table + static_cast < uint64_t > ( m ) * 2 );

		real_pascal ( file, info.at + info.import_table + name_at, item.name );
		item.first = file.imports.count ( );

		for ( int32_t i = 0; i < imports.count ( ); i++ ) {

			ne_import& used = imports [ static_cast < size_t > ( i ) ];

			if ( used.module != m + 1 )
				continue;

			used.address = static_cast < uint64_t > ( paragraph ) * 16 + static_cast < uint64_t > ( i ) * 4;

			import& made = file.imports.emplace ( );
			base::writer label;

			made.owner = static_cast < int32_t > ( m );
			made.slot = used.address;
			made.by_ordinal = !used.by_name;
			made.ordinal = used.by_name ? 0 : used.value;

			if ( used.by_name )
				real_pascal ( file, info.at + info.import_table + used.value, made.name );

			label.add ( item.name.get ( ) ).add ( L"." );

			if ( used.by_name )
				label.add ( made.name.get ( ) );
			else
				label.number ( used.value );

			symbol& mark = file.labels.emplace ( );

			mark.name.set ( label.text ( ) );
			mark.address = used.address;

		}

		item.count = file.imports.count ( ) - item.first;

	}

}

void loader::ne_notes ( binary& file, const ne_info& info, const base::text& module, const base::text& description, int32_t entries, int32_t applied ) {

	base::writer line;

	line.add ( L"New Executable (NE) " ).add ( ( info.flags & 0x8000 ) ? L"library" : L"program" ).add ( L" for " ).add ( ne_target_name ( info.target ) ).add ( L", linker " ).number ( info.linker ).add ( L"." ).number ( info.revision );

	if ( info.windows )
		line.add ( L", expects Windows " ).number ( info.windows >> 8 ).add ( L"." ).number ( ( info.windows & 0xFF ) / 10 ).number ( ( info.windows & 0xFF ) % 10 );

	line.add ( L"." );
	real_note ( file, line );
	line.clear ( );
	line.add ( L"Module " ).add ( module.empty ( ) ? L"(unnamed)" : module.get ( ) );

	if ( !description.empty ( ) )
		line.add ( L": " ).add ( description.get ( ) );

	real_note ( file, line );
	line.clear ( );
	line.add ( L"Segments " ).number ( info.segment_count ).add ( L" laid out from paragraph " ).hex ( ne_first_paragraph, 4 ).add ( L"h with each selector set to its paragraph, entries " ).number ( entries ).add ( L", imported modules " ).number ( info.module_count ).add ( L", relocations applied " ).number ( applied ).add ( L"." );
	real_note ( file, line );
	line.clear ( );
	line.add ( L"Automatic data segment " ).number ( info.auto_data ).add ( L", heap " ).grouped ( info.heap ).add ( L" bytes, stack " ).grouped ( info.stack ).add ( L" bytes, entry " ).number ( info.cs ).add ( L":" ).hex ( info.ip, 4 ).add ( L", stack " ).number ( info.ss ).add ( L":" ).hex ( info.sp, 4 ).add ( L"." );
	real_note ( file, line );

}

bool loader::ne_parse ( binary& file ) {

	ne_info info;

	if ( !ne_read ( file, info ) )
		return false;

	real_start ( file, format::NE, 16 );
	real_own ( file );

	base::list < ne_segment > segments;
	base::list < ne_entry > entries;
	base::list < ne_import > imports;
	base::text module;
	base::text description;

	ne_read_segments ( file, info, segments );
	ne_read_entries ( file, info, entries );

	uint64_t header_end = base::min < uint64_t > ( file.size, 0x10000 );

	for ( const ne_segment& item : segments ) {

		if ( item.offset && item.offset < header_end )
			header_end = item.offset;

	}

	real_section ( file, L"header", -1, 0, header_end, 0, header_end, kind::HEADER );

	for ( int32_t i = 0; i < segments.count ( ); i++ ) {

		const ne_segment& item = segments [ static_cast < size_t > ( i ) ];
		kind type = !item.length ? kind::EMPTY : ( ( item.flags & 1 ) ? kind::DATA : kind::CODE );

		real_paragraph ( file, item.paragraph );
		real_section ( file, ( item.flags & 1 ) ? L"dseg" : L"cseg", i + 1, static_cast < uint64_t > ( item.paragraph ) * 16, base::max < uint64_t > ( item.length, item.alloc ), item.offset, item.length, type );

	}

	ne_read_names ( file, info.at + info.resident_table, info.at + info.module_table, entries, segments, module );

	if ( info.nonresident_table )
		ne_read_names ( file, info.nonresident_table, static_cast < uint64_t > ( info.nonresident_table ) + info.nonresident_size, entries, segments, description );

	uint32_t import_paragraph = ne_first_paragraph;

	if ( segments.count ( ) ) {

		const ne_segment& last = segments.back ( );

		import_paragraph = last.paragraph + ( ( base::max ( last.length, last.alloc ) + 15 ) >> 4 );

	}

	ne_relocate ( file, segments, entries, imports, import_paragraph, false );
	ne_imports ( file, info, imports, import_paragraph );

	if ( imports.count ( ) ) {

		real_paragraph ( file, import_paragraph );
		real_section ( file, L"imports", -1, static_cast < uint64_t > ( import_paragraph ) * 16, static_cast < uint64_t > ( imports.count ( ) ) * 4, 0, 0, kind::EMPTY );

	}

	int32_t applied = ne_relocate ( file, segments, entries, imports, import_paragraph, true );

	if ( info.cs && info.cs <= segments.count ( ) ) {

		file.entry = static_cast < uint64_t > ( segments [ static_cast < size_t > ( info.cs - 1 ) ].paragraph ) * 16 + info.ip;

		symbol& start = file.functions.emplace ( );

		start.name.set ( L"start" );
		start.address = file.entry;
		start.type = symbol_kind::ENTRY;

	}

	for ( const ne_entry& item : entries ) {

		if ( item.named || !item.segment || item.segment > segments.count ( ) || ( segments [ static_cast < size_t > ( item.segment - 1 ) ].flags & 1 ) )
			continue;

		symbol& code = file.functions.emplace ( );
		base::writer name;

		name.add ( L"Ordinal_" ).number ( item.ordinal );
		code.name.set ( name.text ( ) );
		code.address = static_cast < uint64_t > ( segments [ static_cast < size_t > ( item.segment - 1 ) ].paragraph ) * 16 + item.offset;
		code.type = symbol_kind::EXPORT;

	}

	ne_notes ( file, info, module, description, entries.count ( ), applied );

	return true;

}
