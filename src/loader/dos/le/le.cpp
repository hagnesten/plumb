#include "loader/dos/le/le.h"
#include "loader/dos/ne/ne.h"
#include "loader/dos/segments/segments.h"
#include "loader/dos/exepack/exepack.h"
#include "loader/dos/fixups/fixups.h"

const wchar_t* loader::le_cpu_name ( uint16_t cpu ) {

	switch ( cpu ) {

		case 1:
			return L"80286";

		case 2:
			return L"80386";

		case 3:
			return L"80486";

		case 4:
			return L"Pentium";

		default:
			return L"an unknown processor";

	}

}

const wchar_t* loader::le_page_name ( uint8_t type ) {

	switch ( type ) {

		case LE_PAGE_LEGAL:
			return L"legal";

		case LE_PAGE_ITERATED:
			return L"iterated";

		case LE_PAGE_INVALID:
			return L"invalid";

		case LE_PAGE_ZERO:
			return L"zero-filled";

		case LE_PAGE_RANGE:
			return L"range";

		case LE_PAGE_COMPRESSED:
			return L"compressed";

		default:
			return L"unknown";

	}

}

const wchar_t* loader::le_entry_name ( uint8_t type ) {

	switch ( type ) {

		case 0:
			return L"unused";

		case 1:
			return L"16-bit";

		case 2:
			return L"286 call gate";

		case 3:
			return L"32-bit";

		case 4:
			return L"forwarder";

		default:
			return L"unknown";

	}

}

bool loader::le_read ( const binary& file, le_info& out ) {

	out = le_info ( );

	if ( file.size < 0xB0 )
		return false;

	bool bare = file.data [ 0 ] == 'L' && ( file.data [ 1 ] == 'X' || file.data [ 1 ] == 'E' ) && !file.data [ 2 ] && !file.data [ 3 ];

	if ( !bare && file.read16 ( 0 ) != 0x5A4D )
		return false;

	uint64_t at = bare ? 0 : file.read32 ( 0x3C );

	if ( ( !bare && at < 0x40 ) || at + 0xAC > file.size || ( file.data [ at + 1 ] == 'X' && at + 0xB0 > file.size ) || file.data [ at ] != 'L' || ( file.data [ at + 1 ] != 'E' && file.data [ at + 1 ] != 'X' ) )
		return false;

	if ( file.data [ at + 2 ] || file.data [ at + 3 ] )
		return false;

	out.at = at;
	out.lx = file.data [ at + 1 ] == 'X';
	out.byte_order = file.data [ at + 2 ];
	out.word_order = file.data [ at + 3 ];
	out.level = file.read32 ( at + 4 );
	out.cpu = file.read16 ( at + 8 );
	out.system = file.read16 ( at + 10 );
	out.version = file.read32 ( at + 12 );
	out.flags = file.read32 ( at + 16 );
	out.pages = file.read32 ( at + 20 );
	out.eip_object = file.read32 ( at + 24 );
	out.eip = file.read32 ( at + 28 );
	out.esp_object = file.read32 ( at + 32 );
	out.esp = file.read32 ( at + 36 );
	out.page_size = file.read32 ( at + 40 );
	out.page_shift = file.read32 ( at + 44 );
	out.fixup_size = file.read32 ( at + 48 );
	out.fixup_checksum = file.read32 ( at + 52 );
	out.loader_size = file.read32 ( at + 56 );
	out.loader_checksum = file.read32 ( at + 60 );
	out.object_table = file.read32 ( at + 64 );
	out.object_count = file.read32 ( at + 68 );
	out.page_table = file.read32 ( at + 72 );
	out.iter_pages = file.read32 ( at + 76 );
	out.resource_table = file.read32 ( at + 80 );
	out.resource_count = file.read32 ( at + 84 );
	out.resident_table = file.read32 ( at + 88 );
	out.entry_table = file.read32 ( at + 92 );
	out.directives = file.read32 ( at + 96 );
	out.directive_count = file.read32 ( at + 100 );
	out.fixup_pages = file.read32 ( at + 104 );
	out.fixup_records = file.read32 ( at + 108 );
	out.import_modules = file.read32 ( at + 112 );
	out.import_count = file.read32 ( at + 116 );
	out.import_procs = file.read32 ( at + 120 );
	out.page_checksums = file.read32 ( at + 124 );
	out.data_pages = file.read32 ( at + 128 );
	out.preload = file.read32 ( at + 132 );
	out.nonresident_table = file.read32 ( at + 136 );
	out.nonresident_size = file.read32 ( at + 140 );
	out.nonresident_checksum = file.read32 ( at + 144 );
	out.auto_data = file.read32 ( at + 148 );
	out.debug_info = file.read32 ( at + 152 );
	out.debug_length = file.read32 ( at + 156 );
	out.instance_preload = file.read32 ( at + 160 );
	out.instance_demand = file.read32 ( at + 164 );
	out.heap = file.read32 ( at + 168 );
	out.stack = out.lx ? file.read32 ( at + 172 ) : 0;

	if ( !out.page_size || out.page_size > 0x10000 || out.object_count > 4096 || out.pages > 0x100000 || at + out.object_table + static_cast < uint64_t > ( out.object_count ) * 24 > file.size )
		return false;

	return true;

}

bool loader::le_page ( const binary& file, const le_info& info, uint32_t page, uint64_t& offset, uint64_t& length, uint8_t& type ) {

	if ( !page || page > info.pages )
		return false;

	if ( info.lx ) {

		uint64_t at = info.at + info.page_table + static_cast < uint64_t > ( page - 1 ) * 8;

		if ( at + 8 > file.size )
			return false;

		uint16_t flags = file.read16 ( at + 6 );

		type = flags <= LE_PAGE_COMPRESSED ? static_cast < uint8_t > ( flags ) : LE_PAGE_INVALID;
		offset = static_cast < uint64_t > ( info.data_pages ) + ( static_cast < uint64_t > ( file.read32 ( at ) ) << ( info.page_shift & 31 ) );
		length = file.read16 ( at + 4 );

		if ( type == LE_PAGE_ZERO || type == LE_PAGE_INVALID )
			return true;

	} else {

		uint64_t at = info.at + info.page_table + static_cast < uint64_t > ( page - 1 ) * 4;

		if ( at + 4 > file.size )
			return false;

		uint32_t number = ( static_cast < uint32_t > ( file.data [ at ] ) << 16 ) | ( static_cast < uint32_t > ( file.data [ at + 1 ] ) << 8 ) | file.data [ at + 2 ];
		uint8_t flags = file.data [ at + 3 ];

		type = flags <= LE_PAGE_ZERO ? flags : LE_PAGE_INVALID;

		if ( !number || number > info.pages )
			number = page;

		offset = static_cast < uint64_t > ( info.data_pages ) + static_cast < uint64_t > ( number - 1 ) * info.page_size;
		length = number == info.pages && info.page_shift && info.page_shift <= info.page_size ? info.page_shift : info.page_size;

		if ( type == LE_PAGE_ZERO || type == LE_PAGE_INVALID )
			return true;

	}

	if ( offset >= file.size )
		return false;

	length = base::min ( length, file.size - offset );

	return true;

}

bool loader::le_load_page ( const binary& file, const le_info& info, uint32_t page, uint8_t* out, uint32_t room, le_page_counts& counts ) {

	uint64_t offset = 0;
	uint64_t length = 0;
	uint8_t type = LE_PAGE_LEGAL;
	bool good = le_page ( file, info, page, offset, length, type );

	for ( uint32_t i = 0; i < room; i++ )
		out [ i ] = 0;

	if ( !good ) {

		counts.failed++;

		return false;

	}

	switch ( type ) {

		case LE_PAGE_LEGAL:
		case LE_PAGE_RANGE: {

			uint64_t count = base::min < uint64_t > ( length, room );

			for ( uint64_t k = 0; k < count; k++ )
				out [ k ] = file.data [ offset + k ];

			if ( type == LE_PAGE_LEGAL )
				counts.legal++;
			else
				counts.range++;

			return true;

		}

		case LE_PAGE_ITERATED:

			if ( !exepack_iterated ( file.data + offset, static_cast < uint32_t > ( length ), out, room ) ) {

				for ( uint32_t i = 0; i < room; i++ )
					out [ i ] = 0;

				counts.failed++;

				return false;

			}

			counts.iterated++;

			return true;

		case LE_PAGE_COMPRESSED:

			if ( !exepack_compressed ( file.data + offset, static_cast < uint32_t > ( length ), out, room ) ) {

				for ( uint32_t i = 0; i < room; i++ )
					out [ i ] = 0;

				counts.failed++;

				return false;

			}

			counts.compressed++;

			return true;

		case LE_PAGE_ZERO:
			counts.zero++;
			return true;

		default:
			counts.invalid++;
			return true;

	}

}

void loader::le_read_objects ( const binary& file, const le_info& info, base::list < le_object >& objects ) {

	uint64_t next = 0x10000;

	objects.clear ( );

	for ( uint32_t i = 0; i < info.object_count; i++ ) {

		uint64_t at = info.at + info.object_table + static_cast < uint64_t > ( i ) * 24;
		le_object& item = objects.emplace ( );

		item.size = file.read32 ( at );
		item.base = file.read32 ( at + 4 );
		item.flags = file.read32 ( at + 8 );
		item.first_page = file.read32 ( at + 12 );
		item.page_count = file.read32 ( at + 16 );
		item.address = item.base >= next ? item.base : next;
		item.span = base::min < uint64_t > ( base::max < uint64_t > ( item.size, static_cast < uint64_t > ( item.page_count ) * info.page_size ), 1ull << 26 );
		next = ( item.address + base::max < uint64_t > ( item.size, 1 ) + 0xFFFF ) & ~0xFFFFull;

	}

}

void loader::le_load_objects ( binary& file, const le_info& info, base::list < le_object >& objects, le_page_counts& counts ) {

	uint64_t original = file.size;
	base::list < uint8_t > image;

	le_read_objects ( file, info, objects );
	image.resize ( static_cast < size_t > ( original ) );

	for ( uint64_t i = 0; i < original; i++ )
		image [ static_cast < size_t > ( i ) ] = file.data [ i ];

	for ( le_object& item : objects ) {

		item.offset = image.size ( );
		image.resize ( static_cast < size_t > ( image.size ( ) + item.span ) );

		for ( uint32_t p = 0; p < item.page_count; p++ ) {

			uint64_t place = static_cast < uint64_t > ( p ) * info.page_size;

			if ( place >= item.span )
				break;

			uint32_t room = static_cast < uint32_t > ( base::min < uint64_t > ( info.page_size, item.span - place ) );

			le_load_page ( file, info, item.first_page + p, image.data ( ) + item.offset + place, room, counts );
			item.raw = place + room;

		}

		item.raw = base::min < uint64_t > ( base::max < uint64_t > ( item.raw, item.size ), item.span );

	}

	file.owned = base::move ( image );
	file.data = file.owned.data ( );
	file.size = file.owned.size ( );

}

void loader::le_read_entries ( const binary& file, const le_info& info, base::list < le_entry_point >& out ) {

	uint64_t at = info.at + info.entry_table;
	uint32_t ordinal = 1;

	out.clear ( );

	if ( !info.entry_table )
		return;

	while ( at + 2 <= file.size ) {

		uint8_t count = file.data [ at ];
		uint8_t type = static_cast < uint8_t > ( file.data [ at + 1 ] & 0x7F );

		if ( !count )
			return;

		if ( !type ) {

			ordinal += count;
			at += 2;

			continue;

		}

		if ( type > 4 || at + 4 > file.size )
			return;

		uint16_t object = file.read16 ( at + 2 );
		uint64_t stride = type == 1 ? 3 : ( type == 4 ? 7 : 5 );

		at += 4;

		for ( uint32_t k = 0; k < count; k++, ordinal++, at += stride ) {

			if ( at + stride > file.size )
				return;

			le_entry_point& item = out.emplace ( );

			item.ordinal = ordinal;
			item.type = type;
			item.flags = file.data [ at ];

			switch ( type ) {

				case 1:
					item.object = object;
					item.offset = file.read16 ( at + 1 );
					break;

				case 2:
					item.object = object;
					item.offset = file.read16 ( at + 1 );
					item.gate = file.read16 ( at + 3 );
					break;

				case 3:
					item.object = object;
					item.offset = file.read32 ( at + 1 );
					break;

				default:
					item.module = file.read16 ( at + 1 );
					item.value = file.read32 ( at + 3 );
					break;

			}

		}

	}

}

loader::le_entry_point* loader::le_find_entry ( base::list < le_entry_point >& entries, uint32_t ordinal ) {

	int32_t low = 0;
	int32_t high = entries.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		le_entry_point& item = entries [ static_cast < size_t > ( middle ) ];

		if ( item.ordinal == ordinal )
			return &item;

		if ( item.ordinal < ordinal )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

const loader::le_entry_point* loader::le_find_entry ( const base::list < le_entry_point >& entries, uint32_t ordinal ) {

	return le_find_entry ( const_cast < base::list < le_entry_point >& > ( entries ), ordinal );

}

void loader::le_read_names ( const binary& file, uint64_t at, uint64_t end, base::list < le_entry_point >& entries, base::text& first ) {

	bool lead = true;

	end = base::min ( end, file.size );

	while ( at < end ) {

		base::text name;
		int32_t length = real_pascal ( file, at, name );

		if ( !length || at + 3 + static_cast < uint64_t > ( length ) > end )
			break;

		uint16_t ordinal = file.read16 ( at + 1 + static_cast < uint64_t > ( length ) );

		at += 3 + static_cast < uint64_t > ( length );

		if ( lead ) {

			first = name;
			lead = false;

			continue;

		}

		le_entry_point* item = le_find_entry ( entries, ordinal );

		if ( !item || item->named )
			continue;

		item->name = name;
		item->named = true;

	}

}

void loader::le_read_modules ( const binary& file, const le_info& info, base::list < base::text >& out ) {

	uint64_t names = info.at + info.import_modules;

	out.clear ( );

	if ( !info.import_modules )
		return;

	for ( uint32_t m = 0; m < info.import_count && names < file.size; m++ ) {

		base::text& item = out.emplace ( );
		int32_t length = real_pascal ( file, names, item );

		names += 1 + static_cast < uint64_t > ( length );

	}

}

bool loader::le_import_name ( const binary& file, const le_info& info, uint32_t offset, base::text& out ) {

	if ( !info.import_procs )
		return false;

	return real_pascal ( file, info.at + info.import_procs + offset, out ) > 0;

}

void loader::le_exports ( binary& file, const le_info& info, const base::list < le_entry_point >& entries, const base::list < le_object >& objects, const base::list < base::text >& modules ) {

	for ( const le_entry_point& item : entries ) {

		exported& made = file.exports.emplace ( );
		base::writer name;

		if ( item.named )
			made.name = item.name;
		else {

			name.add ( L"Ordinal_" ).number ( item.ordinal );
			made.name.set ( name.text ( ) );

		}

		made.ordinal = item.ordinal;

		if ( item.type == 4 ) {

			base::writer forward;
			base::text target;

			forward.add ( item.module && item.module <= modules.count ( ) ? modules [ static_cast < size_t > ( item.module - 1 ) ].get ( ) : L"?" ).add ( L"." );

			if ( item.flags & 1 )
				forward.add ( L"#" ).number ( item.value );
			else if ( le_import_name ( file, info, item.value, target ) )
				forward.add ( target.get ( ) );
			else
				forward.add ( L"?" );

			made.forward.set ( forward.text ( ) );

			continue;

		}

		if ( !item.object || item.object > objects.count ( ) )
			continue;

		const le_object& owner = objects [ static_cast < size_t > ( item.object - 1 ) ];

		made.address = owner.address + item.offset;

		if ( owner.flags & le_object_executable ) {

			symbol& code = file.functions.emplace ( );

			code.name = made.name;
			code.address = made.address;
			code.type = symbol_kind::EXPORT;

		}

	}

}

bool loader::le_sixteen ( const le_object& item ) {

	return !( item.flags & le_object_big );

}

bool loader::le_parse ( binary& file ) {

	le_info info;

	if ( !le_read ( file, info ) )
		return false;

	base::list < le_object > objects;
	base::list < le_entry_point > entries;
	base::list < base::text > modules;
	base::list < le_fixup > fixups;
	base::list < le_import > imports;
	le_page_counts pages;
	le_fixup_counts counts;
	base::text title;
	base::text description;

	uint64_t header_end = base::min < uint64_t > ( file.size, 0x10000 );

	real_start ( file, info.lx ? format::LX : format::LE, 32 );
	le_load_objects ( file, info, objects, pages );

	bool sixteen = info.eip_object && info.eip_object <= objects.count ( ) && le_sixteen ( objects [ static_cast < size_t > ( info.eip_object - 1 ) ] );
	uint64_t area = 0x10000;

	file.code_bits = static_cast < uint8_t > ( sixteen ? 16 : 32 );
	real_section ( file, L"header", -1, 0, header_end, 0, header_end, kind::HEADER );

	for ( int32_t i = 0; i < objects.count ( ); i++ ) {

		const le_object& item = objects [ static_cast < size_t > ( i ) ];
		kind type = !item.raw ? kind::EMPTY : ( ( item.flags & le_object_executable ) ? kind::CODE : ( ( item.flags & le_object_writable ) ? kind::DATA : kind::CONSTANT ) );
		section& made = real_section ( file, L"object", i + 1, item.address, base::max < uint64_t > ( item.size, item.raw ), item.offset, item.raw, type );

		made.write = ( item.flags & le_object_writable ) != 0;
		made.execute = ( item.flags & le_object_executable ) != 0;
		made.flags = item.flags | le_section_object;
		area =base::max < uint64_t > ( area, ( item.address + base::max < uint64_t > ( base::max < uint64_t > ( item.size, item.span ), 1 ) + 0xFFFF ) & ~0xFFFFull );

		if ( sixteen )
			real_paragraph ( file, static_cast < uint32_t > ( item.address >> 4 ) );

	}

	le_read_entries ( file, info, entries );

	uint64_t resident_end = info.entry_table > info.resident_table ? info.at + info.entry_table : file.size;

	if ( info.resident_table )
		le_read_names ( file, info.at + info.resident_table, resident_end, entries, title );

	if ( info.nonresident_table )
		le_read_names ( file, info.nonresident_table, static_cast < uint64_t > ( info.nonresident_table ) + info.nonresident_size, entries, description );

	le_read_modules ( file, info, modules );
	le_read_fixups ( file, info, fixups, counts );
	le_collect_imports ( fixups, entries, imports );
	le_imports ( file, info, modules, imports, area );

	if ( imports.count ( ) ) {

		if ( sixteen )
			real_paragraph ( file, static_cast < uint32_t > ( area >> 4 ) );

		real_section ( file, L"imports", -1, area, static_cast < uint64_t > ( imports.count ( ) ) * 4, 0, 0, kind::EMPTY );

	}

	le_apply ( file, info, objects, entries, imports, fixups, counts );
	le_exports ( file, info, entries, objects, modules );

	if ( info.eip_object && info.eip_object <= objects.count ( ) ) {

		file.entry = objects [ static_cast < size_t > ( info.eip_object - 1 ) ].address + info.eip;

		symbol& start = file.functions.emplace ( );

		start.name.set ( L"start" );
		start.address = file.entry;
		start.type = symbol_kind::ENTRY;

	}

	base::writer line;

	line.add ( info.lx ? L"Linear Executable (LX) for " : L"Linear Executable (LE) for " ).add ( ne_target_name ( static_cast < uint8_t > ( info.system ) ) ).add ( L", built for the " ).add ( le_cpu_name ( info.cpu ) ).add ( L", " ).number ( info.object_count ).add ( L" objects in " ).number ( info.pages ).add ( L" pages of " ).number ( info.page_size ).add ( L" bytes." );
	real_note ( file, line );
	line.clear ( );
	line.add ( L"Module " ).add ( title.empty ( ) ? L"(unnamed)" : title.get ( ) );

	if ( !description.empty ( ) )
		line.add ( L": " ).add ( description.get ( ) );

	real_note ( file, line );
	line.clear ( );
	line.add ( L"Entry object " ).number ( info.eip_object ).add ( L" offset " ).hex ( info.eip ).add ( sixteen ? L"h in a 16-bit object" : L"h in a 32-bit object" ).add ( L". Objects are placed at their preferred bases or on the next 64 KB boundary." );
	real_note ( file, line );
	line.clear ( );
	line.add ( L"Pages: " ).number ( pages.legal ).add ( L" legal, " ).number ( pages.iterated ).add ( L" iterated, " ).number ( pages.compressed ).add ( L" compressed, " ).number ( pages.zero ).add ( L" zero-filled, " ).number ( pages.invalid ).add ( L" invalid, " ).number ( pages.range ).add ( L" range, " ).number ( pages.failed ).add ( L" unreadable." );
	real_note ( file, line );
	line.clear ( );
	line.add ( L"Fixups: " ).number ( counts.records ).add ( L" records, " ).number ( counts.sites ).add ( L" sites, " ).number ( counts.applied ).add ( L" applied (" ).number ( counts.internal ).add ( L" internal, " ).number ( counts.ordinals ).add ( L" by ordinal, " ).number ( counts.names ).add ( L" by name, " ).number ( counts.entries ).add ( L" through entries, " ).number ( counts.chained ).add ( L" chained), " ).number ( counts.unresolved ).add ( L" unresolved, " ).number ( counts.bad ).add ( L" malformed; entries " ).number ( entries.count ( ) ).add ( L", imported modules " ).number ( modules.count ( ) ).add ( L", imports " ).number ( imports.count ( ) ).add ( L"." );
	real_note ( file, line );

	return true;

}
