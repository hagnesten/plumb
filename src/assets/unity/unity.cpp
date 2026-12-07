#include "assets/unity/unity.h"
#include "assets/vpk/vpk.h"
#include "base/writer/writer.h"

uint32_t assets::read_u32_be ( const uint8_t* data ) {

	return read_u32_big ( data );

}

uint64_t assets::read_u64_be ( const uint8_t* data ) {

	return ( static_cast < uint64_t > ( read_u32_big ( data ) ) << 32 ) | read_u32_big ( data + 4 );

}

bool assets::lz4_block ( const uint8_t* in, uint64_t size, uint8_t* out, uint64_t out_size ) {

	uint64_t written = 0;

	return lz4_chain ( in, size, out, 0, out_size, written ) && written == out_size;

}

bool assets::lz4_chain ( const uint8_t* in, uint64_t size, uint8_t* out, uint64_t start, uint64_t out_size, uint64_t& written ) {

	uint64_t at = 0;
	uint64_t put = start;

	written = start;

	while ( at < size ) {

		uint32_t token = in [ at++ ];
		uint64_t literals = token >> 4;

		if ( literals == 15 ) {

			uint32_t extra = 255;

			while ( extra == 255 && at < size ) {

				extra = in [ at++ ];
				literals += extra;

			}

		}

		if ( at + literals > size || put + literals > out_size )
			return false;

		for ( uint64_t i = 0; i < literals; i++ )
			out [ put++ ] = in [ at++ ];

		if ( at >= size )
			break;

		if ( at + 2 > size )
			return false;

		uint64_t offset = in [ at ] | ( static_cast < uint64_t > ( in [ at + 1 ] ) << 8 );
		uint64_t length = token & 15;

		at += 2;

		if ( length == 15 ) {

			uint32_t extra = 255;

			while ( extra == 255 && at < size ) {

				extra = in [ at++ ];
				length += extra;

			}

		}

		length += 4;

		if ( !offset || offset > put || put + length > out_size )
			return false;

		for ( uint64_t i = 0; i < length; i++ ) {

			out [ put ] = out [ put - offset ];
			put++;

		}

	}

	written = put;

	return true;

}

bool assets::unpack_blocks ( const uint8_t* in, uint64_t size, int32_t method, uint64_t out_size, base::list < uint8_t >& out ) {

	uint64_t base_at = static_cast < uint64_t > ( out.count ( ) );

	if ( method == 0 ) {

		if ( size < out_size )
			return false;

		for ( uint64_t i = 0; i < out_size; i++ )
			out.push ( in [ i ] );

		return true;

	}

	if ( method != 2 && method != 3 )
		return false;

	out.resize_raw ( static_cast < size_t > ( base_at + out_size ) );

	return lz4_block ( in, size, out.data ( ) + base_at, out_size );

}

const wchar_t* assets::unity_class_name ( int32_t id ) {

	switch ( id ) {

	case 1:
		return L"GameObject";

	case 4:
		return L"Transform";

	case 21:
		return L"Material";

	case 28:
		return L"Texture2D";

	case 43:
		return L"Mesh";

	case 48:
		return L"Shader";

	case 49:
		return L"TextAsset";

	case 83:
		return L"AudioClip";

	case 114:
		return L"MonoBehaviour";

	}

	return L"Object";

}

bool assets::open_unity ( const uint8_t* data, uint64_t size, asset_archive& out ) {

	const char magic [ 8 ] = { 'U', 'n', 'i', 't', 'y', 'F', 'S', 0 };

	if ( size < 64 )
		return false;

	for ( int32_t i = 0; i < 8; i++ ) {

		if ( data [ i ] != static_cast < uint8_t > ( magic [ i ] ) ) {

			return open_serialized ( data, size, -1, L"", out );

		}

	}

	uint64_t at = 8;
	uint32_t version = read_u32_be ( data + at );
	base::text text;

	at += 4;

	if ( !read_c_string ( data, size, at, text ) || !read_c_string ( data, size, at, text ) || at + 20 > size )
		return false;

	uint32_t info_packed = read_u32_be ( data + at + 8 );
	uint32_t info_plain = read_u32_be ( data + at + 12 );
	uint32_t flags = read_u32_be ( data + at + 16 );

	at += 20;

	if ( version >= 7 )
		at = ( at + 15 ) & ~15ull;

	uint64_t info_at = ( flags & 0x80 ) ? size - info_packed : at;

	if ( info_at + info_packed > size || info_plain > 16777216 )
		return false;

	base::list < uint8_t > info;

	if ( !unpack_blocks ( data + info_at, info_packed, static_cast < int32_t > ( flags & 0x3F ), info_plain, info ) )
		return false;

	if ( !( flags & 0x80 ) )
		at += info_packed;

	if ( info.count ( ) < 20 )
		return false;

	uint32_t blocks = read_u32_be ( info.data ( ) + 16 );
	uint64_t cursor = 20;
	uint64_t data_at = at;
	base::list < uint8_t >& plain = out.parts.emplace ( );

	if ( blocks > 1000000 || cursor + static_cast < uint64_t > ( blocks ) * 10 > static_cast < uint64_t > ( info.count ( ) ) )
		return false;

	for ( uint32_t b = 0; b < blocks; b++ ) {

		uint32_t block_plain = read_u32_be ( info.data ( ) + cursor );
		uint32_t block_packed = read_u32_be ( info.data ( ) + cursor + 4 );
		uint32_t block_flags = static_cast < uint32_t > ( info [ static_cast < size_t > ( cursor + 8 ) ] ) << 8 | info [ static_cast < size_t > ( cursor + 9 ) ];

		cursor += 10;

		if ( data_at + block_packed > size || !unpack_blocks ( data + data_at, block_packed, static_cast < int32_t > ( block_flags & 0x3F ), block_plain, plain ) ) {

			out.note.set ( L"This bundle uses a compression Plumb does not read (LZMA)." );

			return false;

		}

		data_at += block_packed;

	}

	if ( cursor + 4 > static_cast < uint64_t > ( info.count ( ) ) )
		return false;

	uint32_t nodes = read_u32_be ( info.data ( ) + cursor );

	cursor += 4;
	out.format = archive_format::UNITY_BUNDLE;
	out.note.set ( base::writer ( ).add ( L"format " ).number ( static_cast < int32_t > ( version ) ).text ( ) );

	for ( uint32_t n = 0; n < nodes; n++ ) {

		if ( cursor + 20 > static_cast < uint64_t > ( info.count ( ) ) )
			return false;

		asset_entry& entry = out.entries.emplace ( );
		base::text name;

		entry.offset = read_u64_be ( info.data ( ) + cursor );
		entry.size = read_u64_be ( info.data ( ) + cursor + 8 );
		cursor += 20;

		if ( !read_c_string ( info.data ( ), static_cast < uint64_t > ( info.count ( ) ), cursor, name ) )
			return false;

		entry.path.set ( name.get ( ) );
		entry.packed = entry.size;
		entry.part = -1;

	}

	int32_t listed = out.entries.count ( );

	for ( int32_t n = 0; n < listed; n++ ) {

		asset_entry node = out.entries [ static_cast < size_t > ( n ) ];

		if ( node.offset + node.size > static_cast < uint64_t > ( plain.count ( ) ) || assets::ends_with_folded ( node.path.get ( ), L".ress" ) || assets::ends_with_folded ( node.path.get ( ), L".resource" ) )
			continue;

		asset_archive inner;

		if ( open_serialized ( plain.data ( ) + node.offset, node.size, n, node.path.get ( ), inner ) ) {

			for ( asset_entry& item : inner.entries )
				out.entries.push ( item );

		}

	}

	return true;

}

bool assets::open_serialized ( const uint8_t* data, uint64_t size, int32_t node, const wchar_t* label, asset_archive& out ) {

	if ( size < 48 )
		return false;

	uint32_t metadata = read_u32_be ( data );
	uint32_t file_size = read_u32_be ( data + 4 );
	uint32_t version = read_u32_be ( data + 8 );
	uint64_t data_offset = read_u32_be ( data + 12 );
	uint64_t at = 16;

	if ( version < 17 || version > 21 || file_size > size + 1 || metadata > size || data_offset > size )
		return false;

	bool big = data [ at ] != 0;

	at += 4;

	if ( version >= 22 ) {

		if ( size < 48 )
			return false;

		at = 20 + 4 + 8 + 8 + 8;
		data_offset = read_u64_be ( data + 32 );

	}

	if ( big )
		return false;

	base::text unity;

	if ( !read_c_string ( data, size, at, unity ) || at + 5 > size )
		return false;

	at += 4;

	bool type_tree = data [ at++ ] != 0;
	int32_t types = static_cast < int32_t > ( read_u32 ( data + at ) );

	at += 4;

	if ( types < 0 || types > 4096 )
		return false;

	base::list < int32_t > classes;

	for ( int32_t t = 0; t < types; t++ ) {

		if ( at + 4 > size )
			return false;

		int32_t class_id = static_cast < int32_t > ( read_u32 ( data + at ) );

		at += 4 + 1 + 2;

		if ( class_id == 114 )
			at += 16;

		at += 16;

		if ( type_tree ) {

			if ( at + 8 > size )
				return false;

			uint32_t node_count = read_u32 ( data + at );
			uint32_t string_size = read_u32 ( data + at + 4 );

			at += 8 + static_cast < uint64_t > ( node_count ) * ( version >= 19 ? 32 : 24 ) + string_size;

		}

		classes.push ( class_id );

	}

	if ( at + 4 > size )
		return false;

	int32_t objects = static_cast < int32_t > ( read_u32 ( data + at ) );

	at += 4;

	if ( objects < 0 || objects > 4000000 )
		return false;

	if ( out.format == archive_format::NONE )
		out.format = archive_format::UNITY_SERIALIZED;

	for ( int32_t o = 0; o < objects; o++ ) {

		at = ( at + 3 ) & ~3ull;

		if ( at + 8 + ( version >= 22 ? 8 : 4 ) + 4 + 4 > size )
			return false;

		uint64_t path_id = read_u64 ( data + at );

		at += 8;

		uint64_t start = version >= 22 ? read_u64 ( data + at ) : read_u32 ( data + at );

		at += version >= 22 ? 8 : 4;

		uint32_t length = read_u32 ( data + at );
		int32_t type_index = static_cast < int32_t > ( read_u32 ( data + at + 4 ) );

		at += 8;

		if ( type_index < 0 || type_index >= classes.count ( ) )
			return false;

		int32_t class_id = classes [ static_cast < size_t > ( type_index ) ];
		asset_entry& entry = out.entries.emplace ( );
		base::writer path;

		path.add ( label ).add ( L"/" ).add ( unity_class_name ( class_id ) ).add ( L"_" ).number ( static_cast < int64_t > ( path_id ) );
		entry.path.set ( path.text ( ) );
		entry.offset = data_offset + start;
		entry.size = length;
		entry.packed = length;
		entry.extra = static_cast < uint64_t > ( class_id );
		entry.part = node;
		entry.kind = class_id == unity_class_texture ? asset_kind::TEXTURE : ( class_id == unity_class_mesh ? asset_kind::MESH : ( class_id == unity_class_audio ? asset_kind::SOUND : ( class_id == unity_class_text ? asset_kind::TEXT : asset_kind::OTHER ) ) );

	}

	return !out.entries.empty ( );

}

bool assets::extract_unity ( const asset_archive& archive, const asset_entry& entry, base::list < uint8_t >& out ) {

	const uint8_t* source = nullptr;
	uint64_t room = 0;
	uint64_t base_offset = 0;

	if ( archive.format == archive_format::UNITY_BUNDLE ) {

		if ( archive.parts.empty ( ) )
			return false;

		source = archive.parts [ 0 ].data ( );
		room = static_cast < uint64_t > ( archive.parts [ 0 ].count ( ) );

		if ( entry.part >= 0 && entry.part < archive.entries.count ( ) )
			base_offset = archive.entries [ static_cast < size_t > ( entry.part ) ].offset;

	} else {

		source = main_bytes ( archive, room );

	}

	if ( entry.part < 0 && archive.format == archive_format::UNITY_BUNDLE )
		base_offset = 0;

	uint64_t start = entry.offset + ( archive.format == archive_format::UNITY_BUNDLE && entry.part >= 0 ? base_offset : 0 );

	if ( start + entry.size > room )
		return false;

	uint64_t skip = 0;

	if ( entry.extra == static_cast < uint64_t > ( unity_class_text ) && entry.size >= 8 ) {

		uint32_t name_length = read_u32 ( source + start );
		uint64_t body = 4 + ( ( static_cast < uint64_t > ( name_length ) + 3 ) & ~3ull );

		if ( body + 4 <= entry.size ) {

			uint32_t text_length = read_u32 ( source + start + body );

			if ( body + 4 + text_length <= entry.size ) {

				for ( uint32_t i = 0; i < text_length; i++ )
					out.push ( source [ start + body + 4 + i ] );

				return true;

			}

		}

	}

	for ( uint64_t i = skip; i < entry.size; i++ )
		out.push ( source [ start + i ] );

	return true;

}