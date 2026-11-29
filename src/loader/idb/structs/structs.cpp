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

	uint32_t kind = out.flags & 0xF0000000u;
	uint32_t operand = ( out.flags >> 20 ) & 0xF;

	if ( kind == flag_struct ) {

		int32_t link = node_value ( data, member, 'A', struct_slot );
		base::text nested;

		if ( link >= 0 ) {

			uint64_t target = node_reference ( record_number ( data, link ) );

			if ( record_text ( data, node_value ( data, target, 'N' ), nested ) ) {

				uint64_t unit = struct_size ( data, target );

				text.add ( nested.get ( ) );

				if ( unit && out.size > unit && out.size % unit == 0 )
					text.add ( L"[" ).number ( static_cast < int64_t > ( out.size / unit ) ).add ( L"]" );

				out.type.set ( text.text ( ) );

				return;

			}

		}

	}

	if ( operand == operand_enum ) {

		int32_t link = node_value ( data, member, 'A', enum_slot );
		base::text nested;

		if ( link >= 0 ) {

			uint64_t target = node_reference ( record_number ( data, link ) );
			uint32_t width = enum_width ( data, target );

			if ( width == out.size && record_text ( data, node_value ( data, target, 'N' ), nested ) ) {

				out.type.set ( nested.get ( ) );

				return;

			}

		}

	}

	uint64_t pointer = data.wide ? 8 : 4;

	if ( operand == operand_offset && ( kind == 0x20000000u || kind == 0x30000000u ) && out.size % pointer == 0 && ( kind == 0x30000000u ) == data.wide ) {

		text.add ( L"void *" );

		if ( out.size > pointer )
			text.add ( L"[" ).number ( static_cast < int64_t > ( out.size / pointer ) ).add ( L"]" );

		out.type.set ( text.text ( ) );

		return;

	}

	if ( kind == 0x50000000u ) {

		int32_t link = node_value ( data, member, 'A', string_slot );
		uint64_t stored = link >= 0 ? record_number ( data, link ) : 0;
		uint32_t width = stored ? ( ( stored - 1 ) & 3 ) : 0;

		if ( width == 1 && out.size % 2 == 0 && out.size >= 2 ) {

			text.add ( L"wchar_t" );

			if ( out.size > 2 )
				text.add ( L"[" ).number ( static_cast < int64_t > ( out.size / 2 ) ).add ( L"]" );

			out.type.set ( text.text ( ) );

			return;

		}

		if ( width == 2 && out.size % 4 == 0 && out.size >= 4 ) {

			text.add ( L"_DWORD" );

			if ( out.size > 4 )
				text.add ( L"[" ).number ( static_cast < int64_t > ( out.size / 4 ) ).add ( L"]" );

			out.type.set ( text.text ( ) );

			return;

		}

	}

	flag_type ( out.flags, out.size, text );
	out.type.set ( text.text ( ) );

}

uint64_t loader::idb::struct_size ( const database& data, uint64_t node ) {

	int32_t packed = node_value ( data, node, 'M', 0 );

	if ( packed < 0 )
		return 0;

	unpacker in;

	in.at = record_value ( data.index, packed );
	in.end = in.at + record_size ( data, packed );

	uint32_t properties = in.dd ( );
	uint32_t count = in.dd ( );
	bool is_union = ( properties & struct_union ) != 0;
	uint64_t total = 0;
	uint64_t at = 0;

	for ( uint32_t i = 0; i < count && !in.failed; i++ ) {

		in.ea ( data.wide );

		uint64_t gap = in.ea ( data.wide );
		uint64_t size = in.ea ( data.wide );

		in.dd ( );
		in.dd ( );

		if ( in.failed )
			break;

		uint64_t end = is_union ? size : at + gap + size;

		if ( !is_union )
			at = end;

		if ( end > total )
			total = end;

	}

	return total;

}

uint32_t loader::idb::enum_width ( const database& data, uint64_t node ) {

	int32_t found = node_value ( data, node, 'A', negative_index ( data, 5 ) );
	uint32_t flags = found >= 0 ? static_cast < uint32_t > ( record_number ( data, found ) ) : 0;
	uint32_t code = ( flags >> 3 ) & 7;

	return code ? 1u << ( code - 1 ) : 4u;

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

		int32_t flags = node_value ( data, node, 'A', negative_index ( data, 5 ) );

		item.bitfield = flags >= 0 && ( record_number ( data, flags ) & 1 );
		item.width = enum_width ( data, node );

		if ( !record_text ( data, node_value ( data, node, 'S', 0 ), item.comment ) )
			record_text ( data, node_value ( data, node, 'S', 1 ), item.comment );

		read_enum_members ( data, node, 0, item );

		for ( int32_t i = tag_first ( data, node, 'm' ); tag_member ( data, i, node, 'm' ); i++ )
			read_enum_members ( data, node_reference ( record_number ( data, i ) ), record_index ( data, i ), item );

		data.enums.push ( base::move ( item ) );

	}

}

void loader::idb::read_enum_members ( database& data, uint64_t node, uint64_t mask, enum_entry& out ) {

	for ( int32_t i = tag_first ( data, node, 'E' ); tag_member ( data, i, node, 'E' ); i++ ) {

		enum_member member;
		uint64_t link = node_reference ( record_number ( data, i ) );

		if ( !record_text ( data, node_value ( data, link, 'N' ), member.name ) )
			continue;

		int32_t value = node_value ( data, link, 'A', negative_index ( data, 3 ) );

		member.value = value >= 0 ? record_number ( data, value ) : record_index ( data, i );
		member.mask = mask;
		out.members.push ( base::move ( member ) );

	}

}
