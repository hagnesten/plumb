#include "loader/dos/fixups/fixups.h"
#include "loader/dos/segments/segments.h"
#include "base/sort/sort.h"

const wchar_t* loader::le_source_name ( uint8_t source ) {

	switch ( source & le_source_mask ) {

		case LE_SOURCE_BYTE:
			return L"byte";

		case LE_SOURCE_SELECTOR:
			return L"16-bit selector";

		case LE_SOURCE_FAR16:
			return L"16:16 pointer";

		case LE_SOURCE_OFFSET16:
			return L"16-bit offset";

		case LE_SOURCE_FAR32:
			return L"16:32 pointer";

		case LE_SOURCE_OFFSET32:
			return L"32-bit offset";

		case LE_SOURCE_RELATIVE32:
			return L"32-bit self-relative";

		default:
			return L"unknown";

	}

}

uint32_t loader::le_read_value ( const binary& file, uint64_t at, int32_t size ) {

	if ( size == 4 )
		return file.read32 ( at );

	if ( size == 2 )
		return file.read16 ( at );

	return file.byte ( at );

}

uint64_t loader::le_record ( const binary& file, uint64_t at, uint64_t end, uint32_t page, base::list < le_fixup >& out ) {

	if ( at + 2 > end )
		return 0;

	uint8_t source = file.data [ at ];
	uint8_t flags = file.data [ at + 1 ];
	bool list = ( source & le_source_list ) != 0;
	uint32_t count = 1;
	int32_t site = 0;

	at += 2;

	if ( list ) {

		if ( at + 1 > end )
			return 0;

		count = file.data [ at ];
		at += 1;

	} else {

		if ( at + 2 > end )
			return 0;

		site = static_cast < int16_t > ( file.read16 ( at ) );
		at += 2;

	}

	int32_t number_size = ( flags & le_flag_number16 ) ? 2 : 1;
	le_fixup made;

	made.page = page;
	made.source = source;
	made.flags = flags;

	if ( at + static_cast < uint64_t > ( number_size ) > end )
		return 0;

	made.object = static_cast < uint16_t > ( le_read_value ( file, at, number_size ) );
	at += static_cast < uint64_t > ( number_size );

	int32_t value_size = 0;

	switch ( flags & 3 ) {

		case LE_TARGET_INTERNAL:

			if ( ( source & le_source_mask ) != LE_SOURCE_SELECTOR )
				value_size = ( flags & le_flag_target32 ) ? 4 : 2;

			break;

		case LE_TARGET_ORDINAL:
			value_size = ( flags & le_flag_ordinal8 ) ? 1 : ( ( flags & le_flag_target32 ) ? 4 : 2 );
			break;

		case LE_TARGET_NAME:
			value_size = ( flags & le_flag_target32 ) ? 4 : 2;
			break;

		default:
			made.offset = made.object;
			made.object = 0;
			break;

	}

	if ( value_size ) {

		if ( at + static_cast < uint64_t > ( value_size ) > end )
			return 0;

		made.offset = le_read_value ( file, at, value_size );
		at += static_cast < uint64_t > ( value_size );

	}

	if ( flags & le_flag_additive ) {

		int32_t size = ( flags & le_flag_additive32 ) ? 4 : 2;

		if ( at + static_cast < uint64_t > ( size ) > end )
			return 0;

		made.additive = le_read_value ( file, at, size );
		at += static_cast < uint64_t > ( size );

	}

	if ( !list ) {

		made.site = site;
		out.push ( made );

		return at;

	}

	if ( at + static_cast < uint64_t > ( count ) * 2 > end )
		return 0;

	for ( uint32_t k = 0; k < count; k++ ) {

		made.site = static_cast < int16_t > ( file.read16 ( at ) );
		out.push ( made );
		at += 2;

	}

	return at;

}

bool loader::le_read_fixups ( const binary& file, const le_info& info, base::list < le_fixup >& out, le_fixup_counts& counts ) {

	if ( !info.fixup_pages || !info.fixup_records || !info.pages )
		return true;

	uint64_t table = info.at + info.fixup_pages;
	uint64_t records = info.at + info.fixup_records;

	if ( table + ( static_cast < uint64_t > ( info.pages ) + 1 ) * 4 > file.size )
		return false;

	bool clean = true;

	for ( uint32_t page = 1; page <= info.pages; page++ ) {

		uint64_t at = records + file.read32 ( table + static_cast < uint64_t > ( page - 1 ) * 4 );
		uint64_t end = records + file.read32 ( table + static_cast < uint64_t > ( page ) * 4 );

		if ( end > file.size || at > end ) {

			clean = false;

			continue;

		}

		while ( at < end ) {

			int32_t before = out.count ( );
			uint64_t next = le_record ( file, at, end, page, out );

			if ( !next ) {

				counts.bad++;
				clean = false;

				break;

			}

			counts.records++;
			counts.sites += static_cast < uint32_t > ( out.count ( ) - before );
			at = next;

		}

	}

	return clean;

}

int32_t loader::le_find_import ( const base::list < le_import >& imports, uint16_t module, uint32_t value, bool by_name ) {

	for ( int32_t i = 0; i < imports.count ( ); i++ ) {

		const le_import& item = imports [ static_cast < size_t > ( i ) ];

		if ( item.module == module && item.value == value && item.by_name == by_name )
			return i;

	}

	return -1;

}

void loader::le_want_import ( base::list < le_import >& imports, uint16_t module, uint32_t value, bool by_name ) {

	if ( !module || le_find_import ( imports, module, value, by_name ) >= 0 )
		return;

	le_import& item = imports.emplace ( );

	item.module = module;
	item.value = value;
	item.by_name = by_name;

}

void loader::le_collect_imports ( const base::list < le_fixup >& fixups, const base::list < le_entry_point >& entries, base::list < le_import >& imports ) {

	for ( const le_fixup& item : fixups ) {

		uint8_t type = item.flags & 3;

		if ( type == LE_TARGET_ORDINAL || type == LE_TARGET_NAME )
			le_want_import ( imports, item.object, item.offset, type == LE_TARGET_NAME );

		if ( type == LE_TARGET_ENTRY ) {

			const le_entry_point* entry = le_find_entry ( entries, item.offset );

			if ( entry && entry->type == 4 )
				le_want_import ( imports, entry->module, entry->value, !( entry->flags & 1 ) );

		}

	}

	base::sort ( imports.data ( ), imports.count ( ), [ ] ( const le_import& a, const le_import& b ) { return a.module < b.module || ( a.module == b.module && ( a.by_name < b.by_name || ( a.by_name == b.by_name && a.value < b.value ) ) ); } );

}

void loader::le_imports ( binary& file, const le_info& info, const base::list < base::text >& modules, base::list < le_import >& imports, uint64_t area ) {

	for ( int32_t m = 0; m < modules.count ( ); m++ ) {

		module& item = file.modules.emplace ( );

		item.name = modules [ static_cast < size_t > ( m ) ];
		item.first = file.imports.count ( );

		for ( int32_t i = 0; i < imports.count ( ); i++ ) {

			le_import& used = imports [ static_cast < size_t > ( i ) ];

			if ( used.module != m + 1 )
				continue;

			used.address = area + static_cast < uint64_t > ( i ) * 4;

			import& made = file.imports.emplace ( );
			base::writer label;

			made.owner = m;
			made.slot = used.address;
			made.by_ordinal = !used.by_name;
			made.ordinal = used.by_name ? 0 : used.value;

			if ( used.by_name )
				le_import_name ( file, info, used.value, made.name );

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

int32_t loader::le_page_object ( const base::list < le_object >& objects, uint32_t page ) {

	for ( int32_t i = 0; i < objects.count ( ); i++ ) {

		const le_object& item = objects [ static_cast < size_t > ( i ) ];

		if ( item.page_count && page >= item.first_page && page - item.first_page < item.page_count )
			return i;

	}

	return -1;

}

void loader::le_object_target ( const le_object& owner, uint32_t offset, bool alias, le_target& out ) {

	out.linear = owner.address + offset;

	if ( !le_sixteen ( owner ) && !alias ) {

		out.selector = 0;
		out.local = static_cast < uint32_t > ( out.linear );
		out.far_flat = true;

		return;

	}

	out.selector = static_cast < uint32_t > ( ( owner.address >> 4 ) & 0xFFFF );
	out.local = offset;
	out.far_flat = false;

}

bool loader::le_resolve ( const le_fixup& item, const base::list < le_object >& objects, const base::list < le_entry_point >& entries, const base::list < le_import >& imports, le_target& out ) {

	bool alias = ( item.source & le_source_alias ) != 0;
	uint16_t library = 0;
	uint32_t value = 0;
	bool by_name = false;

	switch ( item.flags & 3 ) {

		case LE_TARGET_INTERNAL:

			if ( !item.object || item.object > objects.count ( ) )
				return false;

			le_object_target ( objects [ static_cast < size_t > ( item.object - 1 ) ], item.offset, alias, out );

			return true;

		case LE_TARGET_ENTRY: {

			const le_entry_point* entry = le_find_entry ( entries, item.offset );

			if ( !entry || !entry->type )
				return false;

			if ( entry->type != 4 ) {

				if ( !entry->object || entry->object > objects.count ( ) )
					return false;

				le_object_target ( objects [ static_cast < size_t > ( entry->object - 1 ) ], entry->offset, alias, out );

				return true;

			}

			library = entry->module;
			value = entry->value;
			by_name = !( entry->flags & 1 );

			break;

		}

		default:
			library = item.object;
			value = item.offset;
			by_name = ( item.flags & 3 ) == LE_TARGET_NAME;
			break;

	}

	int32_t index = le_find_import ( imports, library, value, by_name );

	if ( index < 0 || !imports [ static_cast < size_t > ( index ) ].address )
		return false;

	out.linear = imports [ static_cast < size_t > ( index ) ].address;
	out.selector = static_cast < uint32_t > ( ( ( out.linear & ~0xFFFFull ) >> 4 ) & 0xFFFF );
	out.local = static_cast < uint32_t > ( out.linear & 0xFFFF );
	out.far_flat = false;

	return true;

}

void loader::le_store ( binary& file, uint64_t at, uint64_t limit, int32_t size, uint32_t value ) {

	uint8_t* image = file.owned.data ( );

	for ( int32_t i = 0; i < size; i++ ) {

		if ( at + static_cast < uint64_t > ( i ) < limit )
			image [ at + static_cast < uint64_t > ( i ) ] = static_cast < uint8_t > ( value >> ( i * 8 ) );

	}

}

bool loader::le_patch ( binary& file, const le_object& owner, uint64_t at, uint8_t source, const le_target& target, uint32_t additive, bool add ) {

	uint64_t limit = owner.offset + owner.span;
	uint32_t extra = add ? additive : 0;
	uint32_t local = target.local + extra;
	uint32_t flat = static_cast < uint32_t > ( target.linear ) + extra;

	if ( at < owner.offset || at >= limit || limit > file.owned.size ( ) )
		return false;

	switch ( source & le_source_mask ) {

		case LE_SOURCE_BYTE:
			le_store ( file, at, limit, 1, local );
			return true;

		case LE_SOURCE_SELECTOR:
			le_store ( file, at, limit, 2, target.selector );
			return true;

		case LE_SOURCE_FAR16:
			le_store ( file, at, limit, 2, local );
			le_store ( file, at + 2, limit, 2, target.selector );
			return true;

		case LE_SOURCE_OFFSET16:
			le_store ( file, at, limit, 2, local );
			return true;

		case LE_SOURCE_FAR32:
			le_store ( file, at, limit, 4, local );
			le_store ( file, at + 4, limit, 2, target.selector );
			return true;

		case LE_SOURCE_OFFSET32:
			le_store ( file, at, limit, 4, flat );
			return true;

		case LE_SOURCE_RELATIVE32:
			le_store ( file, at, limit, 4, flat - static_cast < uint32_t > ( owner.address + ( at - owner.offset ) + 4 ) );
			return true;

		default:
			return false;

	}

}

void loader::le_chain ( binary& file, const le_object& owner, uint64_t page_at, uint32_t first, const le_object& target, le_fixup_counts& counts ) {

	uint64_t limit = owner.offset + owner.span;
	uint32_t at = first;

	for ( int32_t guard = 0; guard < 0x1000 && at != 0xFFF; guard++ ) {

		uint64_t place = page_at + at;

		if ( place + 4 > limit )
			break;

		uint32_t value = file.read32 ( place );

		le_store ( file, place, limit, 4, static_cast < uint32_t > ( target.address + ( value & 0xFFFFF ) ) );
		counts.chained++;
		counts.applied++;
		at = value >> 20;

	}

}

void loader::le_apply ( binary& file, const le_info& info, const base::list < le_object >& objects, const base::list < le_entry_point >& entries, const base::list < le_import >& imports, const base::list < le_fixup >& fixups, le_fixup_counts& counts ) {

	for ( const le_fixup& item : fixups ) {

		int32_t index = le_page_object ( objects, item.page );

		if ( index < 0 ) {

			counts.unresolved++;

			continue;

		}

		const le_object& owner = objects [ static_cast < size_t > ( index ) ];
		uint64_t page_at = owner.offset + static_cast < uint64_t > ( item.page - owner.first_page ) * info.page_size;
		int64_t place = static_cast < int64_t > ( page_at ) + item.site;
		uint8_t type = item.flags & 3;

		if ( ( item.flags & le_flag_chain ) && type == LE_TARGET_INTERNAL && ( item.source & le_source_mask ) == LE_SOURCE_OFFSET32 ) {

			if ( !item.object || item.object > objects.count ( ) || item.site < 0 ) {

				counts.unresolved++;

				continue;

			}

			le_chain ( file, owner, page_at, static_cast < uint32_t > ( item.site ), objects [ static_cast < size_t > ( item.object - 1 ) ], counts );
			counts.internal++;

			continue;

		}

		le_target target;

		if ( place < 0 || !le_resolve ( item, objects, entries, imports, target ) || !le_patch ( file, owner, static_cast < uint64_t > ( place ), item.source, target, item.additive, ( item.flags & le_flag_additive ) != 0 ) ) {

			counts.unresolved++;

			continue;

		}

		counts.applied++;

		if ( type == LE_TARGET_INTERNAL )
			counts.internal++;
		else if ( type == LE_TARGET_ORDINAL )
			counts.ordinals++;
		else if ( type == LE_TARGET_NAME )
			counts.names++;
		else
			counts.entries++;

	}

}
