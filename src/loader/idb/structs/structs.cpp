#include "loader/idb/structs/structs.h"
#include "loader/idb/netnode/netnode.h"
#include "loader/idb/btree/btree.h"
#include "loader/idb/packed/packed.h"
#include "loader/idb/types/types.h"
#include "loader/idb/names/names.h"
#include "base/strings/strings.h"

void loader::idb::list_nodes ( const database& data, const char* name, base::list < uint64_t >& out ) {

	uint64_t node = 0;

	if ( !node_named ( data, name, node ) )
		return;

	uint64_t limit = negative_index ( data, 256 );

	for ( int32_t i = tag_first ( data, node, 'A' ); tag_member ( data, i, node, 'A' ); i++ ) {

		if ( record_index ( data, i ) >= limit )
			continue;

		uint64_t value = record_number ( data, i );

		if ( value )
			out.push ( node_reference ( value ) );

	}

}

void loader::idb::read_member_type ( database& data, uint64_t member, member_entry& out ) {

	int32_t type = node_value ( data, member, 'S', type_slot );
	int32_t fields = node_value ( data, member, 'S', field_slot );
	base::writer text;

	if ( type >= 0 && type_text ( data, record_value ( data.index, type ), record_size ( data, type ), fields >= 0 ? record_value ( data.index, fields ) : nullptr, fields >= 0 ? record_size ( data, fields ) : 0, L"", text ) ) {

		out.type.set ( text.text ( ) );

		return;

	}

	if ( ( out.flags & 0xF0000000u ) == flag_struct ) {

		int32_t link = node_value ( data, member, 'A', struct_slot );
		base::text nested;

		if ( link >= 0 && record_text ( data, node_value ( data, node_reference ( record_number ( data, link ) ), 'N' ), nested ) ) {

			out.type.set ( nested.get ( ) );

			return;

		}

	}

	flag_type ( out.flags, out.size, text );
	out.type.set ( text.text ( ) );

}

bool loader::idb::read_struct ( database& data, uint64_t node, struct_entry& out ) {

	out.node = node;

	if ( !record_text ( data, node_value ( data, node, 'N' ), out.name ) )
		return false;

	if ( !record_text ( data, node_value ( data, node, 'S', 0 ), out.comment ) )
		record_text ( data, node_value ( data, node, 'S', 1 ), out.comment );

	int32_t packed = node_value ( data, node, 'M', 0 );

	if ( packed < 0 )
		return true;

	unpacker in;

	in.at = record_value ( data.index, packed );
	in.end = in.at + record_size ( data, packed );
	out.properties = in.dd ( );
	out.is_union = ( out.properties & struct_union ) != 0;

	uint32_t count = in.dd ( );
	uint64_t at = 0;
	int32_t prefix = out.name.size ( );

	for ( uint32_t i = 0; i < count && !in.failed; i++ ) {

		uint64_t member = packed_node ( data, in.ea ( data.wide ) );
		uint64_t gap = in.ea ( data.wide );
		uint64_t size = in.ea ( data.wide );
		uint32_t flags = in.dd ( ) << 8;

		in.dd ( );

		if ( in.failed )
			break;

		member_entry& item = out.members.emplace ( );

		item.offset = out.is_union ? 0 : at + gap;
		item.size = size;
		item.flags = flags;

		base::text full;

		if ( record_text ( data, node_value ( data, member, 'N' ), full ) ) {

			const wchar_t* text = full.get ( );

			if ( full.size ( ) > prefix && text [ prefix ] == L'.' && base::starts_with ( text, full.size ( ), out.name.get ( ) ) )
				text += prefix + 1;

			item.name.set ( text );

		} else
			item.name.set ( base::writer ( ).add ( L"field_" ).hex ( item.offset ).text ( ) );

		if ( !record_text ( data, node_value ( data, member, 'S', 0 ), item.comment ) )
			record_text ( data, node_value ( data, member, 'S', 1 ), item.comment );

		read_member_type ( data, member, item );

		if ( !out.is_union )
			at = item.offset + size;

		if ( item.offset + size > out.size )
			out.size = item.offset + size;

	}

	return true;

}

void loader::idb::read_structs ( database& data ) {

	base::list < uint64_t > nodes;

	list_nodes ( data, "$ structs", nodes );

	for ( uint64_t node : nodes ) {

		struct_entry item;

		if ( read_struct ( data, node, item ) )
			data.structs.push ( base::move ( item ) );

	}

}

void loader::idb::read_enums ( database& data ) {

	base::list < uint64_t > nodes;

	list_nodes ( data, "$ enums", nodes );

	for ( uint64_t node : nodes ) {

		enum_entry item;

		item.node = node;

		if ( !record_text ( data, node_value ( data, node, 'N' ), item.name ) )
			continue;

		for ( int32_t i = tag_first ( data, node, 'E' ); tag_member ( data, i, node, 'E' ); i++ ) {

			enum_member member;
			uint64_t link = node_reference ( record_number ( data, i ) );

			if ( !record_text ( data, node_value ( data, link, 'N' ), member.name ) )
				continue;

			int32_t value = node_value ( data, link, 'A', negative_index ( data, 3 ) );

			member.value = value >= 0 ? record_number ( data, value ) : record_index ( data, i );
			item.members.push ( base::move ( member ) );

		}

		data.enums.push ( base::move ( item ) );

	}

}
