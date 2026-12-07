#include "render/png/png.h"
#include "platform/files/files.h"

uint32_t render::png_crc ( const uint8_t* data, size_t size, uint32_t crc ) {

	static uint32_t table [ 256 ];
	static bool ready = false;

	if ( !ready ) {

		for ( uint32_t n = 0; n < 256; n++ ) {

			uint32_t c = n;

			for ( int32_t k = 0; k < 8; k++ )
				c = ( c & 1 ) ? 0xEDB88320u ^ ( c >> 1 ) : c >> 1;

			table [ n ] = c;

		}

		ready = true;

	}

	crc = ~crc;

	for ( size_t i = 0; i < size; i++ )
		crc = table [ ( crc ^ data [ i ] ) & 0xFF ] ^ ( crc >> 8 );

	return ~crc;

}

void render::encode_png ( const uint8_t* bgra, int32_t width, int32_t height, base::list < uint8_t >& out ) {

	base::list < uint8_t > raw;
	size_t row_bytes = static_cast < size_t > ( width ) * 4 + 1;

	raw.resize ( row_bytes * static_cast < size_t > ( height ) );

	for ( int32_t y = 0; y < height; y++ ) {

		uint8_t* line = raw.data ( ) + row_bytes * static_cast < size_t > ( y );
		const uint8_t* source = bgra + static_cast < size_t > ( y ) * static_cast < size_t > ( width ) * 4;

		line [ 0 ] = 0;

		for ( int32_t x = 0; x < width; x++ ) {

			line [ 1 + x * 4 + 0 ] = source [ x * 4 + 2 ];
			line [ 1 + x * 4 + 1 ] = source [ x * 4 + 1 ];
			line [ 1 + x * 4 + 2 ] = source [ x * 4 + 0 ];
			line [ 1 + x * 4 + 3 ] = source [ x * 4 + 3 ];

		}

	}

	out.clear ( );

	auto put32 = [ & ] ( uint32_t value ) {

		out.push ( static_cast < uint8_t > ( value >> 24 ) );
		out.push ( static_cast < uint8_t > ( value >> 16 ) );
		out.push ( static_cast < uint8_t > ( value >> 8 ) );
		out.push ( static_cast < uint8_t > ( value ) );

	};

	auto chunk = [ & ] ( const char* tag, const uint8_t* data, size_t size ) {

		put32 ( static_cast < uint32_t > ( size ) );

		size_t start = out.size ( );

		for ( int32_t i = 0; i < 4; i++ )
			out.push ( static_cast < uint8_t > ( tag [ i ] ) );

		for ( size_t i = 0; i < size; i++ )
			out.push ( data [ i ] );

		put32 ( png_crc ( out.data ( ) + start, size + 4, 0 ) );

	};

	const uint8_t signature [ 8 ] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };

	for ( uint8_t b : signature )
		out.push ( b );

	uint8_t header [ 13 ] = { };

	header [ 0 ] = static_cast < uint8_t > ( width >> 24 );
	header [ 1 ] = static_cast < uint8_t > ( width >> 16 );
	header [ 2 ] = static_cast < uint8_t > ( width >> 8 );
	header [ 3 ] = static_cast < uint8_t > ( width );
	header [ 4 ] = static_cast < uint8_t > ( height >> 24 );
	header [ 5 ] = static_cast < uint8_t > ( height >> 16 );
	header [ 6 ] = static_cast < uint8_t > ( height >> 8 );
	header [ 7 ] = static_cast < uint8_t > ( height );
	header [ 8 ] = 8;
	header [ 9 ] = 6;
	chunk ( "IHDR", header, 13 );

	base::list < uint8_t > packed;
	uint32_t a = 1;
	uint32_t b = 0;

	packed.push ( 0x78 );
	packed.push ( 0x01 );

	for ( size_t at = 0; at < raw.size ( ) || at == 0; ) {

		size_t block = raw.size ( ) - at > 65535 ? 65535 : raw.size ( ) - at;
		bool last = at + block >= raw.size ( );

		packed.push ( last ? 1 : 0 );
		packed.push ( static_cast < uint8_t > ( block ) );
		packed.push ( static_cast < uint8_t > ( block >> 8 ) );
		packed.push ( static_cast < uint8_t > ( ~block ) );
		packed.push ( static_cast < uint8_t > ( ~block >> 8 ) );

		for ( size_t i = 0; i < block; i++ ) {

			uint8_t value = raw [ at + i ];

			packed.push ( value );
			a = ( a + value ) % 65521;
			b = ( b + a ) % 65521;

		}

		at += block;

		if ( last )
			break;

	}

	uint32_t adler = ( b << 16 ) | a;

	packed.push ( static_cast < uint8_t > ( adler >> 24 ) );
	packed.push ( static_cast < uint8_t > ( adler >> 16 ) );
	packed.push ( static_cast < uint8_t > ( adler >> 8 ) );
	packed.push ( static_cast < uint8_t > ( adler ) );
	chunk ( "IDAT", packed.data ( ), packed.size ( ) );
	chunk ( "IEND", nullptr, 0 );

}

bool render::write_png ( const wchar_t* path, const uint8_t* bgra, int32_t width, int32_t height ) {

	base::list < uint8_t > out;

	encode_png ( bgra, width, height, out );

	int64_t file = platform::open_write ( path );

	if ( file == platform::no_file )
		return false;

	bool ok = platform::write ( file, out.data ( ), out.size ( ) ) == static_cast < int64_t > ( out.size ( ) );

	platform::close ( file );

	return ok;

}