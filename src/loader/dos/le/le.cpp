#include "loader/dos/le/le.h"
#include "loader/dos/ne/ne.h"
#include "loader/dos/segments/segments.h"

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

bool loader::le_read ( const binary& file, le_info& out ) {

	out = le_info ( );

	if ( file.size < 0x40 || file.read16 ( 0 ) != 0x5A4D )
		return false;

	uint64_t at = file.read32 ( 0x3C );

	if ( at < 0x40 || at + 0xAC > file.size || file.data [ at ] != 'L' || ( file.data [ at + 1 ] != 'E' && file.data [ at + 1 ] != 'X' ) )
		return false;

	if ( file.data [ at + 2 ] || file.data [ at + 3 ] )
		return false;

	out.at = at;
	out.lx = file.data [ at + 1 ] == 'X';
	out.cpu = file.read16 ( at + 8 );
	out.system = file.read16 ( at + 10 );
	out.flags = file.read32 ( at + 16 );
	out.pages = file.read32 ( at + 20 );
	out.eip_object = file.read32 ( at + 24 );
	out.eip = file.read32 ( at + 28 );
	out.esp_object = file.read32 ( at + 32 );
	out.esp = file.read32 ( at + 36 );
	out.page_size = file.read32 ( at + 40 );
	out.page_shift = file.read32 ( at + 44 );
	out.object_table = file.read32 ( at + 64 );
	out.object_count = file.read32 ( at + 68 );
	out.page_table = file.read32 ( at + 72 );
	out.resident_table = file.read32 ( at + 88 );
	out.entry_table = file.read32 ( at + 92 );
	out.import_modules = file.read32 ( at + 112 );
	out.import_count = file.read32 ( at + 116 );
	out.data_pages = file.read32 ( at + 128 );
	out.nonresident_table = file.read32 ( at + 136 );
	out.nonresident_size = file.read32 ( at + 140 );

	if ( !out.page_size || out.page_size > 0x10000 || out.object_count > 4096 || at + out.object_table + static_cast < uint64_t > ( out.object_count ) * 24 > file.size )
		return false;

	return true;

}

bool loader::le_page ( const binary& file, const le_info& info, uint32_t page, uint64_t& offset, uint64_t& length ) {

	if ( !page || page > info.pages )
		return false;

	if ( info.lx ) {

		uint64_t at = info.at + info.page_table + static_cast < uint64_t > ( page - 1 ) * 8;

		if ( at + 8 > file.size )
			return false;

		uint16_t flags = file.read16 ( at + 6 );

		if ( flags == 2 || flags == 3 )
			return false;

		offset = static_cast < uint64_t > ( info.data_pages ) + ( static_cast < uint64_t > ( file.read32 ( at ) ) << ( info.page_shift & 31 ) );
		length = file.read16 ( at + 4 );

	} else {

		uint64_t at = info.at + info.page_table + static_cast < uint64_t > ( page - 1 ) * 4;

		if ( at + 4 > file.size )
			return false;

		uint32_t number = ( static_cast < uint32_t > ( file.data [ at ] ) << 16 ) | ( static_cast < uint32_t > ( file.data [ at + 1 ] ) << 8 ) | file.data [ at + 2 ];

		if ( !number || number > info.pages )
			number = page;

		offset = static_cast < uint64_t > ( info.data_pages ) + static_cast < uint64_t > ( number - 1 ) * info.page_size;
		length = number == info.pages && info.page_shift && info.page_shift <= info.page_size ? info.page_shift : info.page_size;

	}

	if ( offset >= file.size )
		return false;

	length = base::min ( length, file.size - offset );

	return true;

}

void loader::le_load_objects ( binary& file, const le_info& info, base::list < le_object >& objects ) {

	uint64_t original = file.size;
	uint64_t next = 0x10000;
	base::list < uint8_t > image;

	image.resize ( static_cast < size_t > ( original ) );

	for ( uint64_t i = 0; i < original; i++ )
		image [ static_cast < size_t > ( i ) ] = file.data [ i ];

	for ( uint32_t i = 0; i < info.object_count; i++ ) {

		uint64_t at = info.at + info.object_table + static_cast < uint64_t > ( i ) * 24;
		le_object& item = objects.emplace ( );

		item.size = file.read32 ( at );
		item.base = file.read32 ( at + 4 );
		item.flags = file.read32 ( at + 8 );
		item.first_page = file.read32 ( at + 12 );
		item.page_count = file.read32 ( at + 16 );
		item.address = item.base >= next ? item.base : next;
		item.offset = image.size ( );

		uint64_t span = base::min < uint64_t > ( base::max < uint64_t > ( item.size, static_cast < uint64_t > ( item.page_count ) * info.page_size ), 1ull << 26 );

		image.resize ( static_cast < size_t > ( image.size ( ) + span ) );

		for ( uint32_t p = 0; p < item.page_count; p++ ) {

			uint64_t offset = 0;
			uint64_t length = 0;
			uint64_t place = static_cast < uint64_t > ( p ) * info.page_size;

			if ( place >= span || !le_page ( file, info, item.first_page + p, offset, length ) )
				continue;

			length = base::min ( length, span - place );

			for ( uint64_t k = 0; k < length; k++ )
				image [ static_cast < size_t > ( item.offset + place + k ) ] = file.data [ offset + k ];

			item.raw = base::max ( item.raw, place + length );

		}

		item.raw = base::min < uint64_t > ( base::max < uint64_t > ( item.raw, item.size ), span );
		next = ( item.address + base::max < uint64_t > ( item.size, 1 ) + 0xFFFF ) & ~0xFFFFull;

	}

	file.owned = base::move ( image );
	file.data = file.owned.data ( );
	file.size = file.owned.size ( );

}

bool loader::le_entry ( const binary& file, const le_info& info, uint32_t ordinal, uint32_t& object, uint32_t& offset ) {

	uint64_t at = info.at + info.entry_table;
	uint32_t current = 1;

	while ( at + 2 <= file.size ) {

		uint8_t count = file.data [ at ];
		uint8_t type = file.data [ at + 1 ];

		if ( !count )
			return false;

		if ( !type ) {

			current += count;
			at += 2;

			continue;

		}

		uint32_t owner = file.read16 ( at + 2 );
		uint64_t stride = type == 1 ? 3 : ( type == 2 || type == 3 ? 5 : 7 );

		at += 4;

		for ( uint32_t k = 0; k < count; k++, current++, at += stride ) {

			if ( current != ordinal )
				continue;

			if ( type == 4 || at + stride > file.size )
				return false;

			object = owner;
			offset = type == 3 ? file.read32 ( at + 1 ) : file.read16 ( at + 1 );

			return true;

		}

	}

	return false;

}

void loader::le_read_names ( binary& file, const le_info& info, uint64_t at, uint64_t end, const base::list < le_object >& objects, base::text& first ) {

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

		uint32_t object = 0;
		uint32_t offset = 0;

		if ( !le_entry ( file, info, ordinal, object, offset ) || !object || object > static_cast < uint32_t > ( objects.count ( ) ) )
			continue;

		const le_object& owner = objects [ static_cast < size_t > ( object - 1 ) ];
		exported& made = file.exports.emplace ( );

		made.name = name;
		made.ordinal = ordinal;
		made.address = owner.address + offset;

		if ( owner.flags & 4 ) {

			symbol& code = file.functions.emplace ( );

			code.name = name;
			code.address = made.address;
			code.type = symbol_kind::EXPORT;

		}

	}

}

bool loader::le_parse ( binary& file ) {

	le_info info;

	if ( !le_read ( file, info ) )
		return false;

	base::list < le_object > objects;
	base::text title;
	base::text description;

	uint64_t header_end = base::min < uint64_t > ( file.size, 0x10000 );

	real_start ( file, info.lx ? format::LX : format::LE, 32 );
	le_load_objects ( file, info, objects );

	bool sixteen = info.eip_object && info.eip_object <= objects.count ( ) && !( objects [ static_cast < size_t > ( info.eip_object - 1 ) ].flags & 0x2000 );

	file.code_bits = static_cast < uint8_t > ( sixteen ? 16 : 32 );
	real_section ( file, L"header", -1, 0, header_end, 0, header_end, kind::HEADER );

	for ( int32_t i = 0; i < objects.count ( ); i++ ) {

		const le_object& item = objects [ static_cast < size_t > ( i ) ];
		kind type = !item.raw ? kind::EMPTY : ( ( item.flags & 4 ) ? kind::CODE : ( ( item.flags & 2 ) ? kind::DATA : kind::CONSTANT ) );
		section& made = real_section ( file, L"object", i + 1, item.address, base::max < uint64_t > ( item.size, item.raw ), item.offset, item.raw, type );

		made.write = ( item.flags & 2 ) != 0;
		made.execute = ( item.flags & 4 ) != 0;

		if ( sixteen )
			real_paragraph ( file, static_cast < uint32_t > ( item.address >> 4 ) );

	}

	le_read_names ( file, info, info.at + info.resident_table, info.at + info.entry_table, objects, title );

	if ( info.nonresident_table )
		le_read_names ( file, info, info.nonresident_table, static_cast < uint64_t > ( info.nonresident_table ) + info.nonresident_size, objects, description );

	uint64_t names = info.at + info.import_modules;

	for ( uint32_t m = 0; m < info.import_count && names < file.size; m++ ) {

		module& item = file.modules.emplace ( );
		int32_t length = real_pascal ( file, names, item.name );

		names += 1 + static_cast < uint64_t > ( length );

	}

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
	line.add ( L"Entry object " ).number ( info.eip_object ).add ( L" offset " ).hex ( info.eip ).add ( sixteen ? L"h in a 16-bit object" : L"h in a 32-bit object" ).add ( L". Objects are placed at their preferred bases or on the next 64 KB boundary; fixups are not applied." );
	real_note ( file, line );

	return true;

}
