#include "assets/iostore/iostore.h"
#include "base/inflate/inflate.h"
#include "base/writer/writer.h"

uint64_t assets::read_u40_big ( const uint8_t* data ) {

	return ( static_cast < uint64_t > ( data [ 0 ] ) << 32 ) | ( static_cast < uint64_t > ( data [ 1 ] ) << 24 ) | ( static_cast < uint64_t > ( data [ 2 ] ) << 16 ) | ( static_cast < uint64_t > ( data [ 3 ] ) << 8 ) | data [ 4 ];

}

bool assets::open_iostore ( const uint8_t* data, uint64_t size, asset_archive& out ) {

	const char magic [ 17 ] = "-==--==--==--==-";

	if ( size < iostore_header )
		return false;

	for ( int32_t i = 0; i < iostore_magic_length; i++ ) {

		if ( data [ i ] != static_cast < uint8_t > ( magic [ i ] ) )
			return false;

	}

	uint32_t entries = read_u32 ( data + 24 );
	uint32_t block_entries = read_u32 ( data + 28 );
	uint32_t method_count = read_u32 ( data + 36 );
	uint32_t method_length = read_u32 ( data + 40 );
	uint32_t block_size = read_u32 ( data + 44 );
	uint64_t at = iostore_header;

	if ( entries > 4000000 || block_entries > 40000000 || method_length > 64 || method_count > 16 )
		return false;

	uint64_t ids_at = at;
	uint64_t offsets_at = ids_at + static_cast < uint64_t > ( entries ) * 12;
	uint64_t blocks_at = offsets_at + static_cast < uint64_t > ( entries ) * 10;
	uint64_t methods_at = blocks_at + static_cast < uint64_t > ( block_entries ) * 12;
	uint64_t end = methods_at + static_cast < uint64_t > ( method_count ) * method_length;

	if ( end > size || !block_size )
		return false;

	out.format = archive_format::IOSTORE;
	out.note.set ( base::writer ( ).add ( L"block size " ).number ( static_cast < int32_t > ( block_size ) ).text ( ) );
	out.parts.emplace ( );

	for ( uint32_t m = 0; m < method_count; m++ ) {

		base::list < uint8_t >& names = out.parts [ 0 ];

		for ( uint32_t k = 0; k < method_length; k++ )
			names.push ( data [ methods_at + m * method_length + k ] );

	}

	for ( uint32_t i = 0; i < entries; i++ ) {

		const uint8_t* id = data + ids_at + static_cast < uint64_t > ( i ) * 12;
		const uint8_t* where = data + offsets_at + static_cast < uint64_t > ( i ) * 10;
		asset_entry& entry = out.entries.emplace ( );
		base::writer path;

		path.add ( L"chunk/" ).hex ( read_u64 ( id ), 16 ).add ( L"_" ).hex ( id [ 11 ], 2 );
		entry.path.set ( path.text ( ) );
		entry.offset = read_u40_big ( where );
		entry.size = read_u40_big ( where + 5 );
		entry.packed = block_size;
		entry.extra = blocks_at;

	}

	return !out.entries.empty ( );

}

bool assets::extract_iostore ( const asset_archive& archive, const asset_entry& entry, base::list < uint8_t >& out ) {

	if ( archive.parts.count ( ) < 2 )
		return false;

	const uint8_t* toc = archive.data.data ( );
	const base::list < uint8_t >& store = archive.parts [ 1 ];
	uint64_t block_size = entry.packed;
	uint64_t first = entry.offset / block_size;
	uint64_t last = ( entry.offset + entry.size + block_size - 1 ) / block_size;
	uint64_t skip = entry.offset - first * block_size;
	uint64_t wanted = entry.size;
	base::list < uint8_t > joined;

	for ( uint64_t b = first; b < last; b++ ) {

		const uint8_t* block = toc + entry.extra + b * 12;
		uint64_t position = read_u40_big ( block );
		uint64_t packed = static_cast < uint64_t > ( block [ 5 ] ) | ( static_cast < uint64_t > ( block [ 6 ] ) << 8 ) | ( static_cast < uint64_t > ( block [ 7 ] ) << 16 );
		uint64_t plain = static_cast < uint64_t > ( block [ 8 ] ) | ( static_cast < uint64_t > ( block [ 9 ] ) << 8 ) | ( static_cast < uint64_t > ( block [ 10 ] ) << 16 );
		uint32_t method = block [ 11 ];

		if ( position + packed > static_cast < uint64_t > ( store.count ( ) ) )
			return false;

		if ( method == 0 ) {

			for ( uint64_t i = 0; i < plain; i++ )
				joined.push ( store [ static_cast < size_t > ( position + i ) ] );

		} else {

			base::list < uint8_t > piece;

			if ( !base::inflate_zlib ( store.data ( ) + position, packed, piece, plain ) )
				return false;

			for ( uint8_t byte : piece )
				joined.push ( byte );

		}

	}

	for ( uint64_t i = 0; i < wanted && skip + i < static_cast < uint64_t > ( joined.count ( ) ); i++ )
		out.push ( joined [ static_cast < size_t > ( skip + i ) ] );

	return true;

}