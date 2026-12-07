#include "assets/source2/source2.h"
#include "assets/decode/decode.h"

bool assets::find_resource_block ( const uint8_t* data, uint64_t size, const char* name, uint64_t& offset, uint64_t& length ) {

	if ( size < 16 )
		return false;

	uint64_t table = 8 + static_cast < uint64_t > ( read_u32 ( data + 8 ) );
	uint32_t count = read_u32 ( data + 12 );

	if ( table > size || count > 64 )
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