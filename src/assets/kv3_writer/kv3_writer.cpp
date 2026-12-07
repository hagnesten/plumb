#include "assets/kv3_writer/kv3_writer.h"
#include "assets/kv3_numbers/kv3_numbers.h"
#include "assets/writers/writers.h"
#include "base/lz4/lz4.h"
#include "base/strings/strings.h"

uint8_t assets::kv3_pick_type ( const kv3_item& item ) {

	uint8_t was = item.type;

	switch ( item.kind ) {

		case kv3_kind::NONE:
			return kv3_type_null;

		case kv3_kind::BOOLEAN:
			return was == kv3_type_bool ? kv3_type_bool : ( item.integer ? kv3_type_true : kv3_type_false );

		case kv3_kind::INTEGER: {

			int64_t value = item.integer;
			bool zero_one = value == 0 || value == 1;

			if ( ( was == kv3_type_int64_zero || was == kv3_type_int64_one ) && zero_one )
				return value ? kv3_type_int64_one : kv3_type_int64_zero;

			if ( ( was == kv3_type_uint32_zero || was == kv3_type_uint32_one ) && zero_one )
				return value ? kv3_type_uint32_one : kv3_type_uint32_zero;

			if ( was == kv3_type_int8 && value >= -128 && value <= 127 )
				return was;

			if ( was == kv3_type_uint8 && value >= 0 && value <= 255 )
				return was;

			if ( was == kv3_type_int16 && value >= -32768 && value <= 32767 )
				return was;

			if ( was == kv3_type_uint16 && value >= 0 && value <= 65535 )
				return was;

			if ( was == kv3_type_uint32 && value >= 0 && value <= 0xFFFFFFFFll )
				return was;

			if ( was == kv3_type_uint64 || was == kv3_type_int64 )
				return was;

			if ( value >= -2147483648ll && value <= 2147483647ll )
				return kv3_type_int32;

			return kv3_type_int64;

		}

		case kv3_kind::REAL:

			if ( ( was == kv3_type_double_zero || was == kv3_type_double_one ) && ( item.real == 0.0 || item.real == 1.0 ) )
				return item.real == 1.0 ? kv3_type_double_one : kv3_type_double_zero;

			if ( was == kv3_type_float && kv3_float_canonical ( static_cast < double > ( static_cast < float > ( item.real ) ) ) == item.real )
				return kv3_type_float;

			return kv3_type_double;

		case kv3_kind::STRING:
			return kv3_type_string;

		case kv3_kind::BLOB:
			return kv3_type_blob;

		case kv3_kind::OBJECT:
			return kv3_type_object;

		default:
			return kv3_type_array;

	}

}

int32_t assets::kv3_string_index ( kv3_streams& streams, const wchar_t* text ) {

	for ( int32_t i = 0; i < streams.strings.count ( ); i++ )
		if ( base::same_text ( streams.strings [ static_cast < size_t > ( i ) ].get ( ), text ) )
			return i;

	streams.strings.push ( base::text ( text ) );

	return streams.strings.count ( ) - 1;

}

void assets::kv3_put_type ( kv3_streams& streams, uint8_t type, uint8_t flag ) {

	if ( flag ) {

		streams.types.push ( static_cast < uint8_t > ( type | 0x80 ) );
		streams.types.push ( flag );

	} else
		streams.types.push ( type );

}

uint8_t assets::kv3_array_element ( const kv3_tree& tree, const kv3_item& item, uint8_t& flag ) {

	flag = 0;

	if ( item.type != kv3_type_typed_array && item.type != kv3_type_byte_array && item.type != kv3_type_side_array )
		return 0;

	uint8_t element = 0;
	bool first = true;

	for ( int32_t child : item.children ) {

		const kv3_item& value = tree.items [ static_cast < size_t > ( child ) ];

		if ( !value.alive )
			continue;

		uint8_t type = kv3_pick_type ( value );

		if ( first ) {

			element = type;
			flag = value.flag;
			first = false;

		} else if ( type != element || value.flag != flag )
			return 0;

	}

	return first ? ( item.element ? item.element : 0 ) : element;

}

uint8_t assets::kv3_value_type ( const kv3_tree& tree, const kv3_item& item ) {

	uint8_t type = kv3_pick_type ( item );
	uint8_t flag = 0;

	if ( type != kv3_type_array || !kv3_array_element ( tree, item, flag ) )
		return type;

	uint32_t count = 0;

	for ( int32_t child : item.children )
		count += tree.items [ static_cast < size_t > ( child ) ].alive ? 1u : 0u;

	if ( item.type == kv3_type_typed_array )
		return kv3_type_typed_array;

	return count > 255 ? kv3_type_typed_array : kv3_type_byte_array;

}

void assets::kv3_put_value ( kv3_streams& streams, const kv3_tree& tree, int32_t item, uint8_t type ) {

	const kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];
	uint64_t bits = 0;

	switch ( type ) {

		case kv3_type_bool:
		case kv3_type_int8:
		case kv3_type_uint8:
			streams.bytes.push ( static_cast < uint8_t > ( node.integer ) );
			return;

		case kv3_type_int16:
		case kv3_type_uint16:
			streams.shorts.push ( static_cast < uint16_t > ( node.integer ) );
			return;

		case kv3_type_int32:
		case kv3_type_uint32:
			streams.ints.push ( static_cast < uint32_t > ( node.integer ) );
			return;

		case kv3_type_float: {

			float value = static_cast < float > ( node.real );
			uint32_t word = 0;

			for ( int32_t i = 0; i < 4; i++ )
				word |= static_cast < uint32_t > ( reinterpret_cast < const uint8_t* > ( &value ) [ i ] ) << ( i * 8 );

			streams.ints.push ( word );
			return;

		}

		case kv3_type_int64:
		case kv3_type_uint64:
			streams.doubles.push ( static_cast < uint64_t > ( node.integer ) );
			return;

		case kv3_type_double:

			for ( int32_t i = 0; i < 8; i++ )
				bits |= static_cast < uint64_t > ( reinterpret_cast < const uint8_t* > ( &node.real ) [ i ] ) << ( i * 8 );

			streams.doubles.push ( bits );
			return;

		case kv3_type_string:
			streams.ints.push ( static_cast < uint32_t > ( kv3_string_index ( streams, node.text.get ( ) ) ) );
			return;

		case kv3_type_blob:
			streams.blobs.push ( node.blob );
			return;

		case kv3_type_object: {

			uint32_t count = 0;

			for ( int32_t child : node.children )
				count += tree.items [ static_cast < size_t > ( child ) ].alive ? 1u : 0u;

			streams.objects++;
			streams.ints.push ( count );

			for ( int32_t child : node.children ) {

				const kv3_item& member = tree.items [ static_cast < size_t > ( child ) ];

				if ( !member.alive )
					continue;

				uint8_t member_type = kv3_value_type ( tree, member );

				streams.ints.push ( static_cast < uint32_t > ( kv3_string_index ( streams, member.key.get ( ) ) ) );
				kv3_put_type ( streams, member_type, member.flag );
				kv3_put_value ( streams, tree, child, member_type );

			}

			return;

		}

		case kv3_type_array:
		case kv3_type_typed_array:
		case kv3_type_byte_array:
		case kv3_type_side_array: {

			uint32_t count = 0;
			uint8_t element_flag = 0;
			uint8_t element = type == kv3_type_array ? 0 : kv3_array_element ( tree, node, element_flag );

			for ( int32_t child : node.children )
				count += tree.items [ static_cast < size_t > ( child ) ].alive ? 1u : 0u;

			streams.arrays++;

			if ( type == kv3_type_array || type == kv3_type_typed_array )
				streams.ints.push ( count );

			if ( type != kv3_type_array )
				kv3_put_type ( streams, element, element_flag );

			if ( type == kv3_type_byte_array || type == kv3_type_side_array )
				streams.bytes.push ( static_cast < uint8_t > ( count ) );

			for ( int32_t child : node.children ) {

				const kv3_item& value = tree.items [ static_cast < size_t > ( child ) ];

				if ( !value.alive )
					continue;

				uint8_t value_type = type == kv3_type_array ? kv3_value_type ( tree, value ) : element;

				if ( type == kv3_type_array )
					kv3_put_type ( streams, value_type, value.flag );

				kv3_put_value ( streams, tree, child, value_type );

			}

			return;

		}

		default:
			return;

	}

}

bool assets::kv3_write_binary ( const kv3_tree& tree, bool compress, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( tree.root < 0 || tree.root >= tree.items.count ( ) )
		return false;

	kv3_streams streams;
	const kv3_item& root = tree.items [ static_cast < size_t > ( tree.root ) ];
	uint8_t root_type = kv3_value_type ( tree, root );

	streams.ints.push ( 0 );
	kv3_put_type ( streams, root_type, root.flag );
	kv3_put_value ( streams, tree, tree.root, root_type );
	streams.ints [ 0 ] = static_cast < uint32_t > ( streams.strings.count ( ) );

	base::list < uint8_t > plain;

	auto pad = [ & ] ( int32_t step ) {

		while ( plain.count ( ) % step )
			plain.push ( 0 );

	};

	for ( uint8_t value : streams.bytes )
		plain.push ( value );

	if ( !streams.shorts.empty ( ) ) {

		pad ( 2 );

		for ( uint16_t value : streams.shorts )
			put_u16 ( plain, value );

	}

	if ( !streams.ints.empty ( ) ) {

		pad ( 4 );

		for ( uint32_t value : streams.ints )
			put_u32 ( plain, value );

	}

	if ( !streams.doubles.empty ( ) ) {

		pad ( 8 );

		for ( uint64_t value : streams.doubles )
			put_u64 ( plain, value );

	}

	pad ( 8 );

	uint32_t table_start = static_cast < uint32_t > ( plain.count ( ) );

	for ( const base::text& text : streams.strings ) {

		for ( const wchar_t* at = text.get ( ); *at; at++ )
			plain.push ( static_cast < uint8_t > ( *at > 255 ? '?' : *at ) );

		plain.push ( 0 );

	}

	for ( uint8_t value : streams.types )
		plain.push ( value );

	uint32_t types_total = static_cast < uint32_t > ( plain.count ( ) ) - table_start;
	uint32_t blob_total = 0;

	if ( !streams.blobs.empty ( ) ) {

		compress = false;

		for ( const base::list < uint8_t >& blob : streams.blobs ) {

			put_u32 ( plain, static_cast < uint32_t > ( blob.count ( ) ) );
			blob_total += static_cast < uint32_t > ( blob.count ( ) );

		}

		put_u32 ( plain, kv3_blob_marker );

	}

	base::list < uint8_t > packed;

	if ( compress )
		base::lz4_compress ( plain.data ( ), static_cast < uint32_t > ( plain.count ( ) ), packed );

	put_u32 ( out, kv3_write_magic );

	for ( uint8_t value : kv3_format_generic )
		out.push ( value );

	put_u32 ( out, compress ? 1u : 0u );
	put_u16 ( out, 0 );
	put_u16 ( out, 0 );
	put_u32 ( out, static_cast < uint32_t > ( streams.bytes.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( streams.ints.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( streams.doubles.count ( ) ) );
	put_u32 ( out, types_total );
	put_u16 ( out, streams.objects > 0xFFFF ? 0xFFFF : streams.objects );
	put_u16 ( out, streams.arrays > 0xFFFF ? 0xFFFF : streams.arrays );
	put_u32 ( out, static_cast < uint32_t > ( plain.count ( ) ) );
	put_u32 ( out, compress ? static_cast < uint32_t > ( packed.count ( ) ) : static_cast < uint32_t > ( plain.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( streams.blobs.count ( ) ) );
	put_u32 ( out, blob_total );
	put_u32 ( out, static_cast < uint32_t > ( streams.shorts.count ( ) ) );
	put_u32 ( out, 0 );
	put_bytes ( out, compress ? packed : plain );

	for ( const base::list < uint8_t >& blob : streams.blobs )
		put_bytes ( out, blob );

	return true;

}