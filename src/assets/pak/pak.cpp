#include "assets/pak/pak.h"
#include "base/inflate/inflate.h"

bool assets::read_fstring ( const uint8_t* data, uint64_t size, uint64_t& at, base::text& out ) {

	if ( at + 4 > size )
		return false;

	int32_t length = static_cast < int32_t > ( read_u32 ( data + at ) );

	at += 4;

	if ( length == 0 ) {

		out.set ( L"" );

		return true;

	}

	if ( length < 0 ) {

		uint64_t bytes = static_cast < uint64_t > ( -length ) * 2;

		if ( at + bytes > size )
			return false;

		base::writer made;

		for ( uint64_t i = 0; i + 2 <= bytes - 2; i += 2 )
			made.add ( static_cast < wchar_t > ( read_u16 ( data + at + i ) ) );

		out.set ( made.text ( ) );
		at += bytes;

		return true;

	}

	if ( at + static_cast < uint64_t > ( length ) > size || length > 4096 )
		return false;

	widen_ascii ( reinterpret_cast < const char* > ( data + at ), length - 1, out );
	at += static_cast < uint64_t > ( length );

	return true;

}

uint64_t assets::pak_entry_header ( int32_t version, uint32_t compression, uint32_t blocks ) {

	uint64_t length = 8 + 8 + 8 + 4 + 20;

	if ( compression )
		length += 4 + static_cast < uint64_t > ( blocks ) * 16;

	length += 1;

	if ( version >= 3 )
		length += 4;

	return length;

}

bool assets::open_pak ( const uint8_t* data, uint64_t size, asset_archive& out ) {

	if ( size < pak_footer + 16 )
		return false;

	const uint8_t* footer = data + size - pak_footer;

	if ( read_u32 ( footer ) != pak_magic )
		return false;

	int32_t version = static_cast < int32_t > ( read_u32 ( footer + 4 ) );
	uint64_t index_offset = read_u64 ( footer + 8 );
	uint64_t index_size = read_u64 ( footer + 16 );

	if ( version < 3 || version > 4 || index_offset + index_size > size - pak_footer )
		return false;

	uint64_t at = index_offset;
	uint64_t end = index_offset + index_size;
	base::text mount;

	if ( !read_fstring ( data, end, at, mount ) || at + 4 > end )
		return false;

	uint32_t count = read_u32 ( data + at );

	at += 4;
	out.format = archive_format::PAK;
	out.note.set ( base::writer ( ).add ( L"version " ).number ( version ).text ( ) );

	for ( uint32_t i = 0; i < count; i++ ) {

		base::text name;

		if ( !read_fstring ( data, end, at, name ) || at + 8 + 8 + 8 + 4 + 20 > end )
			return false;

		asset_entry& entry = out.entries.emplace ( );
		uint32_t compression = read_u32 ( data + at + 24 );
		uint32_t blocks = 0;

		entry.path.set ( name.get ( ) );
		entry.offset = read_u64 ( data + at );
		entry.packed = read_u64 ( data + at + 8 );
		entry.size = read_u64 ( data + at + 16 );
		entry.method = compression == 0 ? pack_method::STORED : ( compression == 1 ? pack_method::ZLIB : pack_method::UNSUPPORTED );
		entry.extra = compression;
		at += 8 + 8 + 8 + 4 + 20;

		if ( compression ) {

			if ( at + 4 > end )
				return false;

			blocks = read_u32 ( data + at );
			at += 4;

			if ( at + static_cast < uint64_t > ( blocks ) * 16 > end )
				return false;

			for ( uint32_t k = 0; k < blocks * 2; k++ )
				entry.blocks.push ( read_u64 ( data + at + k * 8 ) );

			at += static_cast < uint64_t > ( blocks ) * 16;

		}

		if ( at + 5 > end )
			return false;

		entry.part = static_cast < int32_t > ( read_u32 ( data + at + 1 ) );
		at += 1 + 4;

	}

	return !out.entries.empty ( );

}

bool assets::extract_pak ( const asset_archive& archive, const asset_entry& entry, base::list < uint8_t >& out ) {

	const uint8_t* data = archive.data.data ( );
	uint64_t size = static_cast < uint64_t > ( archive.data.count ( ) );
	uint32_t blocks = static_cast < uint32_t > ( entry.blocks.count ( ) / 2 );
	uint64_t header = pak_entry_header ( 3, static_cast < uint32_t > ( entry.extra ), blocks );
	uint64_t start = entry.offset + header;

	if ( entry.method == pack_method::STORED ) {

		if ( start + entry.size > size )
			return false;

		for ( uint64_t i = 0; i < entry.size; i++ )
			out.push ( data [ start + i ] );

		return true;

	}

	if ( entry.method != pack_method::ZLIB )
		return false;

	for ( uint32_t b = 0; b < blocks; b++ ) {

		uint64_t from = entry.blocks [ static_cast < size_t > ( b * 2 ) ];
		uint64_t to = entry.blocks [ static_cast < size_t > ( b * 2 + 1 ) ];

		if ( to < from || to > size )
			return false;

		base::list < uint8_t > piece;
		uint64_t block_plain = entry.part > 0 ? static_cast < uint64_t > ( entry.part ) : entry.size;
		uint64_t done = static_cast < uint64_t > ( out.count ( ) );

		if ( block_plain > entry.size - done )
			block_plain = entry.size - done;

		if ( !base::inflate_zlib ( data + from, to - from, piece, block_plain ) )
			return false;

		for ( uint8_t b : piece )
			out.push ( b );

	}

	return true;

}