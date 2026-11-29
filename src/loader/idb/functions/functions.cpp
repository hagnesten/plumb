#include "loader/idb/functions/functions.h"
#include "loader/idb/netnode/netnode.h"
#include "loader/idb/btree/btree.h"
#include "loader/idb/packed/packed.h"
#include "loader/idb/types/types.h"
#include "loader/idb/names/names.h"
#include "base/sort/sort.h"

void loader::idb::read_functions ( database& data ) {

	uint64_t node = 0;

	if ( !node_named ( data, "$ funcs", node ) ) {

		data.notes.emplace ( ).set ( L"The database has no $ funcs node, so it lists no functions." );

		return;

	}

	int32_t tails = 0;

	for ( int32_t i = tag_first ( data, node, 'S' ); tag_member ( data, i, node, 'S' ); i++ ) {

		unpacker in;

		in.at = record_value ( data.index, i );
		in.end = in.at + record_size ( data, i );

		uint64_t start = in.ea ( data.wide );
		uint64_t size = in.ea ( data.wide );
		uint32_t flags = in.dw ( );

		if ( in.failed || start != record_index ( data, i ) )
			continue;

		if ( flags & function_tail ) {

			uint64_t back = in.ea ( data.wide );

			tails++;

			if ( in.failed )
				continue;

			tail_entry& item = data.tails.emplace ( );

			item.start = start;
			item.end = start + size;
			item.owner = data.wide ? start - back : static_cast < uint32_t > ( start - back );

			continue;

		}

		function_entry& item = data.functions.emplace ( );

		item.start = start;
		item.end = start + size;
		item.flags = flags;

	}

	const uint8_t tags [ 2 ] = { 'C', 'R' };

	for ( uint8_t tag : tags ) {

		for ( int32_t i = tag_first ( data, node, tag ); tag_member ( data, i, node, tag ); i++ ) {

			comment_entry item;

			if ( !record_text ( data, i, item.text ) )
				continue;

			item.address = record_index ( data, i );
			item.repeatable = tag == 'R';
			data.function_comments.push ( base::move ( item ) );

		}

	}

	base::sort ( data.function_comments.data ( ), data.function_comments.count ( ), [ ] ( const comment_entry& a, const comment_entry& b ) { return a.address < b.address || ( a.address == b.address && !a.repeatable && b.repeatable ); } );

	if ( tails != data.tails.count ( ) )
		data.notes.emplace ( ).set ( base::writer ( ).number ( tails - data.tails.count ( ) ).add ( L" function tail chunks had no readable owner." ).text ( ) );

}

int32_t loader::idb::function_starting ( const database& data, uint64_t address ) {

	int32_t low = 0;
	int32_t high = data.functions.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t start = data.functions [ static_cast < size_t > ( middle ) ].start;

		if ( start == address )
			return middle;

		if ( start < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return -1;

}

const wchar_t* loader::idb::name_at ( const database& data, uint64_t address ) {

	int32_t low = 0;
	int32_t high = data.names.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t at = data.names [ static_cast < size_t > ( middle ) ].address;

		if ( at == address )
			return data.names [ static_cast < size_t > ( middle ) ].text.get ( );

		if ( at < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

void loader::idb::declaration_name ( const wchar_t* name, base::writer& out ) {

	int32_t length = 0;
	int32_t decoration = -1;

	while ( name [ length ] )
		length++;

	if ( name [ 0 ] == L'?' && length > 3 ) {

		int32_t parts [ 8 ] = { };
		int32_t count = 0;
		int32_t at = 1;
		bool plain = true;

		while ( at < length && count < 8 && plain ) {

			if ( name [ at ] == L'@' )
				break;

			parts [ count++ ] = at;
			plain = name [ at ] != L'?' && name [ at ] != L'$' && ( name [ at ] < L'0' || name [ at ] > L'9' );

			while ( at < length && name [ at ] != L'@' )
				at++;

			at++;

		}

		if ( plain && count && at < length && name [ at ] == L'@' ) {

			for ( int32_t k = count - 1; k >= 0; k-- ) {

				for ( int32_t i = parts [ k ]; name [ i ] && name [ i ] != L'@'; i++ )
					out.add ( name [ i ] );

				if ( k )
					out.add ( L"::" );

			}

			return;

		}

	}

	for ( int32_t i = length - 1; i > 0; i-- ) {

		if ( name [ i ] == L'@' ) {

			decoration = i + 1 < length ? i : -1;

			break;

		}

		if ( name [ i ] < L'0' || name [ i ] > L'9' )
			break;

	}

	int32_t from = 0;
	int32_t to = length;

	if ( decoration > 1 && ( name [ 0 ] == L'@' || name [ 0 ] == L'_' ) ) {

		from = 1;
		to = decoration;

	} else if ( name [ 0 ] == L'_' && length > 1 )
		from = 1;

	for ( int32_t i = from; i < to; i++ )
		out.add ( name [ i ] );

}

void loader::idb::read_prototypes ( database& data ) {

	for ( const typed_entry& entry : data.typed ) {

		if ( function_starting ( data, entry.address ) < 0 ) {

			data.data_types++;

			continue;

		}

		base::writer label;
		const wchar_t* known = name_at ( data, entry.address );

		if ( known )
			declaration_name ( known, label );
		else
			label.add ( L"sub_" ).hex ( entry.address );

		const uint8_t* fields = entry.fields >= 0 ? record_value ( data.index, entry.fields ) : nullptr;
		uint32_t fields_size = entry.fields >= 0 ? record_size ( data, entry.fields ) : 0;
		base::writer text;

		if ( !type_text ( data, record_value ( data.index, entry.type ), record_size ( data, entry.type ), fields, fields_size, label.text ( ), text ) )
			continue;

		int32_t flags = node_value ( data, entry.address, 'A', address_flags_slot );
		prototype_entry& item = data.prototypes.emplace ( );

		item.address = entry.address;
		item.text.set ( text.text ( ) );
		item.user = flags >= 0 && ( record_number ( data, flags ) & user_type_flag );

	}

}
