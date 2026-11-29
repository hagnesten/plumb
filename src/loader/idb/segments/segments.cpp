#include "loader/idb/segments/segments.h"
#include "loader/idb/netnode/netnode.h"
#include "loader/idb/btree/btree.h"
#include "loader/idb/packed/packed.h"

void loader::idb::read_segment_strings ( const database& data, base::list < segment_string >& out ) {

	uint64_t node = 0;

	if ( !node_named ( data, "$ segstrings", node ) )
		return;

	uint64_t next = 0;
	bool first = true;

	for ( int32_t i = tag_first ( data, node, 'S' ); tag_member ( data, i, node, 'S' ); i++ ) {

		unpacker in;

		in.at = record_value ( data.index, i );
		in.end = in.at + record_size ( data, i );

		if ( first ) {

			next = in.dd ( );
			in.dd ( );
			first = false;

		}

		while ( !in.done ( ) ) {

			uint32_t length = in.byte ( );

			if ( in.failed || length > static_cast < uint32_t > ( in.end - in.at ) )
				break;

			segment_string& item = out.emplace ( );

			item.id = next++;
			utf8_text ( in.at, length, item.text );
			in.at += length;

		}

	}

}

const wchar_t* loader::idb::segment_string_at ( const base::list < segment_string >& strings, uint64_t id ) {

	for ( const segment_string& item : strings ) {

		if ( item.id == id )
			return item.text.get ( );

	}

	return L"";

}

void loader::idb::read_segments ( database& data ) {

	uint64_t node = 0;

	if ( !node_named ( data, "$ segs", node ) )
		return;

	base::list < segment_string > strings;

	read_segment_strings ( data, strings );

	for ( int32_t i = tag_first ( data, node, 'S' ); tag_member ( data, i, node, 'S' ); i++ ) {

		unpacker in;

		in.at = record_value ( data.index, i );
		in.end = in.at + record_size ( data, i );

		uint64_t start = in.ea ( data.wide );
		uint64_t size = in.ea ( data.wide );
		uint64_t name = in.ea ( data.wide );
		uint64_t kind = in.ea ( data.wide );

		in.ea ( data.wide );
		in.dw ( );
		in.dd ( );
		in.dd ( );

		uint32_t permissions = in.dd ( );
		uint32_t bitness = in.dd ( );
		uint32_t type = in.dd ( );

		if ( in.failed )
			continue;

		segment_entry& item = data.segments.emplace ( );

		item.start = start;
		item.end = start + size;
		item.name.set ( segment_string_at ( strings, name ) );
		item.kind.set ( segment_string_at ( strings, kind ) );
		item.permissions = permissions;
		item.bitness = bitness;
		item.type = type;

	}

}
