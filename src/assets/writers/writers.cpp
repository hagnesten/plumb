#include "assets/writers/writers.h"
#include "base/strings/strings.h"
#include "base/inflate/inflate.h"

void assets::put_u16 ( base::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value ) );
	out.push ( static_cast < uint8_t > ( value >> 8 ) );

}

void assets::put_u32 ( base::list < uint8_t >& out, uint32_t value ) {

	put_u16 ( out, value );
	put_u16 ( out, value >> 16 );

}

void assets::put_u64 ( base::list < uint8_t >& out, uint64_t value ) {

	put_u32 ( out, static_cast < uint32_t > ( value ) );
	put_u32 ( out, static_cast < uint32_t > ( value >> 32 ) );

}

void assets::put_u32_be ( base::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value >> 24 ) );
	out.push ( static_cast < uint8_t > ( value >> 16 ) );
	out.push ( static_cast < uint8_t > ( value >> 8 ) );
	out.push ( static_cast < uint8_t > ( value ) );

}

void assets::put_u64_be ( base::list < uint8_t >& out, uint64_t value ) {

	put_u32_be ( out, static_cast < uint32_t > ( value >> 32 ) );
	put_u32_be ( out, static_cast < uint32_t > ( value ) );

}

void assets::put_text ( base::list < uint8_t >& out, const char* text, bool terminate ) {

	for ( int32_t i = 0; text [ i ]; i++ )
		out.push ( static_cast < uint8_t > ( text [ i ] ) );

	if ( terminate )
		out.push ( 0 );

}

void assets::put_bytes ( base::list < uint8_t >& out, const base::list < uint8_t >& bytes ) {

	for ( uint8_t b : bytes )
		out.push ( b );

}

void assets::zlib_stored ( const base::list < uint8_t >& in, base::list < uint8_t >& out ) {

	uint32_t a = 1;
	uint32_t b = 0;
	uint32_t length = static_cast < uint32_t > ( in.count ( ) );

	out.push ( 0x78 );
	out.push ( 0x01 );
	out.push ( 1 );
	put_u16 ( out, length );
	put_u16 ( out, ~length & 0xFFFF );

	for ( uint8_t byte : in ) {

		out.push ( byte );
		a = ( a + byte ) % 65521;
		b = ( b + a ) % 65521;

	}

	put_u32_be ( out, ( b << 16 ) | a );

}

void assets::lz4_literals ( const base::list < uint8_t >& in, base::list < uint8_t >& out ) {

	int32_t length = in.count ( );

	out.push ( static_cast < uint8_t > ( ( length < 15 ? length : 15 ) << 4 ) );

	if ( length >= 15 ) {

		int32_t rest = length - 15;

		while ( rest >= 255 ) {

			out.push ( 255 );
			rest -= 255;

		}

		out.push ( static_cast < uint8_t > ( rest ) );

	}

	put_bytes ( out, in );

}

void assets::build_vpk ( const base::list < sample_file >& files, base::list < uint8_t >& out ) {

	base::list < uint8_t > tree;
	base::list < uint8_t > data;
	base::list < base::text > seen_extensions;

	for ( const sample_file& file : files ) {

		const char* path = file.path;
		int32_t length = 0;
		int32_t dot = -1;
		int32_t slash = -1;

		for ( ; path [ length ]; length++ ) {

			dot = path [ length ] == '.' ? length : dot;
			slash = path [ length ] == '/' ? length : slash;

		}

		bool first = true;

		for ( const base::text& item : seen_extensions ) {

			base::writer name;

			for ( int32_t i = dot + 1; i < length; i++ )
				name.add ( static_cast < wchar_t > ( path [ i ] ) );

			first = first && base::compare_folded ( item.get ( ), name.text ( ) ) != 0;

		}

		( void ) first;

	}

	for ( int32_t e = 0; e < files.count ( ); e++ ) {

		const char* path = files [ static_cast < size_t > ( e ) ].path;
		int32_t length = 0;
		int32_t dot = -1;

		for ( ; path [ length ]; length++ )
			dot = path [ length ] == '.' ? length : dot;

		base::writer extension;

		for ( int32_t i = dot + 1; i < length; i++ )
			extension.add ( static_cast < wchar_t > ( path [ i ] ) );

		bool done = false;

		for ( const base::text& item : seen_extensions )
			done = done || base::compare_folded ( item.get ( ), extension.text ( ) ) == 0;

		if ( done )
			continue;

		seen_extensions.push ( base::text ( extension.text ( ) ) );

		for ( int32_t i = dot + 1; i < length; i++ )
			tree.push ( static_cast < uint8_t > ( path [ i ] ) );

		tree.push ( 0 );

		base::list < base::text > folders;

		for ( int32_t k = 0; k < files.count ( ); k++ ) {

			const char* other = files [ static_cast < size_t > ( k ) ].path;
			int32_t other_length = 0;
			int32_t other_dot = -1;
			int32_t other_slash = -1;

			for ( ; other [ other_length ]; other_length++ ) {

				other_dot = other [ other_length ] == '.' ? other_length : other_dot;
				other_slash = other [ other_length ] == '/' ? other_length : other_slash;

			}

			base::writer other_extension;
			base::writer folder;

			for ( int32_t i = other_dot + 1; i < other_length; i++ )
				other_extension.add ( static_cast < wchar_t > ( other [ i ] ) );

			if ( base::compare_folded ( other_extension.text ( ), extension.text ( ) ) != 0 )
				continue;

			for ( int32_t i = 0; i < other_slash; i++ )
				folder.add ( static_cast < wchar_t > ( other [ i ] ) );

			bool folder_known = false;

			for ( const base::text& item : folders )
				folder_known = folder_known || base::compare_folded ( item.get ( ), folder.text ( ) ) == 0;

			if ( folder_known )
				continue;

			folders.push ( base::text ( folder.text ( ) ) );

			if ( other_slash < 0 )
				tree.push ( ' ' );
			else {

				for ( int32_t i = 0; i < other_slash; i++ )
					tree.push ( static_cast < uint8_t > ( other [ i ] ) );

			}

			tree.push ( 0 );

			for ( int32_t j = 0; j < files.count ( ); j++ ) {

				const char* third = files [ static_cast < size_t > ( j ) ].path;
				int32_t third_length = 0;
				int32_t third_dot = -1;
				int32_t third_slash = -1;

				for ( ; third [ third_length ]; third_length++ ) {

					third_dot = third [ third_length ] == '.' ? third_length : third_dot;
					third_slash = third [ third_length ] == '/' ? third_length : third_slash;

				}

				base::writer third_extension;
				base::writer third_folder;

				for ( int32_t i = third_dot + 1; i < third_length; i++ )
					third_extension.add ( static_cast < wchar_t > ( third [ i ] ) );

				for ( int32_t i = 0; i < third_slash; i++ )
					third_folder.add ( static_cast < wchar_t > ( third [ i ] ) );

				if ( base::compare_folded ( third_extension.text ( ), extension.text ( ) ) != 0 || base::compare_folded ( third_folder.text ( ), folder.text ( ) ) != 0 )
					continue;

				for ( int32_t i = third_slash + 1; i < third_dot; i++ )
					tree.push ( static_cast < uint8_t > ( third [ i ] ) );

				tree.push ( 0 );
				put_u32 ( tree, base::crc32 ( files [ static_cast < size_t > ( j ) ].bytes.data ( ), static_cast < uint64_t > ( files [ static_cast < size_t > ( j ) ].bytes.count ( ) ) ) );
				put_u16 ( tree, 0 );
				put_u16 ( tree, 0x7FFF );
				put_u32 ( tree, static_cast < uint32_t > ( data.count ( ) ) );
				put_u32 ( tree, static_cast < uint32_t > ( files [ static_cast < size_t > ( j ) ].bytes.count ( ) ) );
				put_u16 ( tree, 0xFFFF );
				put_bytes ( data, files [ static_cast < size_t > ( j ) ].bytes );

			}

			tree.push ( 0 );

		}

		tree.push ( 0 );

	}

	tree.push ( 0 );

	put_u32 ( out, 0x55AA1234 );
	put_u32 ( out, 1 );
	put_u32 ( out, static_cast < uint32_t > ( tree.count ( ) ) );
	put_bytes ( out, tree );
	put_bytes ( out, data );

}

void assets::build_pak ( const base::list < sample_file >& files, base::list < uint8_t >& out ) {

	base::list < uint64_t > offsets;
	base::list < uint64_t > packed_sizes;
	base::list < uint64_t > starts;
	base::list < uint64_t > ends;

	for ( const sample_file& file : files ) {

		base::list < uint8_t > payload;
		uint64_t start = static_cast < uint64_t > ( out.count ( ) );
		uint32_t compression = file.compress ? 1 : 0;
		uint64_t header = 8 + 8 + 8 + 4 + 20 + ( compression ? 4 + 16 : 0 ) + 1 + 4;

		if ( file.compress )
			zlib_stored ( file.bytes, payload );
		else
			put_bytes ( payload, file.bytes );

		put_u64 ( out, 0 );
		put_u64 ( out, static_cast < uint64_t > ( payload.count ( ) ) );
		put_u64 ( out, static_cast < uint64_t > ( file.bytes.count ( ) ) );
		put_u32 ( out, compression );

		for ( int32_t i = 0; i < 20; i++ )
			out.push ( 0 );

		if ( compression ) {

			put_u32 ( out, 1 );
			put_u64 ( out, start + header );
			put_u64 ( out, start + header + static_cast < uint64_t > ( payload.count ( ) ) );

		}

		out.push ( 0 );
		put_u32 ( out, compression ? static_cast < uint32_t > ( file.bytes.count ( ) ) : 0 );
		put_bytes ( out, payload );
		offsets.push ( start );
		packed_sizes.push ( static_cast < uint64_t > ( payload.count ( ) ) );
		starts.push ( start + header );
		ends.push ( start + header + static_cast < uint64_t > ( payload.count ( ) ) );

	}

	uint64_t index_at = static_cast < uint64_t > ( out.count ( ) );
	base::list < uint8_t > index;

	put_u32 ( index, 1 );
	index.push ( 0 );
	put_u32 ( index, static_cast < uint32_t > ( files.count ( ) ) );

	for ( int32_t i = 0; i < files.count ( ); i++ ) {

		const sample_file& file = files [ static_cast < size_t > ( i ) ];
		uint32_t compression = file.compress ? 1 : 0;
		int32_t length = 0;

		while ( file.path [ length ] )
			length++;

		put_u32 ( index, static_cast < uint32_t > ( length + 1 ) );
		put_text ( index, file.path, true );
		put_u64 ( index, offsets [ static_cast < size_t > ( i ) ] );
		put_u64 ( index, packed_sizes [ static_cast < size_t > ( i ) ] );
		put_u64 ( index, static_cast < uint64_t > ( file.bytes.count ( ) ) );
		put_u32 ( index, compression );

		for ( int32_t k = 0; k < 20; k++ )
			index.push ( 0 );

		if ( compression ) {

			put_u32 ( index, 1 );
			put_u64 ( index, starts [ static_cast < size_t > ( i ) ] );
			put_u64 ( index, ends [ static_cast < size_t > ( i ) ] );

		}

		index.push ( 0 );
		put_u32 ( index, compression ? static_cast < uint32_t > ( file.bytes.count ( ) ) : 0 );

	}

	put_bytes ( out, index );
	put_u32 ( out, 0x5A6F12E1 );
	put_u32 ( out, 3 );
	put_u64 ( out, index_at );
	put_u64 ( out, static_cast < uint64_t > ( index.count ( ) ) );

	for ( int32_t i = 0; i < 20; i++ )
		out.push ( 0 );

}

void assets::build_unity_bundle ( const base::list < uint8_t >& text, const base::list < uint8_t >& texture, base::list < uint8_t >& out ) {

	base::list < uint8_t > text_object;
	base::list < uint8_t > meta;
	base::list < uint8_t > serialized;
	uint32_t name_length = 3;

	put_u32 ( text_object, name_length );
	put_text ( text_object, "cfg", false );
	text_object.push ( 0 );
	put_u32 ( text_object, static_cast < uint32_t > ( text.count ( ) ) );
	put_bytes ( text_object, text );

	while ( text_object.count ( ) % 4 )
		text_object.push ( 0 );

	put_text ( meta, "2019.4.0f1", true );
	put_u32 ( meta, 5 );
	meta.push ( 0 );
	put_u32 ( meta, 2 );

	for ( int32_t t = 0; t < 2; t++ ) {

		put_u32 ( meta, t == 0 ? 49 : 28 );
		meta.push ( 0 );
		put_u16 ( meta, 0xFFFF );

		for ( int32_t i = 0; i < 16; i++ )
			meta.push ( 0 );

	}

	put_u32 ( meta, 2 );

	uint32_t header_size = 20;
	uint32_t objects_size = 2 * ( 8 + 4 + 4 + 4 );
	uint32_t meta_pad = ( 4 - ( 20 + static_cast < uint32_t > ( meta.count ( ) ) ) % 4 ) % 4;
	uint32_t metadata_size = static_cast < uint32_t > ( meta.count ( ) ) + meta_pad + objects_size;
	uint32_t data_offset = ( header_size + metadata_size + 15 ) & ~15u;
	uint32_t text_start = 0;
	uint32_t texture_start = static_cast < uint32_t > ( text_object.count ( ) );

	put_u32_be ( serialized, metadata_size );
	put_u32_be ( serialized, data_offset + texture_start + static_cast < uint32_t > ( texture.count ( ) ) );
	put_u32_be ( serialized, 19 );
	put_u32_be ( serialized, data_offset );
	serialized.push ( 0 );
	serialized.push ( 0 );
	serialized.push ( 0 );
	serialized.push ( 0 );
	put_bytes ( serialized, meta );

	for ( uint32_t i = 0; i < meta_pad; i++ )
		serialized.push ( 0 );

	put_u64 ( serialized, 1 );
	put_u32 ( serialized, text_start );
	put_u32 ( serialized, static_cast < uint32_t > ( text_object.count ( ) ) );
	put_u32 ( serialized, 0 );
	put_u64 ( serialized, 2 );
	put_u32 ( serialized, texture_start );
	put_u32 ( serialized, static_cast < uint32_t > ( texture.count ( ) ) );
	put_u32 ( serialized, 1 );

	while ( static_cast < uint32_t > ( serialized.count ( ) ) < data_offset )
		serialized.push ( 0 );

	put_bytes ( serialized, text_object );
	put_bytes ( serialized, texture );

	base::list < uint8_t > plain;
	base::list < uint8_t > resource;

	put_bytes ( plain, serialized );
	put_text ( resource, "RESOURCE-BYTES", false );
	put_bytes ( plain, resource );

	base::list < uint8_t > info;
	base::list < uint8_t > packed_info;
	base::list < uint8_t > packed_data;

	for ( int32_t i = 0; i < 16; i++ )
		info.push ( 0 );

	put_u32_be ( info, 1 );
	lz4_literals ( plain, packed_data );
	put_u32_be ( info, static_cast < uint32_t > ( plain.count ( ) ) );
	put_u32_be ( info, static_cast < uint32_t > ( packed_data.count ( ) ) );
	info.push ( 0 );
	info.push ( 2 );
	put_u32_be ( info, 2 );
	put_u64_be ( info, 0 );
	put_u64_be ( info, static_cast < uint64_t > ( serialized.count ( ) ) );
	put_u32_be ( info, 4 );
	put_text ( info, "CAB-test", true );
	put_u64_be ( info, static_cast < uint64_t > ( serialized.count ( ) ) );
	put_u64_be ( info, static_cast < uint64_t > ( resource.count ( ) ) );
	put_u32_be ( info, 0 );
	put_text ( info, "CAB-test.resS", true );
	lz4_literals ( info, packed_info );

	base::list < uint8_t > header;

	put_text ( header, "UnityFS", true );
	put_u32_be ( header, 6 );
	put_text ( header, "5.x.x", true );
	put_text ( header, "2019.4.0f1", true );

	uint64_t total = static_cast < uint64_t > ( header.count ( ) ) + 20 + static_cast < uint64_t > ( packed_info.count ( ) + packed_data.count ( ) );

	put_u64_be ( header, total );
	put_u32_be ( header, static_cast < uint32_t > ( packed_info.count ( ) ) );
	put_u32_be ( header, static_cast < uint32_t > ( info.count ( ) ) );
	put_u32_be ( header, 2 );
	put_bytes ( out, header );
	put_bytes ( out, packed_info );
	put_bytes ( out, packed_data );

}

void assets::build_iostore ( const base::list < sample_file >& files, base::list < uint8_t >& table, base::list < uint8_t >& store ) {

	const uint32_t block_size = 64;
	base::list < uint8_t > ids;
	base::list < uint8_t > offsets;
	base::list < uint8_t > blocks;
	uint64_t logical = 0;

	for ( int32_t i = 0; i < files.count ( ); i++ ) {

		const sample_file& file = files [ static_cast < size_t > ( i ) ];

		put_u64 ( ids, 0x1000 + static_cast < uint64_t > ( i ) );
		put_u32 ( ids, 0 );

		ids [ static_cast < size_t > ( i * 12 + 11 ) ] = 2;

		for ( int32_t k = 0; k < 5; k++ )
			offsets.push ( static_cast < uint8_t > ( logical >> ( ( 4 - k ) * 8 ) ) );

		for ( int32_t k = 0; k < 5; k++ )
			offsets.push ( static_cast < uint8_t > ( static_cast < uint64_t > ( file.bytes.count ( ) ) >> ( ( 4 - k ) * 8 ) ) );

		int32_t padded = ( file.bytes.count ( ) + static_cast < int32_t > ( block_size ) - 1 ) / static_cast < int32_t > ( block_size ) * static_cast < int32_t > ( block_size );

		for ( int32_t at = 0; at < padded; at += static_cast < int32_t > ( block_size ) ) {

			base::list < uint8_t > piece;

			for ( int32_t k = 0; k < static_cast < int32_t > ( block_size ); k++ )
				piece.push ( at + k < file.bytes.count ( ) ? file.bytes [ static_cast < size_t > ( at + k ) ] : 0 );

			base::list < uint8_t > body;

			if ( file.compress )
				zlib_stored ( piece, body );
			else
				put_bytes ( body, piece );

			uint64_t position = static_cast < uint64_t > ( store.count ( ) );

			for ( int32_t k = 0; k < 5; k++ )
				blocks.push ( static_cast < uint8_t > ( position >> ( ( 4 - k ) * 8 ) ) );

			for ( int32_t k = 0; k < 3; k++ )
				blocks.push ( static_cast < uint8_t > ( static_cast < uint32_t > ( body.count ( ) ) >> ( k * 8 ) ) );

			for ( int32_t k = 0; k < 3; k++ )
				blocks.push ( static_cast < uint8_t > ( block_size >> ( k * 8 ) ) );

			blocks.push ( file.compress ? 1 : 0 );
			put_bytes ( store, body );

		}

		logical += static_cast < uint64_t > ( padded );

	}

	const char magic [ 17 ] = "-==--==--==--==-";

	put_text ( table, magic, false );
	table.push ( 3 );
	table.push ( 0 );
	table.push ( 0 );
	table.push ( 0 );
	put_u32 ( table, 144 );
	put_u32 ( table, static_cast < uint32_t > ( files.count ( ) ) );
	put_u32 ( table, static_cast < uint32_t > ( blocks.count ( ) / 12 ) );
	put_u32 ( table, 12 );
	put_u32 ( table, 1 );
	put_u32 ( table, 32 );
	put_u32 ( table, block_size );

	while ( table.count ( ) < 144 )
		table.push ( 0 );

	put_bytes ( table, ids );
	put_bytes ( table, offsets );
	put_bytes ( table, blocks );
	put_text ( table, "Zlib", false );

	for ( int32_t i = 4; i < 32; i++ )
		table.push ( 0 );

}

void assets::sample_wav ( int32_t frames, base::list < uint8_t >& out ) {

	put_text ( out, "RIFF", false );
	put_u32 ( out, 36 + static_cast < uint32_t > ( frames ) * 2 );
	put_text ( out, "WAVEfmt ", false );
	put_u32 ( out, 16 );
	put_u16 ( out, 1 );
	put_u16 ( out, 1 );
	put_u32 ( out, 22050 );
	put_u32 ( out, 44100 );
	put_u16 ( out, 2 );
	put_u16 ( out, 16 );
	put_text ( out, "data", false );
	put_u32 ( out, static_cast < uint32_t > ( frames ) * 2 );

	for ( int32_t i = 0; i < frames; i++ ) {

		int32_t phase = i % 100;
		int32_t value = ( phase < 50 ? phase : 100 - phase ) * 400 - 10000;

		put_u16 ( out, static_cast < uint32_t > ( static_cast < int16_t > ( value * ( i * 100 / frames ) / 100 ) ) & 0xFFFF );

	}

}

void assets::sample_tga ( int32_t width, int32_t height, base::list < uint8_t >& out ) {

	out.push ( 0 );
	out.push ( 0 );
	out.push ( 2 );

	for ( int32_t i = 3; i < 12; i++ )
		out.push ( 0 );

	put_u16 ( out, static_cast < uint32_t > ( width ) );
	put_u16 ( out, static_cast < uint32_t > ( height ) );
	out.push ( 32 );
	out.push ( 0x28 );

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			out.push ( static_cast < uint8_t > ( x * 255 / width ) );
			out.push ( static_cast < uint8_t > ( y * 255 / height ) );
			out.push ( 128 );
			out.push ( 255 );

		}

	}

}

void assets::sample_dds ( base::list < uint8_t >& out ) {

	put_text ( out, "DDS ", false );
	put_u32 ( out, 124 );
	put_u32 ( out, 0x1007 );
	put_u32 ( out, 8 );
	put_u32 ( out, 8 );
	put_u32 ( out, 32 );

	for ( int32_t i = 0; i < 13; i++ )
		put_u32 ( out, 0 );

	put_u32 ( out, 32 );
	put_u32 ( out, 4 );
	put_text ( out, "DXT1", false );

	for ( int32_t i = 0; i < 5; i++ )
		put_u32 ( out, 0 );

	put_u32 ( out, 0x1000 );

	for ( int32_t i = 0; i < 4; i++ )
		put_u32 ( out, 0 );

	for ( int32_t b = 0; b < 4; b++ ) {

		put_u16 ( out, 0xF800 );
		put_u16 ( out, 0x001F );
		put_u32 ( out, 0xE4E4E4E4 );

	}

}

void assets::sample_vtex ( int32_t format, base::list < uint8_t >& out ) {

	put_u32 ( out, 0 );
	put_u16 ( out, 12 );
	put_u16 ( out, 0 );
	put_u32 ( out, 8 );
	put_u32 ( out, 1 );
	put_text ( out, "DATA", false );
	put_u32 ( out, 12 );
	put_u32 ( out, 40 );

	while ( out.count ( ) < 32 )
		out.push ( 0 );

	put_u16 ( out, 1 );
	put_u16 ( out, 0 );

	for ( int32_t i = 0; i < 4; i++ )
		put_u32 ( out, 0 );

	put_u16 ( out, 8 );
	put_u16 ( out, 8 );
	put_u16 ( out, 1 );
	out.push ( static_cast < uint8_t > ( format ) );
	out.push ( 1 );
	put_u32 ( out, 0 );
	put_u32 ( out, 8 );
	put_u32 ( out, 0 );

	if ( format == 1 ) {

		for ( int32_t b = 0; b < 4; b++ ) {

			put_u16 ( out, 0xF800 );
			put_u16 ( out, 0x001F );
			put_u32 ( out, 0xE4E4E4E4 );

		}

	} else {

		for ( int32_t i = 0; i < 64 * 4; i++ )
			out.push ( static_cast < uint8_t > ( i ) );

	}

}

void assets::sample_obj ( base::list < uint8_t >& out ) {

	put_text ( out, "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nv 0 0 1\nv 1 0 1\nv 1 1 1\nv 0 1 1\nf 1 2 3 4\nf 5 6 7 8\nf 1 2 6 5\nf 2 3 7 6\nf 3 4 8 7\nf 4 1 5 8\n", false );

}