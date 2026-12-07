#include "assets/decode/decode.h"

void assets::unpack_565 ( uint32_t value, uint8_t* bgr ) {

	uint32_t r = ( value >> 11 ) & 31;
	uint32_t g = ( value >> 5 ) & 63;
	uint32_t b = value & 31;

	bgr [ 0 ] = static_cast < uint8_t > ( ( b << 3 ) | ( b >> 2 ) );
	bgr [ 1 ] = static_cast < uint8_t > ( ( g << 2 ) | ( g >> 4 ) );
	bgr [ 2 ] = static_cast < uint8_t > ( ( r << 3 ) | ( r >> 2 ) );

}

void assets::decode_dxt_block ( const uint8_t* block, int32_t format, uint8_t* pixels ) {

	const uint8_t* colors = format == 1 ? block : block + 8;
	uint32_t c0 = read_u16 ( colors );
	uint32_t c1 = read_u16 ( colors + 2 );
	uint8_t palette [ 4 ] [ 4 ];

	unpack_565 ( c0, palette [ 0 ] );
	unpack_565 ( c1, palette [ 1 ] );
	palette [ 0 ] [ 3 ] = 255;
	palette [ 1 ] [ 3 ] = 255;
	palette [ 2 ] [ 3 ] = 255;
	palette [ 3 ] [ 3 ] = 255;

	for ( int32_t k = 0; k < 3; k++ ) {

		if ( c0 > c1 || format != 1 ) {

			palette [ 2 ] [ k ] = static_cast < uint8_t > ( ( 2 * palette [ 0 ] [ k ] + palette [ 1 ] [ k ] ) / 3 );
			palette [ 3 ] [ k ] = static_cast < uint8_t > ( ( palette [ 0 ] [ k ] + 2 * palette [ 1 ] [ k ] ) / 3 );

		} else {

			palette [ 2 ] [ k ] = static_cast < uint8_t > ( ( palette [ 0 ] [ k ] + palette [ 1 ] [ k ] ) / 2 );
			palette [ 3 ] [ k ] = 0;

		}

	}

	if ( format == 1 && c0 <= c1 )
		palette [ 3 ] [ 3 ] = 0;

	uint32_t indices = read_u32 ( colors + 4 );
	uint8_t alpha [ 16 ];

	for ( int32_t i = 0; i < 16; i++ )
		alpha [ i ] = 255;

	if ( format == 3 ) {

		for ( int32_t i = 0; i < 16; i++ ) {

			uint32_t nibble = ( block [ i / 2 ] >> ( ( i % 2 ) * 4 ) ) & 15;

			alpha [ i ] = static_cast < uint8_t > ( nibble * 17 );

		}

	} else if ( format == 5 ) {

		uint8_t a [ 8 ];
		uint64_t bits = 0;

		a [ 0 ] = block [ 0 ];
		a [ 1 ] = block [ 1 ];

		for ( int32_t i = 0; i < 6; i++ )
			bits |= static_cast < uint64_t > ( block [ 2 + i ] ) << ( i * 8 );

		for ( int32_t i = 2; i < 8; i++ ) {

			if ( a [ 0 ] > a [ 1 ] )
				a [ i ] = static_cast < uint8_t > ( ( ( 8 - i ) * a [ 0 ] + ( i - 1 ) * a [ 1 ] ) / 7 );
			else if ( i < 6 )
				a [ i ] = static_cast < uint8_t > ( ( ( 6 - i ) * a [ 0 ] + ( i - 1 ) * a [ 1 ] ) / 5 );
			else
				a [ i ] = i == 6 ? 0 : 255;

		}

		for ( int32_t i = 0; i < 16; i++ )
			alpha [ i ] = a [ ( bits >> ( i * 3 ) ) & 7 ];

	}

	for ( int32_t i = 0; i < 16; i++ ) {

		uint32_t pick = ( indices >> ( i * 2 ) ) & 3;

		pixels [ i * 4 ] = palette [ pick ] [ 0 ];
		pixels [ i * 4 + 1 ] = palette [ pick ] [ 1 ];
		pixels [ i * 4 + 2 ] = palette [ pick ] [ 2 ];
		pixels [ i * 4 + 3 ] = format == 1 ? palette [ pick ] [ 3 ] : alpha [ i ];

	}

}

bool assets::decode_dxt_image ( const uint8_t* data, uint64_t size, int32_t width, int32_t height, int32_t format, loader::picture& out ) {

	int32_t block_bytes = format == 1 ? 8 : 16;
	int32_t across = ( width + 3 ) / 4;
	int32_t down = ( height + 3 ) / 4;

	if ( width <= 0 || height <= 0 || width > 8192 || height > 8192 || static_cast < uint64_t > ( across ) * down * block_bytes > size )
		return false;

	out.width = width;
	out.height = height;
	out.bgra.resize_raw ( static_cast < size_t > ( width ) * height * 4 );

	for ( int32_t by = 0; by < down; by++ ) {

		for ( int32_t bx = 0; bx < across; bx++ ) {

			uint8_t pixels [ 64 ];

			decode_dxt_block ( data + ( static_cast < uint64_t > ( by ) * across + bx ) * block_bytes, format, pixels );

			for ( int32_t y = 0; y < 4; y++ ) {

				for ( int32_t x = 0; x < 4; x++ ) {

					int32_t px = bx * 4 + x;
					int32_t py = by * 4 + y;

					if ( px >= width || py >= height )
						continue;

					for ( int32_t k = 0; k < 4; k++ )
						out.bgra [ static_cast < size_t > ( ( py * width + px ) * 4 + k ) ] = pixels [ ( y * 4 + x ) * 4 + k ];

				}

			}

		}

	}

	return true;

}

bool assets::decode_dds ( const uint8_t* data, uint64_t size, loader::picture& out ) {

	if ( size < 128 || data [ 0 ] != 'D' || data [ 1 ] != 'D' || data [ 2 ] != 'S' || data [ 3 ] != ' ' )
		return false;

	int32_t height = static_cast < int32_t > ( read_u32 ( data + 12 ) );
	int32_t width = static_cast < int32_t > ( read_u32 ( data + 16 ) );
	uint32_t flags = read_u32 ( data + 80 );
	uint32_t four = read_u32 ( data + 84 );
	uint32_t bits = read_u32 ( data + 88 );

	if ( ( flags & 4 ) && four == 0x31545844 )
		return decode_dxt_image ( data + 128, size - 128, width, height, 1, out );

	if ( ( flags & 4 ) && four == 0x33545844 )
		return decode_dxt_image ( data + 128, size - 128, width, height, 3, out );

	if ( ( flags & 4 ) && four == 0x35545844 )
		return decode_dxt_image ( data + 128, size - 128, width, height, 5, out );

	if ( ( flags & 0x40 ) && bits == 32 && static_cast < uint64_t > ( width ) * height * 4 <= size - 128 && width > 0 && height > 0 ) {

		out.width = width;
		out.height = height;
		out.bgra.resize_raw ( static_cast < size_t > ( width ) * height * 4 );

		uint32_t red = read_u32 ( data + 92 );
		int32_t order = red == 0xFF ? 1 : 0;

		for ( int32_t i = 0; i < width * height; i++ ) {

			const uint8_t* p = data + 128 + i * 4;

			out.bgra [ static_cast < size_t > ( i * 4 ) ] = order ? p [ 2 ] : p [ 0 ];
			out.bgra [ static_cast < size_t > ( i * 4 + 1 ) ] = p [ 1 ];
			out.bgra [ static_cast < size_t > ( i * 4 + 2 ) ] = order ? p [ 0 ] : p [ 2 ];
			out.bgra [ static_cast < size_t > ( i * 4 + 3 ) ] = p [ 3 ];

		}

		return true;

	}

	return false;

}

bool assets::decode_tga ( const uint8_t* data, uint64_t size, loader::picture& out ) {

	if ( size < 18 )
		return false;

	int32_t type = data [ 2 ];
	int32_t width = static_cast < int32_t > ( read_u16 ( data + 12 ) );
	int32_t height = static_cast < int32_t > ( read_u16 ( data + 14 ) );
	int32_t bits = data [ 16 ];
	bool top = ( data [ 17 ] & 0x20 ) != 0;
	int32_t depth = bits / 8;

	if ( ( type != 2 && type != 10 ) || ( bits != 24 && bits != 32 ) || width <= 0 || height <= 0 || width > 8192 || height > 8192 )
		return false;

	uint64_t at = 18 + data [ 0 ];
	base::list < uint8_t > raw;

	if ( type == 2 ) {

		if ( at + static_cast < uint64_t > ( width ) * height * depth > size )
			return false;

		for ( uint64_t i = 0; i < static_cast < uint64_t > ( width ) * height * depth; i++ )
			raw.push ( data [ at + i ] );

	} else {

		while ( raw.count ( ) < width * height * depth && at < size ) {

			uint32_t header = data [ at++ ];
			uint32_t count = ( header & 127 ) + 1;

			for ( uint32_t k = 0; k < count; k++ ) {

				if ( at + depth > size )
					return false;

				for ( int32_t d = 0; d < depth; d++ )
					raw.push ( data [ at + ( header & 128 ? d : k * depth + d ) ] );

				if ( !( header & 128 ) )
					at += depth;

			}

			if ( header & 128 )
				at += depth;

		}

		if ( raw.count ( ) < width * height * depth )
			return false;

	}

	out.width = width;
	out.height = height;
	out.bgra.resize_raw ( static_cast < size_t > ( width ) * height * 4 );

	for ( int32_t y = 0; y < height; y++ ) {

		int32_t row = top ? y : height - 1 - y;

		for ( int32_t x = 0; x < width; x++ ) {

			const uint8_t* p = raw.data ( ) + ( row * width + x ) * depth;
			uint8_t* q = out.bgra.data ( ) + ( y * width + x ) * 4;

			q [ 0 ] = p [ 0 ];
			q [ 1 ] = p [ 1 ];
			q [ 2 ] = p [ 2 ];
			q [ 3 ] = depth == 4 ? p [ 3 ] : 255;

		}

	}

	return true;

}

bool assets::decode_vtf ( const uint8_t* data, uint64_t size, loader::picture& out ) {

	if ( size < 64 || data [ 0 ] != 'V' || data [ 1 ] != 'T' || data [ 2 ] != 'F' || data [ 3 ] != 0 )
		return false;

	uint32_t header = read_u32 ( data + 12 );
	int32_t width = static_cast < int32_t > ( read_u16 ( data + 16 ) );
	int32_t height = static_cast < int32_t > ( read_u16 ( data + 18 ) );
	int32_t format = static_cast < int32_t > ( read_u32 ( data + 52 ) );
	int32_t mips = data [ 56 ];
	int32_t thumb_format = static_cast < int32_t > ( read_u32 ( data + 57 ) );
	int32_t thumb_width = data [ 61 ];
	int32_t thumb_height = data [ 62 ];
	uint64_t at = header;

	if ( thumb_format != -1 && thumb_width && thumb_height ) {

		int32_t blocks = ( ( thumb_width + 3 ) / 4 ) * ( ( thumb_height + 3 ) / 4 );

		at += static_cast < uint64_t > ( blocks ) * ( thumb_format == 13 ? 8 : 16 );

	}

	for ( int32_t m = mips - 1; m > 0; m-- ) {

		int32_t mw = width >> m;
		int32_t mh = height >> m;

		mw = mw < 1 ? 1 : mw;
		mh = mh < 1 ? 1 : mh;

		if ( format == 13 )
			at += static_cast < uint64_t > ( ( ( mw + 3 ) / 4 ) * ( ( mh + 3 ) / 4 ) ) * 8;
		else if ( format == 15 )
			at += static_cast < uint64_t > ( ( ( mw + 3 ) / 4 ) * ( ( mh + 3 ) / 4 ) ) * 16;
		else if ( format == 0 || format == 1 )
			at += static_cast < uint64_t > ( mw ) * mh * 4;
		else if ( format == 2 || format == 3 )
			at += static_cast < uint64_t > ( mw ) * mh * 3;
		else
			return false;

	}

	if ( at >= size )
		return false;

	if ( format == 13 )
		return decode_dxt_image ( data + at, size - at, width, height, 1, out );

	if ( format == 15 )
		return decode_dxt_image ( data + at, size - at, width, height, 5, out );

	int32_t depth = format == 2 || format == 3 ? 3 : 4;

	if ( ( format != 0 && format != 1 && format != 2 && format != 3 ) || width <= 0 || height <= 0 || at + static_cast < uint64_t > ( width ) * height * depth > size )
		return false;

	out.width = width;
	out.height = height;
	out.bgra.resize_raw ( static_cast < size_t > ( width ) * height * 4 );

	for ( int32_t i = 0; i < width * height; i++ ) {

		const uint8_t* p = data + at + i * depth;
		uint8_t* q = out.bgra.data ( ) + i * 4;

		if ( format == 0 ) {

			q [ 0 ] = p [ 2 ];
			q [ 1 ] = p [ 1 ];
			q [ 2 ] = p [ 0 ];
			q [ 3 ] = p [ 3 ];

		} else if ( format == 1 ) {

			q [ 0 ] = p [ 0 ];
			q [ 1 ] = p [ 1 ];
			q [ 2 ] = p [ 2 ];
			q [ 3 ] = p [ 3 ];

		} else if ( format == 2 ) {

			q [ 0 ] = p [ 2 ];
			q [ 1 ] = p [ 1 ];
			q [ 2 ] = p [ 0 ];
			q [ 3 ] = 255;

		} else {

			q [ 0 ] = p [ 0 ];
			q [ 1 ] = p [ 1 ];
			q [ 2 ] = p [ 2 ];
			q [ 3 ] = 255;

		}

	}

	return true;

}

bool assets::decode_asset_image ( const uint8_t* data, uint64_t size, loader::picture& out ) {

	if ( loader::is_png ( data, size ) )
		return loader::decode_png ( data, size, out );

	return decode_dds ( data, size, out ) || decode_vtf ( data, size, out ) || decode_tga ( data, size, out );

}

bool assets::read_wav ( const uint8_t* data, uint64_t size, sound_info& out ) {

	if ( size < 44 || data [ 0 ] != 'R' || data [ 1 ] != 'I' || data [ 2 ] != 'F' || data [ 3 ] != 'F' || data [ 8 ] != 'W' )
		return false;

	uint64_t at = 12;
	uint64_t sample_at = 0;
	uint64_t sample_size = 0;

	out = sound_info ( );

	while ( at + 8 <= size ) {

		uint64_t length = read_u32 ( data + at + 4 );

		if ( data [ at ] == 'f' && data [ at + 1 ] == 'm' && data [ at + 2 ] == 't' && length >= 16 && at + 8 + 16 <= size ) {

			out.channels = static_cast < int32_t > ( read_u16 ( data + at + 10 ) );
			out.rate = static_cast < int32_t > ( read_u32 ( data + at + 12 ) );
			out.bits = static_cast < int32_t > ( read_u16 ( data + at + 22 ) );

		} else if ( data [ at ] == 'd' && data [ at + 1 ] == 'a' && data [ at + 2 ] == 't' && data [ at + 3 ] == 'a' ) {

			sample_at = at + 8;
			sample_size = length;

			if ( sample_at + sample_size > size )
				sample_size = size - sample_at;

			break;

		}

		at += 8 + length + ( length & 1 );

	}

	if ( !out.channels || !out.rate || ( out.bits != 8 && out.bits != 16 ) || !sample_size )
		return false;

	int32_t bytes = out.bits / 8;

	out.frames = static_cast < int32_t > ( sample_size / ( static_cast < uint64_t > ( bytes ) * out.channels ) );

	for ( int32_t p = 0; p < preview_peaks; p++ ) {

		int32_t from = static_cast < int32_t > ( static_cast < int64_t > ( out.frames ) * p / preview_peaks );
		int32_t to = static_cast < int32_t > ( static_cast < int64_t > ( out.frames ) * ( p + 1 ) / preview_peaks );
		int32_t peak = 0;

		for ( int32_t f = from; f < to; f++ ) {

			const uint8_t* s = data + sample_at + static_cast < uint64_t > ( f ) * bytes * out.channels;
			int32_t value = bytes == 2 ? static_cast < int16_t > ( read_u16 ( s ) ) : ( s [ 0 ] - 128 ) * 256;

			value = value < 0 ? -value : value;
			peak = value > peak ? value : peak;

		}

		out.peaks [ p ] = peak;

	}

	return true;

}

bool assets::mesh_wireframe ( const uint8_t* data, uint64_t size, base::list < line_segment >& out, int32_t& vertices, int32_t& faces ) {

	base::list < float > points;
	base::list < int32_t > edges;
	uint64_t at = 0;

	out.clear ( );
	vertices = 0;
	faces = 0;

	if ( size > 84 && !( data [ 0 ] == 's' && data [ 1 ] == 'o' && data [ 2 ] == 'l' ) ) {

		uint32_t triangles = read_u32 ( data + 80 );

		if ( 84 + static_cast < uint64_t > ( triangles ) * 50 == size && triangles < 400000 ) {

			for ( uint32_t t = 0; t < triangles; t++ ) {

				const uint8_t* tri = data + 84 + static_cast < uint64_t > ( t ) * 50 + 12;

				for ( int32_t v = 0; v < 3; v++ ) {

					for ( int32_t k = 0; k < 3; k++ ) {

						uint32_t bits = read_u32 ( tri + v * 12 + k * 4 );
						float value = 0.0f;

						for ( int32_t i = 0; i < 4; i++ )
							reinterpret_cast < uint8_t* > ( &value ) [ i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

						points.push ( value );

					}

				}

				int32_t first_vertex = points.count ( ) / 3 - 3;

				for ( int32_t v = 0; v < 3; v++ ) {

					edges.push ( first_vertex + v );
					edges.push ( first_vertex + ( v + 1 ) % 3 );

				}

				faces++;

			}

			vertices = points.count ( ) / 3;

		}

	}

	if ( points.empty ( ) ) {

		while ( at < size ) {

			uint64_t end = at;

			while ( end < size && data [ end ] != '\n' )
				end++;

			if ( data [ at ] == 'v' && at + 1 < end && data [ at + 1 ] == ' ' ) {

				float values [ 3 ] = { };
				int32_t index = 0;
				uint64_t p = at + 2;

				while ( p < end && index < 3 ) {

					while ( p < end && data [ p ] == ' ' )
						p++;

					bool negative = p < end && data [ p ] == '-';
					double value = 0.0;
					double scale = 0.1;
					bool fraction = false;

					if ( negative )
						p++;

					while ( p < end && ( ( data [ p ] >= '0' && data [ p ] <= '9' ) || data [ p ] == '.' ) ) {

						if ( data [ p ] == '.' )
							fraction = true;
						else if ( fraction ) {

							value += ( data [ p ] - '0' ) * scale;
							scale *= 0.1;

						} else
							value = value * 10.0 + ( data [ p ] - '0' );

						p++;

					}

					values [ index++ ] = static_cast < float > ( negative ? -value : value );

				}

				for ( int32_t k = 0; k < 3; k++ )
					points.push ( values [ k ] );

			} else if ( data [ at ] == 'f' && at + 1 < end && data [ at + 1 ] == ' ' ) {

				int32_t ring [ 8 ];
				int32_t count = 0;
				uint64_t p = at + 2;

				while ( p < end && count < 8 ) {

					while ( p < end && data [ p ] == ' ' )
						p++;

					int32_t value = 0;
					bool any = false;

					while ( p < end && data [ p ] >= '0' && data [ p ] <= '9' ) {

						value = value * 10 + ( data [ p ] - '0' );
						any = true;
						p++;

					}

					while ( p < end && data [ p ] != ' ' )
						p++;

					if ( any )
						ring [ count++ ] = value - 1;

				}

				for ( int32_t i = 0; i < count; i++ ) {

					edges.push ( ring [ i ] );
					edges.push ( ring [ ( i + 1 ) % count ] );

				}

				if ( count >= 3 )
					faces++;

			}

			at = end + 1;

		}

		vertices = points.count ( ) / 3;

	}

	if ( vertices < 3 || edges.empty ( ) )
		return false;

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( int32_t i = 0; i < vertices; i++ ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			float value = points [ static_cast < size_t > ( i * 3 + k ) ];

			low [ k ] = value < low [ k ] ? value : low [ k ];
			high [ k ] = value > high [ k ] ? value : high [ k ];

		}

	}

	float span = high [ 0 ] - low [ 0 ];

	span = high [ 1 ] - low [ 1 ] > span ? high [ 1 ] - low [ 1 ] : span;
	span = high [ 2 ] - low [ 2 ] > span ? high [ 2 ] - low [ 2 ] : span;

	if ( span <= 0.0f )
		return false;

	int32_t step = faces > 0 && edges.count ( ) > 3 * preview_lines ? edges.count ( ) / ( 3 * preview_lines ) + 1 : 1;
	for ( int32_t e = 0; e + 1 < edges.count ( ) && out.count ( ) < preview_lines; e += 2 * step ) {

		int32_t a = edges [ static_cast < size_t > ( e ) ];
		int32_t b = edges [ static_cast < size_t > ( e + 1 ) ];

		if ( a < 0 || b < 0 || a >= vertices || b >= vertices )
			continue;

		float pa [ 3 ];
		float pb [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			pa [ k ] = ( points [ static_cast < size_t > ( a * 3 + k ) ] - low [ k ] ) / span - 0.5f;
			pb [ k ] = ( points [ static_cast < size_t > ( b * 3 + k ) ] - low [ k ] ) / span - 0.5f;

		}

		line_segment& made = out.emplace ( );

		made.ax = pa [ 0 ] * 0.87f - pa [ 2 ] * 0.5f;
		made.ay = pa [ 1 ] * 0.9f + pa [ 0 ] * 0.25f + pa [ 2 ] * 0.43f;
		made.bx = pb [ 0 ] * 0.87f - pb [ 2 ] * 0.5f;
		made.by = pb [ 1 ] * 0.9f + pb [ 0 ] * 0.25f + pb [ 2 ] * 0.43f;

	}

	return !out.empty ( );

}