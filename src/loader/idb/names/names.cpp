#include "loader/idb/names/names.h"
#include "loader/idb/netnode/netnode.h"
#include "loader/idb/btree/btree.h"
#include "loader/idb/flags/flags.h"

uint64_t loader::idb::negative_index ( const database& data, uint32_t back ) {

	uint64_t top = data.wide ? ~0ull : 0xFFFFFFFFull;

	return top - back + 1;

}

uint64_t loader::idb::address_flags ( const database& data, uint64_t address ) {

	int32_t found = node_value ( data, address, 'A', 8 );

	return found >= 0 ? record_number ( data, found ) : 0;

}

void loader::idb::read_root ( database& data ) {

	uint64_t root = 0;

	if ( !node_named ( data, "Root Node", root ) ) {

		data.notes.emplace ( ).set ( L"The database has no Root Node, so the input file path and hashes are unknown." );

		return;

	}

	data.root = root;
	record_text ( data, node_value ( data, root, 'V' ), data.input_path );
	record_text ( data, node_value ( data, root, 'S', root_version ), data.version );

	int32_t info = node_value ( data, root, 'S', root_info );

	if ( info >= 0 ) {

		const uint8_t* bytes = record_value ( data.index, info );
		uint32_t size = record_size ( data, info );

		for ( uint32_t at = 3; at + 1 < size && data.processor.empty ( ); at++ ) {

			uint32_t length = bytes [ at ];

			if ( length < 2 || length > 16 || at + length >= size )
				continue;

			bool name = true;

			for ( uint32_t k = 1; k <= length && name; k++ )
				name = ( bytes [ at + k ] >= 'a' && bytes [ at + k ] <= 'z' ) || ( bytes [ at + k ] >= '0' && bytes [ at + k ] <= '9' );

			if ( name )
				utf8_text ( bytes + at + 1, length, data.processor );

		}

	}

	int32_t md5 = node_value ( data, root, 'S', root_md5 );

	if ( md5 >= 0 && record_size ( data, md5 ) >= 16 ) {

		const uint8_t* bytes = record_value ( data.index, md5 );

		for ( int32_t i = 0; i < 16; i++ )
			data.md5 [ i ] = bytes [ i ];

		data.has_md5 = true;

	}

	int32_t sha = node_value ( data, root, 'S', root_sha256 );

	if ( sha >= 0 && record_size ( data, sha ) >= 32 ) {

		const uint8_t* bytes = record_value ( data.index, sha );

		for ( int32_t i = 0; i < 32; i++ )
			data.sha256 [ i ] = bytes [ i ];

		data.has_sha256 = true;

	}

	int32_t size = node_value ( data, root, 'A', negative_index ( data, 8 ) );
	int32_t base = node_value ( data, root, 'A', negative_index ( data, 6 ) );
	int32_t crc = node_value ( data, root, 'A', negative_index ( data, 5 ) );

	data.input_size = size >= 0 ? record_number ( data, size ) : 0;
	data.image_base = base >= 0 ? record_number ( data, base ) : 0;
	data.input_crc = crc >= 0 ? static_cast < uint32_t > ( record_number ( data, crc ) ) : 0;

}

void loader::idb::read_addresses ( database& data ) {

	for ( int32_t i = 0; i < data.index.records.count ( ); i++ ) {

		uint64_t node = 0;
		uint64_t item = 0;
		uint8_t tag = 0;
		bool has_index = false;

		if ( !parse_node_key ( data, i, node, tag, has_index, item ) || node >= data.node_base )
			continue;

		if ( tag == 'N' && !has_index ) {

			name_entry entry;
			uint32_t flags = 0;

			if ( !record_text ( data, i, entry.text ) )
				continue;

			entry.address = node;
			entry.automatic = data.has_flags && flags_at ( data.flags, node, flags ) && ( flags & flag_dummy_name );
			data.names.push ( base::move ( entry ) );

			continue;

		}

		if ( tag != 'S' || !has_index )
			continue;

		if ( item == 0 || item == 1 ) {

			comment_entry entry;

			if ( !record_text ( data, i, entry.text ) )
				continue;

			entry.address = node;
			entry.repeatable = item == 1;
			entry.automatic = ( address_flags ( data, node ) & type_comment_flag ) != 0;
			data.comments.push ( base::move ( entry ) );

		} else if ( item >= 1000 && item < 3000 ) {

			data.extra_lines++;

			extra_line entry;

			if ( !record_text ( data, i, entry.text ) && record_size ( data, i ) > 1 )
				continue;

			entry.address = node;
			entry.posterior = item >= 2000;
			entry.line = static_cast < uint32_t > ( item - ( entry.posterior ? 2000 : 1000 ) );
			data.extra.push ( base::move ( entry ) );

		} else if ( item == type_slot ) {

			typed_entry& entry = data.typed.emplace ( );

			entry.address = node;
			entry.type = i;

		} else if ( item == field_slot && !data.typed.empty ( ) && data.typed.back ( ).address == node ) {

			data.typed.back ( ).fields = i;

		}

	}

}
