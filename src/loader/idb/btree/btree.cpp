#include "loader/idb/btree/btree.h"
#include "loader/idb/packed/packed.h"
#include "base/sort/sort.h"

const char loader::idb::tree_signature [ 10 ] = "B-tree v2";

const char loader::idb::early_signature [ 26 ] = "B-tree v 1.5 (C) Pol 1990";

const char loader::idb::middle_signature [ 26 ] = "B-tree v 1.6 (C) Pol 1990";

bool loader::idb::read_tree ( const uint8_t* data, uint64_t size, tree& out, base::writer& problem ) {

	out = tree ( );

	if ( !data || size < 64 ) {

		problem.add ( L"The ID0 section is too small to hold a B-tree." );

		return false;

	}

	bool signed_v2 = memcmp ( data + 19, tree_signature, 9 ) == 0;
	bool signed_15 = memcmp ( data + 13, early_signature, 12 ) == 0;
	bool signed_16 = memcmp ( data + 13, middle_signature, 12 ) == 0;

	if ( !signed_v2 && !signed_15 && !signed_16 ) {

		bool old = false;

		for ( uint32_t i = 0; i + 8 < 64 && !old; i++ )
			old = memcmp ( data + i, "B-tree v", 8 ) == 0;

		problem.add ( old ? L"The ID0 B-tree has a version signature Plumb doesn't know (it reads v1.5, v1.6 and v2)." : L"The ID0 section has no B-tree signature." );

		return false;

	}

	if ( signed_v2 ) {

		out.format = 20;
		out.page_size = static_cast < uint32_t > ( little ( data + 4, 2 ) );
		out.root = static_cast < uint32_t > ( little ( data + 6, 4 ) );
		out.declared = static_cast < uint32_t > ( little ( data + 10, 4 ) );
		out.pages = static_cast < uint32_t > ( little ( data + 14, 4 ) );

	} else {

		out.format = signed_15 ? 15 : 16;
		out.page_size = static_cast < uint32_t > ( little ( data + 2, 2 ) );
		out.root = static_cast < uint32_t > ( little ( data + 4, 2 ) );
		out.declared = static_cast < uint32_t > ( little ( data + 6, 4 ) );
		out.pages = static_cast < uint32_t > ( little ( data + 10, 2 ) );

	}

	if ( out.page_size < 64 || out.page_size > 0x10000 || size % out.page_size ) {

		problem.add ( L"The ID0 B-tree has an unusable page size (" ).number ( out.page_size ).add ( L")." );

		return false;

	}

	uint64_t total = size / out.page_size;

	if ( !out.root || out.root >= total ) {

		problem.add ( L"The ID0 B-tree root page is out of range." );

		return false;

	}

	base::list < uint8_t > seen;

	seen.resize ( static_cast < size_t > ( total ) );

	for ( uint64_t i = 0; i < total; i++ )
		seen [ static_cast < size_t > ( i ) ] = 0;

	out.bytes.reserve ( static_cast < size_t > ( size + size / 2 ) );
	out.records.reserve ( static_cast < size_t > ( out.declared < size / 8 ? out.declared : size / 8 ) + 16 );

	if ( !read_tree_page ( data, size, out, seen, out.root, 0, problem ) )
		return false;

	for ( int32_t i = 1; i < out.records.count ( ) && out.sorted; i++ )
		out.sorted = compare_keys ( record_key ( out, i - 1 ), out.records [ static_cast < size_t > ( i - 1 ) ].key_size, record_key ( out, i ), out.records [ static_cast < size_t > ( i ) ].key_size ) < 0;

	if ( !out.sorted ) {

		const tree& view = out;

		base::sort ( out.records.data ( ), out.records.count ( ), [ & view ] ( const record& a, const record& b ) {

			return compare_keys ( view.bytes.data ( ) + a.key, a.key_size, view.bytes.data ( ) + b.key, b.key_size ) < 0;

		} );

	}

	return true;

}

bool loader::idb::add_record ( tree& out, const uint8_t* page, uint32_t page_size, uint32_t offset, int32_t prefix_record, uint32_t indent ) {

	if ( offset + 2 > page_size )
		return false;

	uint32_t key_size = static_cast < uint32_t > ( little ( page + offset, 2 ) );

	if ( offset + 2 + key_size + 2 > page_size )
		return false;

	uint32_t value_size = static_cast < uint32_t > ( little ( page + offset + 2 + key_size, 2 ) );

	if ( offset + 4 + key_size + value_size > page_size || indent + key_size > 0xFFFF )
		return false;

	if ( indent && ( prefix_record < 0 || out.records [ static_cast < size_t > ( prefix_record ) ].key_size < indent ) )
		return false;

	record item;

	item.key = static_cast < uint32_t > ( out.bytes.size ( ) );
	item.key_size = static_cast < uint16_t > ( indent + key_size );

	if ( indent ) {

		uint32_t from = out.records [ static_cast < size_t > ( prefix_record ) ].key;

		for ( uint32_t i = 0; i < indent; i++ ) {

			uint8_t value = out.bytes [ static_cast < size_t > ( from + i ) ];

			out.bytes.push ( value );

		}

	}

	for ( uint32_t i = 0; i < key_size; i++ )
		out.bytes.push ( page [ offset + 2 + i ] );

	item.value = static_cast < uint32_t > ( out.bytes.size ( ) );
	item.value_size = static_cast < uint16_t > ( value_size );

	for ( uint32_t i = 0; i < value_size; i++ )
		out.bytes.push ( page [ offset + 4 + key_size + i ] );

	out.records.push ( item );

	return true;

}

bool loader::idb::read_tree_page ( const uint8_t* data, uint64_t size, tree& out, base::list < uint8_t >& seen, uint32_t page, int32_t depth, base::writer& problem ) {

	if ( depth > 32 || page >= seen.size ( ) || seen [ page ] ) {

		problem.add ( L"The ID0 B-tree links a page twice or nests too deep (page " ).number ( page ).add ( L")." );

		return false;

	}

	seen [ page ] = 1;
	out.visited++;

	const uint8_t* at = data + static_cast < uint64_t > ( page ) * out.page_size;
	bool narrow = out.format == 15;
	uint32_t top = narrow ? 4u : 6u;
	uint32_t step = narrow ? 4u : 6u;
	uint32_t first = static_cast < uint32_t > ( little ( at, narrow ? 2 : 4 ) );
	uint32_t count = static_cast < uint32_t > ( little ( at + ( narrow ? 2 : 4 ), 2 ) );

	if ( top + count * step > out.page_size ) {

		problem.add ( L"ID0 page " ).number ( page ).add ( L" claims more entries than fit in it." );

		return false;

	}

	if ( !first ) {

		int32_t previous = -1;

		for ( uint32_t i = 0; i < count; i++ ) {

			const uint8_t* entry = at + top + i * step;
			uint32_t indent = static_cast < uint32_t > ( narrow ? entry [ 0 ] : little ( entry, 2 ) );
			uint32_t offset = static_cast < uint32_t > ( little ( entry + step - 2, 2 ) );

			if ( !add_record ( out, at, out.page_size, offset, previous, indent ) ) {

				problem.add ( L"ID0 leaf page " ).number ( page ).add ( L" has a broken record " ).number ( i ).add ( L"." );

				return false;

			}

			previous = out.records.count ( ) - 1;

		}

		return true;

	}

	if ( !read_tree_page ( data, size, out, seen, first, depth + 1, problem ) )
		return false;

	for ( uint32_t i = 0; i < count; i++ ) {

		const uint8_t* entry = at + top + i * step;
		uint32_t child = static_cast < uint32_t > ( little ( entry, narrow ? 2 : 4 ) );
		uint32_t offset = static_cast < uint32_t > ( little ( entry + step - 2, 2 ) );

		if ( !add_record ( out, at, out.page_size, offset, -1, 0 ) ) {

			problem.add ( L"ID0 index page " ).number ( page ).add ( L" has a broken record " ).number ( i ).add ( L"." );

			return false;

		}

		if ( !read_tree_page ( data, size, out, seen, child, depth + 1, problem ) )
			return false;

	}

	return true;

}

int32_t loader::idb::compare_keys ( const uint8_t* a, uint32_t a_size, const uint8_t* b, uint32_t b_size ) {

	uint32_t shared = a_size < b_size ? a_size : b_size;

	for ( uint32_t i = 0; i < shared; i++ ) {

		if ( a [ i ] != b [ i ] )
			return a [ i ] < b [ i ] ? -1 : 1;

	}

	if ( a_size == b_size )
		return 0;

	return a_size < b_size ? -1 : 1;

}

int32_t loader::idb::lower_bound ( const tree& source, const uint8_t* key, uint32_t size ) {

	int32_t low = 0;
	int32_t high = source.records.count ( );

	while ( low < high ) {

		int32_t middle = low + ( high - low ) / 2;
		const record& item = source.records [ static_cast < size_t > ( middle ) ];

		if ( compare_keys ( source.bytes.data ( ) + item.key, item.key_size, key, size ) < 0 )
			low = middle + 1;
		else
			high = middle;

	}

	return low;

}

int32_t loader::idb::find_record ( const tree& source, const uint8_t* key, uint32_t size ) {

	int32_t at = lower_bound ( source, key, size );

	if ( at >= source.records.count ( ) )
		return -1;

	const record& item = source.records [ static_cast < size_t > ( at ) ];

	return compare_keys ( source.bytes.data ( ) + item.key, item.key_size, key, size ) == 0 ? at : -1;

}

bool loader::idb::record_starts ( const tree& source, int32_t index, const uint8_t* prefix, uint32_t size ) {

	if ( index < 0 || index >= source.records.count ( ) )
		return false;

	const record& item = source.records [ static_cast < size_t > ( index ) ];

	return item.key_size >= size && memcmp ( source.bytes.data ( ) + item.key, prefix, size ) == 0;

}

const uint8_t* loader::idb::record_key ( const tree& source, int32_t index ) {

	return source.bytes.data ( ) + source.records [ static_cast < size_t > ( index ) ].key;

}

const uint8_t* loader::idb::record_value ( const tree& source, int32_t index ) {

	return source.bytes.data ( ) + source.records [ static_cast < size_t > ( index ) ].value;

}
