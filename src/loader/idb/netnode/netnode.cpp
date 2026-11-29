#include "loader/idb/netnode/netnode.h"
#include "loader/idb/btree/btree.h"
#include "loader/idb/packed/packed.h"
#include "base/utf8/utf8.h"

uint32_t loader::idb::node_width ( const database& data ) {

	return data.wide ? 8u : 4u;

}

void loader::idb::make_key ( const database& data, node_key& out, uint64_t node, uint8_t tag ) {

	uint32_t width = node_width ( data );

	out.size = 0;
	out.bytes [ out.size++ ] = '.';

	for ( uint32_t i = width; i > 0; i-- )
		out.bytes [ out.size++ ] = static_cast < uint8_t > ( node >> ( ( i - 1 ) * 8 ) );

	out.bytes [ out.size++ ] = tag;

}

void loader::idb::make_key ( const database& data, node_key& out, uint64_t node, uint8_t tag, uint64_t index ) {

	uint32_t width = node_width ( data );

	make_key ( data, out, node, tag );

	for ( uint32_t i = width; i > 0; i-- )
		out.bytes [ out.size++ ] = static_cast < uint8_t > ( index >> ( ( i - 1 ) * 8 ) );

}

bool loader::idb::node_named ( const database& data, const char* name, uint64_t& node ) {

	uint8_t key [ 256 ];
	uint32_t size = 0;

	key [ size++ ] = 'N';

	for ( ; *name && size < 255; name++ )
		key [ size++ ] = static_cast < uint8_t > ( *name );

	int32_t found = find_record ( data.index, key, size );

	if ( found < 0 || record_size ( data, found ) < node_width ( data ) )
		return false;

	node = little ( record_value ( data.index, found ), node_width ( data ) );

	return true;

}

int32_t loader::idb::node_value ( const database& data, uint64_t node, uint8_t tag ) {

	node_key key;

	make_key ( data, key, node, tag );

	return find_record ( data.index, key.bytes, key.size );

}

int32_t loader::idb::node_value ( const database& data, uint64_t node, uint8_t tag, uint64_t index ) {

	node_key key;

	make_key ( data, key, node, tag, index );

	return find_record ( data.index, key.bytes, key.size );

}

int32_t loader::idb::tag_first ( const database& data, uint64_t node, uint8_t tag ) {

	node_key key;

	make_key ( data, key, node, tag );

	int32_t at = lower_bound ( data.index, key.bytes, key.size );

	if ( at < data.index.records.count ( ) && record_starts ( data.index, at, key.bytes, key.size ) && data.index.records [ static_cast < size_t > ( at ) ].key_size == key.size )
		at++;

	return at;

}

bool loader::idb::tag_member ( const database& data, int32_t index, uint64_t node, uint8_t tag ) {

	node_key key;

	make_key ( data, key, node, tag );

	return record_starts ( data.index, index, key.bytes, key.size ) && data.index.records [ static_cast < size_t > ( index ) ].key_size == key.size + node_width ( data );

}

uint64_t loader::idb::record_index ( const database& data, int32_t index ) {

	const record& item = data.index.records [ static_cast < size_t > ( index ) ];
	uint32_t width = node_width ( data );

	if ( item.key_size < width )
		return 0;

	return big ( data.index.bytes.data ( ) + item.key + item.key_size - width, width );

}

uint64_t loader::idb::record_number ( const database& data, int32_t index ) {

	uint32_t size = record_size ( data, index );

	return little ( record_value ( data.index, index ), size > 8 ? 8 : size );

}

uint32_t loader::idb::record_size ( const database& data, int32_t index ) {

	return data.index.records [ static_cast < size_t > ( index ) ].value_size;

}

bool loader::idb::utf8_text ( const uint8_t* bytes, uint32_t size, base::text& out ) {

	uint32_t length = 0;

	while ( length < size && bytes [ length ] )
		length++;

	if ( !length ) {

		out.set ( L"" );

		return false;

	}

	base::list < wchar_t > wide;

	wide.resize ( static_cast < size_t > ( length ) + 1 );

	int32_t made = base::wide_from_utf8 ( reinterpret_cast < const char* > ( bytes ), static_cast < int32_t > ( length ), wide.data ( ), static_cast < int32_t > ( length ) + 1 );

	if ( made <= 0 ) {

		for ( uint32_t i = 0; i < length; i++ )
			wide [ static_cast < size_t > ( i ) ] = static_cast < wchar_t > ( bytes [ i ] );

		made = static_cast < int32_t > ( length );

	}

	wide [ static_cast < size_t > ( made ) ] = 0;
	out.set ( wide.data ( ) );

	return true;

}

bool loader::idb::record_text ( const database& data, int32_t index, base::text& out ) {

	if ( index < 0 ) {

		out.set ( L"" );

		return false;

	}

	return utf8_text ( record_value ( data.index, index ), record_size ( data, index ), out );

}

bool loader::idb::parse_node_key ( const database& data, int32_t index, uint64_t& node, uint8_t& tag, bool& has_index, uint64_t& item ) {

	const record& entry = data.index.records [ static_cast < size_t > ( index ) ];
	const uint8_t* key = data.index.bytes.data ( ) + entry.key;
	uint32_t width = node_width ( data );

	if ( entry.key_size < 2 + width || key [ 0 ] != '.' )
		return false;

	node = big ( key + 1, width );
	tag = key [ 1 + width ];
	has_index = entry.key_size == 2 + width * 2;
	item = has_index ? big ( key + 2 + width, width ) : 0;

	return entry.key_size == 2 + width || has_index;

}

uint64_t loader::idb::node_reference ( uint64_t stored ) {

	return stored ? stored - 1 : 0;

}

uint64_t loader::idb::packed_node ( const database& data, uint64_t stored ) {

	return data.node_base + stored;

}
