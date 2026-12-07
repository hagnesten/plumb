#include "assets/source2/source2.h"
#include "assets/decode/decode.h"
#include "assets/unity/unity.h"
#include "base/writer/writer.h"

bool assets::find_resource_block ( const uint8_t* data, uint64_t size, const char* name, uint64_t& offset, uint64_t& length ) {

	if ( size < 16 )
		return false;

	uint64_t table = 8 + static_cast < uint64_t > ( read_u32 ( data + 8 ) );
	uint32_t count = read_u32 ( data + 12 );

	if ( table > size || count > 4096 || table + static_cast < uint64_t > ( count ) * 12 > size )
		return false;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t at = table + static_cast < uint64_t > ( i ) * 12;

		if ( at + 12 > size )
			return false;

		bool same = true;

		for ( int32_t k = 0; k < 4; k++ )
			same = same && data [ at + k ] == static_cast < uint8_t > ( name [ k ] );

		if ( !same )
			continue;

		offset = at + 4 + read_u32 ( data + at + 4 );
		length = read_u32 ( data + at + 8 );

		return offset + length <= size;

	}

	return false;

}

uint64_t assets::vtex_mip_bytes ( int32_t format, int32_t width, int32_t height ) {

	if ( format == vtex_dxt1 )
		return static_cast < uint64_t > ( ( width + 3 ) / 4 ) * ( ( height + 3 ) / 4 ) * 8;

	if ( format == vtex_dxt5 )
		return static_cast < uint64_t > ( ( width + 3 ) / 4 ) * ( ( height + 3 ) / 4 ) * 16;

	if ( format == vtex_rgba8888 || format == vtex_bgra8888 )
		return static_cast < uint64_t > ( width ) * height * 4;

	return 0;

}

bool assets::vtex_block_format ( int32_t format, int32_t& block_bytes ) {

	if ( format == vtex_dxt1 || format == 27 ) {

		block_bytes = 8;

		return true;

	}

	if ( format == vtex_dxt5 || format == vtex_bc7 || format == 19 || format == 21 ) {

		block_bytes = 16;

		return true;

	}

	block_bytes = 0;

	return false;

}

uint64_t assets::vtex_level_bytes ( int32_t format, int32_t width, int32_t height ) {

	int32_t block_bytes = 0;

	width = width < 1 ? 1 : width;
	height = height < 1 ? 1 : height;

	if ( vtex_block_format ( format, block_bytes ) )
		return static_cast < uint64_t > ( ( width + 3 ) / 4 ) * static_cast < uint64_t > ( ( height + 3 ) / 4 ) * static_cast < uint64_t > ( block_bytes );

	if ( format == vtex_rgba8888 || format == vtex_bgra8888 )
		return static_cast < uint64_t > ( width ) * static_cast < uint64_t > ( height ) * 4;

	return 0;

}

bool assets::read_vtex_info ( const uint8_t* data, uint64_t size, vtex_info& out ) {

	uint64_t offset = 0;
	uint64_t length = 0;

	out = vtex_info ( );

	if ( !find_resource_block ( data, size, "DATA", offset, length ) || length < 40 )
		return false;

	const uint8_t* header = data + offset;

	out.width = static_cast < int32_t > ( read_u16 ( header + 20 ) );
	out.height = static_cast < int32_t > ( read_u16 ( header + 22 ) );
	out.format = header [ 26 ];
	out.mips = header [ 27 ];

	uint64_t extra_at = offset + 32 + read_u32 ( header + 32 );
	uint32_t extra_count = read_u32 ( header + 36 );
	uint64_t resource_end = read_u32 ( data );

	out.data_at = resource_end > 0 && resource_end < size ? resource_end : offset + length;

	for ( uint32_t i = 0; i < extra_count && i < 16; i++ ) {

		uint64_t at = extra_at + static_cast < uint64_t > ( i ) * 12;

		if ( at + 12 > size )
			return false;

		uint32_t type = read_u32 ( data + at );
		uint64_t payload = at + 4 + read_u32 ( data + at + 4 );

		if ( type != vtex_extra_compressed || payload + 12 > size )
			continue;

		uint64_t sizes_at = payload + 4 + read_u32 ( data + payload + 4 );
		uint32_t count = read_u32 ( data + payload + 8 );

		if ( count > 32 || sizes_at + static_cast < uint64_t > ( count ) * 4 > size )
			return false;

		out.compressed = read_u32 ( data + payload ) != 0;

		for ( uint32_t k = 0; k < count; k++ )
			out.packed_sizes.push ( read_u32 ( data + sizes_at + k * 4 ) );

	}

	return out.width > 0 && out.height > 0 && out.mips > 0;

}

bool assets::vtex_top_level ( const uint8_t* data, uint64_t size, vtex_info& info, base::list < uint8_t >& out, base::text& problem ) {

	out.clear ( );

	if ( !read_vtex_info ( data, size, info ) ) {

		problem.set ( L"Not a compiled Source 2 texture." );

		return false;

	}

	uint64_t wanted = vtex_level_bytes ( info.format, info.width, info.height );

	if ( !wanted ) {

		problem.set ( base::writer ( ).add ( L"Texture format " ).number ( info.format ).add ( L" is not supported yet." ).text ( ) );

		return false;

	}

	if ( info.compressed && info.packed_sizes.count ( ) == info.mips ) {

		uint64_t at = info.data_at;
		uint64_t packed = info.packed_sizes [ 0 ];

		for ( int32_t i = 1; i < info.packed_sizes.count ( ); i++ )
			at += info.packed_sizes [ static_cast < size_t > ( i ) ];

		if ( at + packed > size ) {

			problem.set ( L"The texture data is shorter than its header says." );

			return false;

		}

		if ( packed == wanted ) {

			for ( uint64_t i = 0; i < wanted; i++ )
				out.push ( data [ at + i ] );

			return true;

		}

		out.resize_raw ( static_cast < size_t > ( wanted ) );

		if ( lz4_block ( data + at, packed, out.data ( ), wanted ) )
			return true;

		out.clear ( );
		problem.set ( L"The texture's compressed mip level did not unpack." );

		return false;

	}

	uint64_t at = info.data_at;

	for ( int32_t m = info.mips - 1; m > 0; m-- )
		at += vtex_level_bytes ( info.format, info.width >> m, info.height >> m );

	if ( at + wanted > size ) {

		problem.set ( L"The texture data is shorter than its header says." );

		return false;

	}

	for ( uint64_t i = 0; i < wanted; i++ )
		out.push ( data [ at + i ] );

	return true;

}

bool assets::decode_vtex ( const uint8_t* data, uint64_t size, loader::picture& out, base::text& problem ) {

	uint64_t offset = 0;
	uint64_t length = 0;

	if ( !find_resource_block ( data, size, "DATA", offset, length ) || length < 40 ) {

		problem.set ( L"Not a compiled Source 2 texture." );

		return false;

	}

	const uint8_t* header = data + offset;
	uint32_t flags = read_u16 ( header + 2 );
	int32_t width = static_cast < int32_t > ( read_u16 ( header + 20 ) );
	int32_t height = static_cast < int32_t > ( read_u16 ( header + 22 ) );
	int32_t format = header [ 26 ];
	int32_t mips = header [ 27 ];
	uint64_t extra_at = offset + 32 + read_u32 ( header + 32 );
	uint32_t extra_count = read_u32 ( header + 36 );

	if ( width <= 0 || height <= 0 || mips <= 0 ) {

		problem.set ( L"The texture header is empty." );

		return false;

	}

	for ( uint32_t i = 0; i < extra_count; i++ ) {

		uint64_t at = extra_at + static_cast < uint64_t > ( i ) * 12;

		if ( at + 12 <= size && read_u32 ( data + at ) == 2 ) {

			problem.set ( L"This texture stores its mip levels compressed, which Plumb does not read yet." );

			return false;

		}

	}

	( void ) flags;

	if ( !vtex_mip_bytes ( format, 4, 4 ) ) {

		problem.set ( L"This texture format (block compression such as BC7 or BC5) is not decoded yet." );

		return false;

	}

	uint64_t at = offset + length;

	for ( int32_t m = mips - 1; m > 0; m-- ) {

		int32_t mw = width >> m;
		int32_t mh = height >> m;

		at += vtex_mip_bytes ( format, mw < 1 ? 1 : mw, mh < 1 ? 1 : mh );

	}

	uint64_t need = vtex_mip_bytes ( format, width, height );

	if ( at + need > size ) {

		problem.set ( L"The texture data is shorter than its header says." );

		return false;

	}

	if ( format == vtex_dxt1 )
		return decode_dxt_image ( data + at, need, width, height, 1, out );

	if ( format == vtex_dxt5 )
		return decode_dxt_image ( data + at, need, width, height, 5, out );

	out.width = width;
	out.height = height;
	out.bgra.resize_raw ( static_cast < size_t > ( width ) * height * 4 );

	for ( int32_t i = 0; i < width * height; i++ ) {

		const uint8_t* p = data + at + static_cast < uint64_t > ( i ) * 4;
		uint8_t* q = out.bgra.data ( ) + i * 4;

		q [ 0 ] = format == vtex_rgba8888 ? p [ 2 ] : p [ 0 ];
		q [ 1 ] = p [ 1 ];
		q [ 2 ] = format == vtex_rgba8888 ? p [ 0 ] : p [ 2 ];
		q [ 3 ] = p [ 3 ];

	}

	return true;

}