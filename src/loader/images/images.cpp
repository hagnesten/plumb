#include "loader/images/images.h"
#include "base/inflate/inflate.h"
#include "base/utility/utility.h"

bool loader::is_png ( const uint8_t* data, uint64_t size ) {

	return size >= 8 && data [ 0 ] == 0x89 && data [ 1 ] == 'P' && data [ 2 ] == 'N' && data [ 3 ] == 'G' && data [ 4 ] == 0x0D && data [ 5 ] == 0x0A && data [ 6 ] == 0x1A && data [ 7 ] == 0x0A;

}

uint32_t loader::png_paeth ( int32_t a, int32_t b, int32_t c ) {

	int32_t p = a + b - c;
	int32_t pa = p > a ? p - a : a - p;
	int32_t pb = p > b ? p - b : b - p;
	int32_t pc = p > c ? p - c : c - p;

	if ( pa <= pb && pa <= pc )
		return static_cast < uint32_t > ( a );

	return static_cast < uint32_t > ( pb <= pc ? b : c );

}

bool loader::decode_png ( const uint8_t* data, uint64_t size, picture& out ) {

	out = picture ( );

	if ( !is_png ( data, size ) )
		return false;

	auto be32 = [ ] ( const uint8_t* at ) {

		return static_cast < uint32_t > ( ( at [ 0 ] << 24 ) | ( at [ 1 ] << 16 ) | ( at [ 2 ] << 8 ) | at [ 3 ] );

	};

	uint32_t width = 0;
	uint32_t height = 0;
	uint8_t depth = 0;
	uint8_t color = 0;
	uint8_t interlace = 0;
	uint8_t palette [ 256 * 4 ];
	int32_t palette_count = 0;
	base::list < uint8_t > packed;

	for ( int32_t i = 0; i < 256; i++ ) {

		palette [ i * 4 ] = 0;
		palette [ i * 4 + 1 ] = 0;
		palette [ i * 4 + 2 ] = 0;
		palette [ i * 4 + 3 ] = 255;

	}

	uint64_t at = 8;

	while ( at + 12 <= size ) {

		uint32_t length = be32 ( data + at );
		const uint8_t* kind = data + at + 4;
		const uint8_t* body = data + at + 8;

		if ( at + 12 + length > size )
			return false;

		if ( kind [ 0 ] == 'I' && kind [ 1 ] == 'H' && kind [ 2 ] == 'D' && kind [ 3 ] == 'R' && length >= 13 ) {

			width = be32 ( body );
			height = be32 ( body + 4 );
			depth = body [ 8 ];
			color = body [ 9 ];
			interlace = body [ 12 ];

		} else if ( kind [ 0 ] == 'P' && kind [ 1 ] == 'L' && kind [ 2 ] == 'T' && kind [ 3 ] == 'E' ) {

			palette_count = static_cast < int32_t > ( length / 3 );

			for ( int32_t i = 0; i < palette_count && i < 256; i++ ) {

				palette [ i * 4 ] = body [ i * 3 ];
				palette [ i * 4 + 1 ] = body [ i * 3 + 1 ];
				palette [ i * 4 + 2 ] = body [ i * 3 + 2 ];

			}

		} else if ( kind [ 0 ] == 't' && kind [ 1 ] == 'R' && kind [ 2 ] == 'N' && kind [ 3 ] == 'S' && color == 3 ) {

			for ( uint32_t i = 0; i < length && i < 256; i++ )
				palette [ i * 4 + 3 ] = body [ i ];

		} else if ( kind [ 0 ] == 'I' && kind [ 1 ] == 'D' && kind [ 2 ] == 'A' && kind [ 3 ] == 'T' ) {

			for ( uint32_t i = 0; i < length; i++ )
				packed.push ( body [ i ] );

		} else if ( kind [ 0 ] == 'I' && kind [ 1 ] == 'E' && kind [ 2 ] == 'N' && kind [ 3 ] == 'D' )
			break;

		at += 12 + length;

	}

	if ( !width || !height || width > 4096 || height > 4096 || interlace )
		return false;

	int32_t channels = color == 0 ? 1 : ( color == 2 ? 3 : ( color == 3 ? 1 : ( color == 4 ? 2 : ( color == 6 ? 4 : 0 ) ) ) );

	if ( !channels || ( depth != 8 && !( ( color == 0 || color == 3 ) && ( depth == 1 || depth == 2 || depth == 4 ) ) ) )
		return false;

	uint64_t stride = ( static_cast < uint64_t > ( width ) * static_cast < uint64_t > ( channels * depth ) + 7 ) / 8;
	uint64_t expected = ( stride + 1 ) * height;
	base::list < uint8_t > raw;

	if ( !base::inflate_zlib ( packed.data ( ), static_cast < uint64_t > ( packed.count ( ) ), raw, expected ) || static_cast < uint64_t > ( raw.count ( ) ) < expected )
		return false;

	int32_t step = depth == 8 ? channels : 1;
	base::list < uint8_t > previous;

	previous.fill ( static_cast < size_t > ( stride ), 0 );
	out.width = static_cast < int32_t > ( width );
	out.height = static_cast < int32_t > ( height );
	out.bgra.resize ( static_cast < size_t > ( width ) * height * 4 );

	for ( uint32_t y = 0; y < height; y++ ) {

		uint8_t* line = raw.data ( ) + y * ( stride + 1 );
		uint8_t filter = line [ 0 ];
		uint8_t* row = line + 1;

		for ( uint64_t x = 0; x < stride; x++ ) {

			int32_t a = x >= static_cast < uint64_t > ( step ) ? row [ x - step ] : 0;
			int32_t b = previous [ static_cast < size_t > ( x ) ];
			int32_t c = x >= static_cast < uint64_t > ( step ) ? previous [ static_cast < size_t > ( x - step ) ] : 0;
			uint32_t add = filter == 1 ? a : ( filter == 2 ? b : ( filter == 3 ? ( a + b ) / 2 : ( filter == 4 ? png_paeth ( a, b, c ) : 0 ) ) );

			row [ x ] = static_cast < uint8_t > ( row [ x ] + add );

		}

		for ( uint64_t x = 0; x < stride; x++ )
			previous [ static_cast < size_t > ( x ) ] = row [ x ];

		for ( uint32_t x = 0; x < width; x++ ) {

			uint8_t r = 0;
			uint8_t g = 0;
			uint8_t bl = 0;
			uint8_t alpha = 255;

			if ( depth < 8 ) {

				uint32_t bit = x * depth;
				uint32_t value = ( row [ bit / 8 ] >> ( 8 - depth - bit % 8 ) ) & ( ( 1u << depth ) - 1 );

				if ( color == 3 ) {

					r = palette [ value * 4 ];
					g = palette [ value * 4 + 1 ];
					bl = palette [ value * 4 + 2 ];
					alpha = palette [ value * 4 + 3 ];

				} else {

					uint8_t gray = static_cast < uint8_t > ( value * 255 / ( ( 1u << depth ) - 1 ) );

					r = gray;
					g = gray;
					bl = gray;

				}

			} else {

				const uint8_t* px = row + x * channels;

				if ( color == 0 ) {

					r = px [ 0 ];
					g = px [ 0 ];
					bl = px [ 0 ];

				} else if ( color == 4 ) {

					r = px [ 0 ];
					g = px [ 0 ];
					bl = px [ 0 ];
					alpha = px [ 1 ];

				} else if ( color == 3 ) {

					r = palette [ px [ 0 ] * 4 ];
					g = palette [ px [ 0 ] * 4 + 1 ];
					bl = palette [ px [ 0 ] * 4 + 2 ];
					alpha = palette [ px [ 0 ] * 4 + 3 ];

				} else {

					r = px [ 0 ];
					g = px [ 1 ];
					bl = px [ 2 ];
					alpha = color == 6 ? px [ 3 ] : 255;

				}

			}

			uint8_t* target = out.bgra.data ( ) + ( static_cast < size_t > ( y ) * width + x ) * 4;

			target [ 0 ] = bl;
			target [ 1 ] = g;
			target [ 2 ] = r;
			target [ 3 ] = alpha;

		}

	}

	return true;

}

bool loader::decode_dib ( const uint8_t* data, uint64_t size, bool icon, picture& out ) {

	out = picture ( );

	if ( size < 40 )
		return false;

	auto le32 = [ ] ( const uint8_t* at ) {

		return static_cast < uint32_t > ( at [ 0 ] | ( at [ 1 ] << 8 ) | ( at [ 2 ] << 16 ) | ( at [ 3 ] << 24 ) );

	};

	uint32_t header = le32 ( data );
	int32_t width = static_cast < int32_t > ( le32 ( data + 4 ) );
	int32_t height = static_cast < int32_t > ( le32 ( data + 8 ) );
	uint32_t bits = static_cast < uint32_t > ( data [ 14 ] | ( data [ 15 ] << 8 ) );
	uint32_t compression = le32 ( data + 16 );
	uint32_t used = le32 ( data + 32 );
	bool bottom_up = height > 0;

	if ( header < 40 || header > size || compression > 3 || ( compression && compression != 3 ) )
		return false;

	if ( height < 0 )
		height = -height;

	if ( icon )
		height /= 2;

	if ( width <= 0 || height <= 0 || width > 1024 || height > 1024 || !( bits == 1 || bits == 4 || bits == 8 || bits == 24 || bits == 32 ) )
		return false;

	uint32_t colors = bits <= 8 ? ( used ? used : ( 1u << bits ) ) : 0;
	uint64_t palette_at = header + ( compression == 3 ? 12 : 0 );
	uint64_t pixels_at = palette_at + colors * 4;
	uint64_t stride = ( ( static_cast < uint64_t > ( width ) * bits + 31 ) / 32 ) * 4;
	uint64_t mask_stride = ( ( static_cast < uint64_t > ( width ) + 31 ) / 32 ) * 4;
	uint64_t mask_at = pixels_at + stride * height;

	if ( pixels_at + stride * height > size )
		return false;

	bool has_mask = icon && mask_at + mask_stride * height <= size;
	bool any_alpha = false;

	out.width = width;
	out.height = height;
	out.bgra.resize ( static_cast < size_t > ( width ) * height * 4 );

	for ( int32_t y = 0; y < height; y++ ) {

		int32_t source_y = bottom_up ? height - 1 - y : y;
		const uint8_t* row = data + pixels_at + stride * source_y;

		for ( int32_t x = 0; x < width; x++ ) {

			uint8_t* target = out.bgra.data ( ) + ( static_cast < size_t > ( y ) * width + x ) * 4;

			if ( bits == 32 ) {

				target [ 0 ] = row [ x * 4 ];
				target [ 1 ] = row [ x * 4 + 1 ];
				target [ 2 ] = row [ x * 4 + 2 ];
				target [ 3 ] = row [ x * 4 + 3 ];
				any_alpha = any_alpha || target [ 3 ];

			} else if ( bits == 24 ) {

				target [ 0 ] = row [ x * 3 ];
				target [ 1 ] = row [ x * 3 + 1 ];
				target [ 2 ] = row [ x * 3 + 2 ];
				target [ 3 ] = 255;

			} else {

				uint32_t bit = static_cast < uint32_t > ( x ) * bits;
				uint32_t index = ( row [ bit / 8 ] >> ( 8 - bits - bit % 8 ) ) & ( ( 1u << bits ) - 1 );

				if ( index >= colors || palette_at + index * 4 + 4 > size )
					index = 0;

				const uint8_t* entry = data + palette_at + index * 4;

				target [ 0 ] = entry [ 0 ];
				target [ 1 ] = entry [ 1 ];
				target [ 2 ] = entry [ 2 ];
				target [ 3 ] = 255;

			}

		}

	}

	if ( bits == 32 && any_alpha )
		return true;

	for ( int32_t y = 0; y < height; y++ ) {

		int32_t source_y = bottom_up ? height - 1 - y : y;

		for ( int32_t x = 0; x < width; x++ ) {

			uint8_t* target = out.bgra.data ( ) + ( static_cast < size_t > ( y ) * width + x ) * 4;

			if ( has_mask ) {

				const uint8_t* mask = data + mask_at + mask_stride * source_y;

				target [ 3 ] = ( mask [ x / 8 ] >> ( 7 - x % 8 ) ) & 1 ? 0 : 255;

			} else
				target [ 3 ] = 255;

		}

	}

	return true;

}

bool loader::decode_icon_image ( const uint8_t* data, uint64_t size, picture& out ) {

	if ( is_png ( data, size ) )
		return decode_png ( data, size, out );

	return decode_dib ( data, size, true, out );

}

bool loader::decode_icon_file ( const uint8_t* data, uint64_t size, int32_t want, picture& out ) {

	if ( !data || size < 6 || data [ 0 ] || data [ 1 ] || data [ 2 ] != 1 || data [ 3 ] )
		return false;

	uint32_t count = static_cast < uint32_t > ( data [ 4 ] | ( data [ 5 ] << 8 ) );
	int64_t best = -1;
	int32_t best_size = 0;
	int32_t best_bits = 0;

	for ( uint32_t i = 0; i < count && 6 + ( i + 1 ) * 16 <= size; i++ ) {

		const uint8_t* entry = data + 6 + i * 16;
		int32_t edge = entry [ 0 ] ? entry [ 0 ] : 256;
		int32_t bits = entry [ 6 ] | ( entry [ 7 ] << 8 );
		bool better = false;

		if ( best < 0 )
			better = true;
		else if ( ( edge >= want ) != ( best_size >= want ) )
			better = edge >= want;
		else if ( edge != best_size )
			better = edge >= want ? edge < best_size : edge > best_size;
		else
			better = bits > best_bits;

		if ( better ) {

			best = i;
			best_size = edge;
			best_bits = bits;

		}

	}

	if ( best < 0 )
		return false;

	const uint8_t* entry = data + 6 + best * 16;
	uint64_t length = static_cast < uint64_t > ( entry [ 8 ] | ( entry [ 9 ] << 8 ) | ( entry [ 10 ] << 16 ) ) | ( static_cast < uint64_t > ( entry [ 11 ] ) << 24 );
	uint64_t offset = static_cast < uint64_t > ( entry [ 12 ] | ( entry [ 13 ] << 8 ) | ( entry [ 14 ] << 16 ) ) | ( static_cast < uint64_t > ( entry [ 15 ] ) << 24 );

	return offset < size && length <= size - offset && decode_icon_image ( data + offset, length, out );

}

void loader::premultiply ( picture& image ) {

	int32_t count = image.width * image.height;

	for ( int32_t i = 0; i < count; i++ ) {

		uint8_t* px = image.bgra.data ( ) + i * 4;
		uint32_t alpha = px [ 3 ];

		px [ 0 ] = static_cast < uint8_t > ( ( px [ 0 ] * alpha + 127 ) / 255 );
		px [ 1 ] = static_cast < uint8_t > ( ( px [ 1 ] * alpha + 127 ) / 255 );
		px [ 2 ] = static_cast < uint8_t > ( ( px [ 2 ] * alpha + 127 ) / 255 );

	}

}

void loader::scale_square ( const picture& source, int32_t edge, picture& out ) {

	out.width = edge;
	out.height = edge;
	out.bgra.clear ( );
	out.bgra.fill ( static_cast < size_t > ( edge ) * edge * 4, 0 );

	if ( source.width <= 0 || source.height <= 0 )
		return;

	for ( int32_t y = 0; y < edge; y++ ) {

		int32_t y0 = y * source.height / edge;
		int32_t y1 = base::max ( y0 + 1, ( y + 1 ) * source.height / edge );

		for ( int32_t x = 0; x < edge; x++ ) {

			int32_t x0 = x * source.width / edge;
			int32_t x1 = base::max ( x0 + 1, ( x + 1 ) * source.width / edge );
			uint32_t sum [ 4 ] = { };
			uint32_t count = 0;

			for ( int32_t sy = y0; sy < y1 && sy < source.height; sy++ ) {

				for ( int32_t sx = x0; sx < x1 && sx < source.width; sx++ ) {

					const uint8_t* px = source.bgra.data ( ) + ( static_cast < size_t > ( sy ) * source.width + sx ) * 4;

					for ( int32_t k = 0; k < 4; k++ )
						sum [ k ] += px [ k ];

					count++;

				}

			}

			uint8_t* target = out.bgra.data ( ) + ( static_cast < size_t > ( y ) * edge + x ) * 4;

			for ( int32_t k = 0; k < 4 && count; k++ )
				target [ k ] = static_cast < uint8_t > ( sum [ k ] / count );

		}

	}

}