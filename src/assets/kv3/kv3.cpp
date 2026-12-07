#include "assets/kv3/kv3.h"
#include "assets/model/model.h"
#include "assets/unity/unity.h"
#include "base/zstd/zstd.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool assets::read_kv3_header ( const uint8_t* data, uint64_t size, kv3_header& out ) {

	out = kv3_header ( );

	if ( size < kv3_header_v3 )
		return false;

	uint32_t magic = read_u32 ( data );

	if ( magic == kv3_magic_base + 3 || magic == kv3_magic_base + 4 ) {

		out.version = static_cast < int32_t > ( magic - kv3_magic_base );
		out.header_size = out.version == 4 ? kv3_header_v4 : kv3_header_v3;

		if ( size < out.header_size )
			return false;

		out.compression = read_u32 ( data + 20 );
		out.frame_size = read_u16 ( data + 26 );
		out.bytes_one = read_u32 ( data + 28 );
		out.ints_one = read_u32 ( data + 32 );
		out.doubles_one = read_u32 ( data + 36 );
		out.types = read_u32 ( data + 40 );
		out.objects = read_u16 ( data + 44 );
		out.arrays = read_u16 ( data + 46 );
		out.plain_total = read_u32 ( data + 48 );
		out.packed_total = read_u32 ( data + 52 );
		out.block_count = read_u32 ( data + 56 );
		out.block_total = read_u32 ( data + 60 );
		out.shorts_one = out.version == 4 ? read_u32 ( data + 64 ) : 0;

		return true;

	}

	if ( size < kv3_header_v5 || magic != kv3_magic_v5 )
		return false;

	out.version = 5;
	out.header_size = kv3_header_v5;
	out.frame_size = read_u16 ( data + 26 );
	out.block_count = read_u32 ( data + 56 );
	out.block_total = read_u32 ( data + 60 );
	out.compression = read_u32 ( data + 20 );
	out.bytes_one = read_u32 ( data + 28 );
	out.ints_one = read_u32 ( data + 32 );
	out.doubles_one = read_u32 ( data + 36 );
	out.types = read_u32 ( data + 40 );
	out.objects = read_u16 ( data + 44 );
	out.arrays = read_u16 ( data + 46 );
	out.shorts_one = read_u32 ( data + 64 );
	out.first_plain = read_u32 ( data + 72 );
	out.first_packed = read_u32 ( data + 76 );
	out.second_plain = read_u32 ( data + 80 );
	out.second_packed = read_u32 ( data + 84 );
	out.bytes_two = read_u32 ( data + 88 );
	out.shorts_two = read_u32 ( data + 92 );
	out.ints_two = read_u32 ( data + 96 );
	out.doubles_two = read_u32 ( data + 100 );

	return true;

}

bool assets::unpack_kv3_buffer ( const uint8_t* data, uint64_t size, uint32_t method, uint32_t plain, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( method == 0 ) {

		if ( size < plain )
			return false;

		for ( uint32_t i = 0; i < plain; i++ )
			out.push ( data [ i ] );

		return true;

	}

	if ( method == 1 ) {

		out.resize_raw ( plain );

		return lz4_block ( data, size, out.data ( ), plain );

	}

	if ( method == 2 )
		return base::zstd_decompress ( data, size, out, plain ) && static_cast < uint32_t > ( out.count ( ) ) == plain;

	return false;

}

uint32_t assets::align_up ( uint32_t value, uint32_t step ) {

	return ( value + step - 1 ) / step * step;

}

bool assets::layout_stream ( const uint8_t* base_at, uint32_t size, uint32_t start, uint32_t bytes, uint32_t shorts, uint32_t ints, uint32_t doubles, kv3_stream& out, uint32_t& end ) {

	out = kv3_stream ( );

	uint32_t at = start;

	out.bytes = base_at + at;
	out.byte_count = bytes;
	at += bytes;

	if ( shorts ) {

		at = align_up ( at, 2 );
		out.shorts = base_at + at;
		out.short_count = shorts;
		at += shorts * 2;

	}

	if ( ints ) {

		at = align_up ( at, 4 );
		out.ints = base_at + at;
		out.int_count = ints;
		at += ints * 4;

	}

	if ( doubles ) {

		at = align_up ( at, 8 );
		out.doubles = base_at + at;
		out.double_count = doubles;
		at += doubles * 8;

	}

	end = at;

	return at <= size;

}

uint8_t assets::stream_byte ( kv3_stream& stream ) {

	if ( stream.byte_at >= stream.byte_count ) {

		stream.failed = true;

		return 0;

	}

	return stream.bytes [ stream.byte_at++ ];

}

int32_t assets::stream_short ( kv3_stream& stream ) {

	if ( stream.short_at >= stream.short_count ) {

		stream.failed = true;

		return 0;

	}

	return static_cast < int16_t > ( read_u16 ( stream.shorts + 2 * stream.short_at++ ) );

}

uint32_t assets::stream_int ( kv3_stream& stream ) {

	if ( stream.int_at >= stream.int_count ) {

		stream.failed = true;

		return 0;

	}

	return read_u32 ( stream.ints + 4 * stream.int_at++ );

}

uint64_t assets::stream_double ( kv3_stream& stream ) {

	if ( stream.double_at >= stream.double_count ) {

		stream.failed = true;

		return 0;

	}

	return read_u64 ( stream.doubles + 8 * stream.double_at++ );

}

uint8_t assets::next_type ( kv3_reader& reader, uint8_t& flag ) {

	flag = 0;

	if ( reader.type_at >= reader.type_count ) {

		reader.failed = true;

		return 0;

	}

	uint8_t type = reader.types [ reader.type_at++ ];

	if ( type & 0x80 ) {

		type &= 0x7F;

		if ( reader.type_at < reader.type_count )
			flag = reader.types [ reader.type_at++ ];

	}

	return type;

}

int32_t assets::read_kv3_value ( kv3_reader& reader, kv3_document& document, uint8_t type, kv3_stream& source, int32_t depth ) {

	if ( depth > kv3_depth_limit || reader.failed ) {

		reader.failed = true;

		return -1;

	}

	int32_t index = document.nodes.count ( );
	kv3_node made;

	switch ( type ) {

	case 1:
		made.kind = kv3_kind::NONE;
		break;

	case 2:
		made.kind = kv3_kind::BOOLEAN;
		made.integer = stream_byte ( source );
		break;

	case 3:
	case 4:
		made.kind = kv3_kind::INTEGER;
		made.integer = static_cast < int64_t > ( stream_double ( source ) );
		break;

	case 5: {

		uint64_t bits = stream_double ( source );
		double value = 0.0;

		for ( int32_t i = 0; i < 8; i++ )
			reinterpret_cast < uint8_t* > ( &value ) [ i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

		made.kind = kv3_kind::REAL;
		made.real = value;

		break;

	}

	case 6:
		made.kind = kv3_kind::STRING;
		made.integer = static_cast < int32_t > ( stream_int ( reader.main ) );
		break;

	case 11:
		made.kind = kv3_kind::INTEGER;
		made.integer = static_cast < int32_t > ( stream_int ( source ) );
		break;

	case 12:
		made.kind = kv3_kind::INTEGER;
		made.integer = stream_int ( source );
		break;

	case 13:
	case 14:
		made.kind = kv3_kind::BOOLEAN;
		made.integer = type == 13 ? 1 : 0;
		break;

	case 15:
	case 16:
	case 26:
	case 27:
		made.kind = kv3_kind::INTEGER;
		made.integer = type == 16 || type == 27 ? 1 : 0;
		break;

	case 17:
	case 18:
		made.kind = kv3_kind::REAL;
		made.real = type == 18 ? 1.0 : 0.0;
		break;

	case 19: {

		uint32_t bits = stream_int ( source );
		float value = 0.0f;

		for ( int32_t i = 0; i < 4; i++ )
			reinterpret_cast < uint8_t* > ( &value ) [ i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

		made.kind = kv3_kind::REAL;
		made.real = value;

		break;

	}

	case 20:
		made.kind = kv3_kind::INTEGER;
		made.integer = stream_short ( source );
		break;

	case 21:
		made.kind = kv3_kind::INTEGER;
		made.integer = stream_short ( source ) & 0xFFFF;
		break;

	case 22:
		made.kind = kv3_kind::INTEGER;
		made.integer = static_cast < int8_t > ( stream_byte ( source ) );
		break;

	case 23:
		made.kind = kv3_kind::INTEGER;
		made.integer = stream_byte ( source );
		break;

	case 7:
		made.kind = kv3_kind::BLOB;
		made.integer = reader.blob_at++;
		break;

	case 8:
	case 9:
	case 10:
	case 24:
	case 25:
		break;

	default:
		reader.failed = true;
		document.error_type = type;
		document.error_at = reader.type_at;
		return -1;

	}

	made.type = type;
	document.nodes.push ( made );

	if ( type != 8 && type != 9 && type != 10 && type != 24 && type != 25 )
		return index;

	base::list < int32_t > children;

	if ( type == 9 ) {

		if ( !reader.inline_counts && reader.count_at >= reader.count_total ) {

			reader.failed = true;

			return -1;

		}

		uint32_t members = reader.inline_counts ? stream_int ( reader.main ) : read_u32 ( reader.counts + 4 * reader.count_at++ );

		for ( uint32_t m = 0; m < members && !reader.failed; m++ ) {

			int32_t key = static_cast < int32_t > ( stream_int ( reader.main ) );
			uint8_t flag = 0;
			uint8_t member_type = next_type ( reader, flag );
			int32_t child = read_kv3_value ( reader, document, member_type, reader.main, depth + 1 );

			if ( child < 0 )
				return -1;

			document.nodes [ static_cast < size_t > ( child ) ].key = key;
			document.nodes [ static_cast < size_t > ( child ) ].flag = flag;
			children.push ( child );

		}

		document.nodes [ static_cast < size_t > ( index ) ].kind = kv3_kind::OBJECT;

	} else {

		uint32_t length = 0;
		uint8_t flag = 0;
		uint8_t element_type = 0;
		bool typed = type != 8;

		if ( type == 8 || type == 10 )
			length = stream_int ( reader.main );

		if ( typed )
			element_type = next_type ( reader, flag );

		if ( type == 24 || type == 25 )
			length = stream_byte ( reader.main );

		kv3_stream& from = type == 25 ? reader.side : reader.main;

		for ( uint32_t e = 0; e < length && !reader.failed; e++ ) {

			uint8_t this_type = element_type;

			if ( !typed )
				this_type = next_type ( reader, flag );

			int32_t child = read_kv3_value ( reader, document, this_type, from, depth + 1 );

			if ( child < 0 )
				return -1;

			document.nodes [ static_cast < size_t > ( child ) ].flag = flag;
			children.push ( child );

		}

		document.nodes [ static_cast < size_t > ( index ) ].kind = kv3_kind::ARRAY;
		document.nodes [ static_cast < size_t > ( index ) ].element = element_type;

	}

	document.nodes [ static_cast < size_t > ( index ) ].first = document.links.count ( );
	document.nodes [ static_cast < size_t > ( index ) ].count = children.count ( );

	for ( int32_t child : children )
		document.links.push ( child );

	if ( reader.main.failed || reader.side.failed )
		reader.failed = true;

	return reader.failed ? -1 : index;

}

bool assets::parse_kv3 ( const uint8_t* data, uint64_t size, kv3_document& out ) {

	kv3_header header;

	out = kv3_document ( );

	if ( !read_kv3_header ( data, size, header ) )
		return false;

	if ( header.version < 5 )
		return parse_kv3_single ( data, size, header, out );

	if ( header.compression == 0 ) {

		header.first_packed = header.first_plain;
		header.second_packed = header.second_plain;

	}

	if ( kv3_header_v5 + static_cast < uint64_t > ( header.first_packed ) + header.second_packed > size )
		return false;

	if ( !unpack_kv3_buffer ( data + kv3_header_v5, header.first_packed, header.compression, header.first_plain, out.first ) )
		return false;

	if ( !unpack_kv3_buffer ( data + kv3_header_v5 + header.first_packed, header.second_packed, header.compression, header.second_plain, out.second ) )
		return false;

	kv3_reader reader;
	uint32_t side_end = 0;
	uint32_t main_end = 0;
	uint32_t counts_bytes = header.objects * 4;

	if ( !layout_stream ( out.first.data ( ), static_cast < uint32_t > ( out.first.count ( ) ), 0, header.bytes_one, header.shorts_one, header.ints_one, header.doubles_one, reader.side, side_end ) )
		return false;

	if ( counts_bytes > static_cast < uint32_t > ( out.second.count ( ) ) || !layout_stream ( out.second.data ( ), static_cast < uint32_t > ( out.second.count ( ) ), counts_bytes, header.bytes_two, header.shorts_two, header.ints_two, header.doubles_two, reader.main, main_end ) )
		return false;

	if ( main_end + header.types > static_cast < uint32_t > ( out.second.count ( ) ) )
		return false;

	reader.counts = out.second.data ( );
	reader.count_total = header.objects;
	reader.types = out.second.data ( ) + main_end;
	reader.type_count = header.types;

	uint32_t string_count = stream_int ( reader.side );

	for ( uint32_t s = 0; s < string_count && !reader.side.failed; s++ ) {

		base::writer text;
		bool ended = false;

		while ( reader.side.byte_at < reader.side.byte_count ) {

			uint8_t c = reader.side.bytes [ reader.side.byte_at++ ];

			if ( !c ) {

				ended = true;

				break;

			}

			text.add ( static_cast < wchar_t > ( c ) );

		}

		if ( !ended )
			return false;

		out.strings.push ( base::text ( text.text ( ) ) );

	}

	uint8_t flag = 0;
	uint8_t root_type = next_type ( reader, flag );

	if ( read_kv3_value ( reader, out, root_type, reader.main, 0 ) != 0 || reader.failed )
		return false;

	out.nodes [ 0 ].flag = flag;

	if ( header.block_count )
		read_kv3_blobs ( data, size, header, out.second, kv3_header_v5 + static_cast < uint64_t > ( header.first_packed ) + header.second_packed, out );

	return true;

}

bool assets::read_kv3_blobs ( const uint8_t* data, uint64_t size, const kv3_header& header, const base::list < uint8_t >& table, uint64_t blob_at, kv3_document& out ) {

	out.blobs.clear ( );

	int32_t trailer = -1;

	for ( int32_t i = table.count ( ) - 4; i >= 0; i-- ) {

		if ( read_u32 ( table.data ( ) + i ) == kv3_end_marker ) {

			trailer = i;

			break;

		}

	}

	uint64_t sizes_bytes = static_cast < uint64_t > ( header.block_count ) * 4;

	if ( trailer < 0 || static_cast < uint64_t > ( trailer ) < sizes_bytes || header.block_total > ( 1u << 30 ) )
		return false;

	const uint8_t* sizes = table.data ( ) + trailer - sizes_bytes;
	base::list < uint8_t > joined;

	joined.resize_raw ( header.block_total );

	if ( header.compression == 0 ) {

		if ( blob_at + header.block_total > size )
			return false;

		for ( uint32_t i = 0; i < header.block_total; i++ )
			joined [ i ] = data [ blob_at + i ];

	} else if ( header.compression == 1 ) {

		const uint8_t* chunks = table.data ( ) + trailer + 4;
		int32_t chunk_count = ( table.count ( ) - trailer - 4 ) / 2;
		uint32_t frame = header.frame_size ? header.frame_size : 16384;
		uint64_t put = 0;
		uint64_t at = blob_at;
		int32_t chunk = 0;

		for ( uint32_t b = 0; b < header.block_count; b++ ) {

			uint64_t remaining = read_u32 ( sizes + b * 4 );

			while ( remaining > 0 ) {

				if ( chunk >= chunk_count )
					return false;

				uint64_t packed = read_u16 ( chunks + chunk * 2 );
				uint64_t piece = remaining < frame ? remaining : frame;
				uint64_t written = 0;

				if ( at + packed > size || !lz4_chain ( data + at, packed, joined.data ( ), put, put + piece, written ) || written != put + piece )
					return false;

				put += piece;
				at += packed;
				remaining -= piece;
				chunk++;

			}

		}

	} else if ( header.compression == 2 ) {

		if ( blob_at >= size )
			return false;

		base::list < uint8_t > unpacked;

		if ( !base::zstd_decompress ( data + blob_at, size - blob_at, unpacked, header.block_total ) || static_cast < uint64_t > ( unpacked.count ( ) ) < header.block_total )
			return false;

		for ( uint32_t i = 0; i < header.block_total; i++ )
			joined [ i ] = unpacked [ i ];

	} else
		return false;

	uint64_t start = 0;

	for ( uint32_t b = 0; b < header.block_count; b++ ) {

		uint64_t length = read_u32 ( sizes + b * 4 );
		base::list < uint8_t >& blob = out.blobs.emplace ( );

		if ( start + length > header.block_total )
			return false;

		blob.resize_raw ( static_cast < size_t > ( length ) );

		for ( uint64_t i = 0; i < length; i++ )
			blob [ static_cast < size_t > ( i ) ] = joined [ static_cast < size_t > ( start + i ) ];

		start += length;

	}

	return true;

}

const base::list < uint8_t >* assets::kv3_blob ( const kv3_document& document, int32_t node, const wchar_t* key ) {

	int32_t child = key ? kv3_child ( document, node, key ) : node;

	if ( child < 0 || document.nodes [ static_cast < size_t > ( child ) ].kind != kv3_kind::BLOB )
		return nullptr;

	int64_t index = document.nodes [ static_cast < size_t > ( child ) ].integer;

	return index >= 0 && index < document.blobs.count ( ) ? &document.blobs [ static_cast < size_t > ( index ) ] : nullptr;

}

bool assets::parse_kv3_single ( const uint8_t* data, uint64_t size, const kv3_header& header, kv3_document& out ) {

	if ( header.header_size + static_cast < uint64_t > ( header.packed_total ) > size && header.compression != 0 )
		return false;

	uint32_t plain = header.plain_total;
	uint64_t packed = header.compression == 0 ? plain : header.packed_total;

	if ( header.header_size + packed > size )
		return false;

	if ( !unpack_kv3_buffer ( data + header.header_size, packed, header.compression, plain, out.first ) )
		return false;

	kv3_reader reader;
	uint32_t end = 0;
	uint32_t total = static_cast < uint32_t > ( base::min ( out.first.count ( ), static_cast < int32_t > ( header.plain_total ) ) );

	if ( !layout_stream ( out.first.data ( ), total, 0, header.bytes_one, header.shorts_one, header.ints_one, header.doubles_one, reader.main, end ) )
		return false;

	reader.inline_counts = true;

	uint32_t string_count = stream_int ( reader.main );

	end = align_up ( end, 8 );

	uint32_t at = end;

	for ( uint32_t s = 0; s < string_count; s++ ) {

		base::writer text;

		while ( at < total && out.first [ static_cast < size_t > ( at ) ] )
			text.add ( static_cast < wchar_t > ( out.first [ static_cast < size_t > ( at++ ) ] ) );

		if ( at >= total )
			return false;

		at++;
		out.strings.push ( base::text ( text.text ( ) ) );

	}

	uint32_t used = at - end;

	if ( used > header.types || at + ( header.types - used ) > total )
		return false;

	reader.types = out.first.data ( ) + at;
	reader.type_count = header.types - used;
	reader.side = reader.main;

	uint8_t flag = 0;
	uint8_t root_type = next_type ( reader, flag );

	if ( read_kv3_value ( reader, out, root_type, reader.main, 0 ) != 0 || reader.failed )
		return false;

	out.nodes [ 0 ].flag = flag;

	if ( header.block_count && header.compression != 2 )
		read_kv3_blobs ( data, size, header, out.first, header.header_size + packed, out );

	return true;

}

void assets::format_kv3 ( const kv3_document& document, int32_t node, int32_t depth, base::list < wchar_t >& out, int32_t limit ) {

	if ( node < 0 || node >= document.nodes.count ( ) || out.count ( ) > limit || depth > kv3_depth_limit )
		return;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( node ) ];
	base::writer line;

	for ( int32_t i = 0; i < depth; i++ )
		line.add ( L"  " );

	if ( item.key >= 0 )
		line.add ( kv3_key ( document, node ) ).add ( L" = " );

	if ( item.kind == kv3_kind::OBJECT )
		line.add ( L"{" );
	else
		kv3_value_text ( document, node, line );

	for ( const wchar_t* at = line.text ( ); *at; at++ )
		out.push ( *at );

	out.push ( L'\n' );

	for ( int32_t i = 0; i < item.count; i++ )
		format_kv3 ( document, document.links [ static_cast < size_t > ( item.first + i ) ], depth + 1, out, limit );

	if ( item.kind == kv3_kind::OBJECT ) {

		for ( int32_t i = 0; i < depth; i++ ) {

			out.push ( L' ' );
			out.push ( L' ' );

		}

		out.push ( L'}' );
		out.push ( L'\n' );

	}

}

void assets::kv3_value_text ( const kv3_document& document, int32_t node, base::writer& out ) {

	if ( node < 0 || node >= document.nodes.count ( ) )
		return;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind == kv3_kind::OBJECT )
		out.add ( L"{ " ).number ( item.count ).add ( item.count == 1 ? L" member }" : L" members }" );
	else if ( item.kind == kv3_kind::ARRAY )
		out.add ( L"[ " ).number ( item.count ).add ( L" ]" );
	else if ( item.kind == kv3_kind::STRING ) {

		const wchar_t* text = kv3_string ( document, node, nullptr );
		int32_t written = 0;

		out.add ( L"\"" );

		for ( const wchar_t* at = text ? text : L""; *at && written < kv3_string_shown; at++, written++ ) {

			if ( *at == L'\n' )
				out.add ( L"\\n" );
			else if ( *at == L'\r' )
				out.add ( L"\\r" );
			else if ( *at == L'\t' )
				out.add ( L"\\t" );
			else if ( *at == L'"' )
				out.add ( L"\\\"" );
			else
				out.add ( *at );

		}

		out.add ( written >= kv3_string_shown ? L"\x2026\"" : L"\"" );

	} else if ( item.kind == kv3_kind::REAL )
		out.fixed ( item.real, 4 );
	else if ( item.kind == kv3_kind::BOOLEAN )
		out.add ( item.integer ? L"true" : L"false" );
	else if ( item.kind == kv3_kind::INTEGER )
		out.number ( item.integer );
	else if ( item.kind == kv3_kind::BLOB )
		out.add ( L"binary block " ).number ( item.integer );
	else
		out.add ( L"null" );

}

const wchar_t* assets::kv3_key ( const kv3_document& document, int32_t node ) {

	if ( node < 0 || node >= document.nodes.count ( ) )
		return L"";

	int32_t key = document.nodes [ static_cast < size_t > ( node ) ].key;

	return key >= 0 && key < document.strings.count ( ) ? document.strings [ static_cast < size_t > ( key ) ].get ( ) : L"";

}

int32_t assets::kv3_child ( const kv3_document& document, int32_t node, const wchar_t* key ) {

	if ( node < 0 || node >= document.nodes.count ( ) )
		return -1;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( node ) ];

	for ( int32_t i = 0; i < item.count; i++ ) {

		int32_t child = document.links [ static_cast < size_t > ( item.first + i ) ];

		if ( base::same_text ( kv3_key ( document, child ), key ) )
			return child;

	}

	return -1;

}

int32_t assets::kv3_element ( const kv3_document& document, int32_t node, int32_t index ) {

	if ( node < 0 || node >= document.nodes.count ( ) )
		return -1;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( node ) ];

	return index >= 0 && index < item.count ? document.links [ static_cast < size_t > ( item.first + index ) ] : -1;

}

int32_t assets::kv3_count ( const kv3_document& document, int32_t node ) {

	if ( node < 0 || node >= document.nodes.count ( ) )
		return 0;

	return document.nodes [ static_cast < size_t > ( node ) ].count;

}

int64_t assets::kv3_integer ( const kv3_document& document, int32_t node, const wchar_t* key, int64_t fallback ) {

	int32_t child = key ? kv3_child ( document, node, key ) : node;

	if ( child < 0 )
		return fallback;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( child ) ];

	return item.kind == kv3_kind::REAL ? static_cast < int64_t > ( item.real ) : item.integer;

}

double assets::kv3_real ( const kv3_document& document, int32_t node, const wchar_t* key, double fallback ) {

	int32_t child = key ? kv3_child ( document, node, key ) : node;

	if ( child < 0 )
		return fallback;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( child ) ];

	return item.kind == kv3_kind::REAL ? item.real : static_cast < double > ( item.integer );

}

const wchar_t* assets::kv3_string ( const kv3_document& document, int32_t node, const wchar_t* key ) {

	int32_t child = key ? kv3_child ( document, node, key ) : node;

	if ( child < 0 )
		return L"";

	const kv3_node& item = document.nodes [ static_cast < size_t > ( child ) ];

	if ( item.kind != kv3_kind::STRING || item.integer < 0 || item.integer >= document.strings.count ( ) )
		return L"";

	return document.strings [ static_cast < size_t > ( item.integer ) ].get ( );

}