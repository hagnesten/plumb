#include "assets/vpk/vpk.h"
#include "base/writer/writer.h"

bool assets::read_c_string ( const uint8_t* data, uint64_t size, uint64_t& at, base::text& out ) {

	uint64_t end = at;

	while ( end < size && data [ end ] )
		end++;

	if ( end >= size )
		return false;

	widen_ascii ( reinterpret_cast < const char* > ( data + at ), static_cast < int32_t > ( end - at ), out );
	at = end + 1;

	return true;

}

bool assets::open_vpk ( const uint8_t* data, uint64_t size, asset_archive& out ) {

	if ( size < 12 || read_u32 ( data ) != vpk_signature )
		return false;

	uint32_t version = read_u32 ( data + 4 );
	uint32_t tree = read_u32 ( data + 8 );
	uint64_t header = version == 2 ? 28 : 12;

	if ( ( version != 1 && version != 2 ) || header + tree > size )
		return false;

	uint64_t at = header;
	uint64_t end = header + tree;

	out.format = archive_format::VPK;

	while ( at < end ) {

		base::text extension;

		if ( !read_c_string ( data, end, at, extension ) || extension.empty ( ) )
			break;

		while ( at < end ) {

			base::text folder;

			if ( !read_c_string ( data, end, at, folder ) || folder.empty ( ) )
				break;

			while ( at < end ) {

				base::text name;

				if ( !read_c_string ( data, end, at, name ) || name.empty ( ) )
					break;

				if ( at + 18 > end )
					return !out.entries.empty ( );

				asset_entry& entry = out.entries.emplace ( );
				uint32_t preload = read_u16 ( data + at + 4 );
				uint32_t archive = read_u16 ( data + at + 6 );
				base::writer path;

				if ( !( folder.size ( ) == 1 && folder.get ( ) [ 0 ] == L' ' ) )
					path.add ( folder.get ( ) ).add ( L"/" );

				path.add ( name.get ( ) ).add ( L"." ).add ( extension.get ( ) );
				entry.path.set ( path.text ( ) );
				entry.extra = read_u32 ( data + at );
				entry.part = archive == static_cast < uint32_t > ( vpk_inline_archive ) ? -1 : static_cast < int32_t > ( archive );
				entry.offset = read_u32 ( data + at + 8 ) + ( entry.part < 0 ? end : 0 );
				entry.packed = read_u32 ( data + at + 12 );
				entry.size = entry.packed + preload;
				at += 18;

				if ( at + preload > end )
					return false;

				for ( uint32_t i = 0; i < preload; i++ )
					entry.preload.push ( data [ at + i ] );

				at += preload;

			}

		}

	}

	if ( version == 2 && size >= 28 ) {

		uint64_t chunks_at = end + read_u32 ( data + 12 );
		uint64_t chunks_size = read_u32 ( data + 16 );

		for ( uint64_t c = chunks_at; c + vpk_chunk_record <= chunks_at + chunks_size && c + vpk_chunk_record <= size; c += vpk_chunk_record ) {

			archive_chunk& chunk = out.chunks.emplace ( );

			chunk.part = static_cast < int32_t > ( read_u32 ( data + c ) );
			chunk.offset = read_u32 ( data + c + 4 );
			chunk.size = read_u32 ( data + c + 8 );

			for ( int32_t k = 0; k < 16; k++ )
				chunk.md5 [ k ] = data [ c + 12 + k ];

		}

	}

	return !out.entries.empty ( );

}

bool assets::extract_vpk ( const asset_archive& archive, const asset_entry& entry, base::list < uint8_t >& out ) {

	for ( uint8_t b : entry.preload )
		out.push ( b );

	if ( !entry.packed )
		return true;

	const uint8_t* source = nullptr;
	uint64_t room = 0;

	if ( entry.part < 0 )
		source = main_bytes ( archive, room );
	else
		source = part_bytes ( archive, entry.part, room );

	if ( !source || entry.offset + entry.packed > room )
		return false;

	for ( uint64_t i = 0; i < entry.packed; i++ )
		out.push ( source [ entry.offset + i ] );

	return true;

}