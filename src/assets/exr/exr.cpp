#include "assets/exr/exr.h"
#include "assets/writers/writers.h"

uint16_t assets::float_to_half ( float value ) {

	uint32_t bits = 0;

	for ( int32_t i = 0; i < 4; i++ )
		bits |= static_cast < uint32_t > ( reinterpret_cast < const uint8_t* > ( &value ) [ i ] ) << ( i * 8 );

	uint32_t sign = ( bits >> 16 ) & 0x8000;
	int32_t exponent = static_cast < int32_t > ( ( bits >> 23 ) & 0xFF ) - 127 + 15;
	uint32_t mantissa = bits & 0x7FFFFF;

	if ( ( ( bits >> 23 ) & 0xFF ) == 0xFF )
		return static_cast < uint16_t > ( sign | 0x7C00 | ( mantissa ? 0x200 : 0 ) );

	if ( exponent >= 31 )
		return static_cast < uint16_t > ( sign | 0x7BFF );

	if ( exponent <= 0 ) {

		if ( exponent < -10 )
			return static_cast < uint16_t > ( sign );

		mantissa |= 0x800000;

		return static_cast < uint16_t > ( sign | ( mantissa >> ( 14 - exponent ) ) );

	}

	return static_cast < uint16_t > ( sign | ( static_cast < uint32_t > ( exponent ) << 10 ) | ( mantissa >> 13 ) );

}

void assets::exr_attribute ( base::list < uint8_t >& out, const char* name, const char* type, const uint8_t* value, int32_t size ) {

	put_text ( out, name, true );
	put_text ( out, type, true );
	put_u32 ( out, static_cast < uint32_t > ( size ) );

	for ( int32_t i = 0; i < size; i++ )
		out.push ( value [ i ] );

}

bool assets::build_exr ( const float* rgba, int32_t width, int32_t height, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( !rgba || width <= 0 || height <= 0 )
		return false;

	put_u32 ( out, 20000630 );
	put_u32 ( out, 2 );

	base::list < uint8_t > channels;
	const char* names [ 4 ] = { "A", "B", "G", "R" };

	for ( int32_t c = 0; c < 4; c++ ) {

		put_text ( channels, names [ c ], true );
		put_u32 ( channels, 1 );
		put_u32 ( channels, 0 );
		put_u32 ( channels, 1 );
		put_u32 ( channels, 1 );

	}

	channels.push ( 0 );

	base::list < uint8_t > box;
	const uint8_t none [ 1 ] = { 0 };
	const uint8_t aspect [ 4 ] = { 0x00, 0x00, 0x80, 0x3F };
	const uint8_t center [ 8 ] = { };

	put_u32 ( box, 0 );
	put_u32 ( box, 0 );
	put_u32 ( box, static_cast < uint32_t > ( width - 1 ) );
	put_u32 ( box, static_cast < uint32_t > ( height - 1 ) );
	exr_attribute ( out, "channels", "chlist", channels.data ( ), channels.count ( ) );
	exr_attribute ( out, "compression", "compression", none, 1 );
	exr_attribute ( out, "dataWindow", "box2i", box.data ( ), box.count ( ) );
	exr_attribute ( out, "displayWindow", "box2i", box.data ( ), box.count ( ) );
	exr_attribute ( out, "lineOrder", "lineOrder", none, 1 );
	exr_attribute ( out, "pixelAspectRatio", "float", aspect, 4 );
	exr_attribute ( out, "screenWindowCenter", "v2f", center, 8 );
	exr_attribute ( out, "screenWindowWidth", "float", aspect, 4 );
	out.push ( 0 );

	uint64_t line_bytes = static_cast < uint64_t > ( width ) * 2 * 4;
	uint64_t table_end = static_cast < uint64_t > ( out.count ( ) ) + static_cast < uint64_t > ( height ) * 8;

	for ( int32_t y = 0; y < height; y++ )
		put_u64 ( out, table_end + static_cast < uint64_t > ( y ) * ( 8 + line_bytes ) );

	const int32_t order [ 4 ] = { 3, 2, 1, 0 };

	for ( int32_t y = 0; y < height; y++ ) {

		put_u32 ( out, static_cast < uint32_t > ( y ) );
		put_u32 ( out, static_cast < uint32_t > ( line_bytes ) );

		for ( int32_t c = 0; c < 4; c++ ) {

			for ( int32_t x = 0; x < width; x++ )
				put_u16 ( out, float_to_half ( rgba [ ( static_cast < size_t > ( y ) * width + x ) * 4 + order [ c ] ] ) );

		}

	}

	return true;

}