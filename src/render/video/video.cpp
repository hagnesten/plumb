#include "render/video/video.h"
#include "base/utility/utility.h"

void render::bits_put ( bit_writer& out, uint32_t value, int32_t count ) {

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		out.current = ( out.current << 1 ) | ( ( value >> i ) & 1u );
		out.used++;

		if ( out.used == 8 ) {

			out.bytes.push ( static_cast < uint8_t > ( out.current ) );
			out.current = 0;
			out.used = 0;

		}

	}

}

void render::bits_ue ( bit_writer& out, uint32_t value ) {

	uint32_t coded = value + 1;
	int32_t length = 0;

	for ( uint32_t rest = coded; rest > 1; rest >>= 1 )
		length++;

	bits_put ( out, 0, length );
	bits_put ( out, coded, length + 1 );

}

void render::bits_se ( bit_writer& out, int32_t value ) {

	bits_ue ( out, value > 0 ? static_cast < uint32_t > ( value * 2 - 1 ) : static_cast < uint32_t > ( -value * 2 ) );

}

void render::bits_align ( bit_writer& out ) {

	while ( out.used != 0 )
		bits_put ( out, 0, 1 );

}

void render::bits_trailing ( bit_writer& out ) {

	bits_put ( out, 1, 1 );
	bits_align ( out );

}

void render::nal_escape ( const base::list < uint8_t >& rbsp, uint8_t header, base::list < uint8_t >& out ) {

	int32_t zeros = 0;

	out.clear ( );
	out.reserve ( static_cast < size_t > ( rbsp.count ( ) ) + static_cast < size_t > ( rbsp.count ( ) ) / 64 + 8 );
	out.push ( header );

	for ( uint8_t value : rbsp ) {

		if ( zeros >= 2 && value <= 3 ) {

			out.push ( 3 );
			zeros = 0;

		}

		out.push ( value );
		zeros = value == 0 ? zeros + 1 : 0;

	}

}

bool render::video_begin ( video_writer& video, int32_t width, int32_t height, int32_t fps ) {

	if ( width < 16 || height < 16 || ( width & 1 ) || ( height & 1 ) || fps <= 0 )
		return false;

	video = video_writer ( );
	video.width = width;
	video.height = height;
	video.padded_width = ( width + 15 ) & ~15;
	video.padded_height = ( height + 15 ) & ~15;
	video.fps = fps;

	bit_writer sps;

	bits_put ( sps, 66, 8 );
	bits_put ( sps, 0xC0, 8 );
	bits_put ( sps, 51, 8 );
	bits_ue ( sps, 0 );
	bits_ue ( sps, 0 );
	bits_ue ( sps, 2 );
	bits_ue ( sps, 1 );
	bits_put ( sps, 0, 1 );
	bits_ue ( sps, static_cast < uint32_t > ( video.padded_width / 16 - 1 ) );
	bits_ue ( sps, static_cast < uint32_t > ( video.padded_height / 16 - 1 ) );
	bits_put ( sps, 1, 1 );
	bits_put ( sps, 1, 1 );

	bool cropped = video.padded_width != width || video.padded_height != height;

	bits_put ( sps, cropped ? 1 : 0, 1 );

	if ( cropped ) {

		bits_ue ( sps, 0 );
		bits_ue ( sps, static_cast < uint32_t > ( ( video.padded_width - width ) / 2 ) );
		bits_ue ( sps, 0 );
		bits_ue ( sps, static_cast < uint32_t > ( ( video.padded_height - height ) / 2 ) );

	}

	bits_put ( sps, 0, 1 );
	bits_trailing ( sps );
	nal_escape ( sps.bytes, 0x67, video.sps );

	bit_writer pps;

	bits_ue ( pps, 0 );
	bits_ue ( pps, 0 );
	bits_put ( pps, 0, 1 );
	bits_put ( pps, 0, 1 );
	bits_ue ( pps, 0 );
	bits_ue ( pps, 0 );
	bits_ue ( pps, 0 );
	bits_put ( pps, 0, 1 );
	bits_put ( pps, 0, 2 );
	bits_se ( pps, 0 );
	bits_se ( pps, 0 );
	bits_se ( pps, 0 );
	bits_put ( pps, 1, 1 );
	bits_put ( pps, 0, 1 );
	bits_put ( pps, 0, 1 );
	bits_trailing ( pps );
	nal_escape ( pps.bytes, 0x68, video.pps );

	return true;

}

void render::video_frame ( video_writer& video, const uint8_t* bgra ) {

	int32_t pw = video.padded_width;
	int32_t ph = video.padded_height;

	video.luma.resize ( static_cast < size_t > ( pw ) * static_cast < size_t > ( ph ) );
	video.blue.resize ( static_cast < size_t > ( pw / 2 ) * static_cast < size_t > ( ph / 2 ) );
	video.red.resize ( static_cast < size_t > ( pw / 2 ) * static_cast < size_t > ( ph / 2 ) );

	auto pixel = [ & ] ( int32_t x, int32_t y, int32_t channel ) {

		x = base::min ( x, video.width - 1 );
		y = base::min ( y, video.height - 1 );

		return static_cast < int32_t > ( bgra [ ( static_cast < size_t > ( y ) * static_cast < size_t > ( video.width ) + static_cast < size_t > ( x ) ) * 4 + static_cast < size_t > ( channel ) ] );

	};

	auto sample = [ ] ( int32_t value ) {

		return static_cast < uint8_t > ( base::clamp ( value, 1, 255 ) );

	};

	for ( int32_t y = 0; y < ph; y++ ) {

		for ( int32_t x = 0; x < pw; x++ ) {

			int32_t b = pixel ( x, y, 0 );
			int32_t g = pixel ( x, y, 1 );
			int32_t r = pixel ( x, y, 2 );

			video.luma [ static_cast < size_t > ( y ) * static_cast < size_t > ( pw ) + static_cast < size_t > ( x ) ] = sample ( ( ( 66 * r + 129 * g + 25 * b + 128 ) >> 8 ) + 16 );

		}

	}

	for ( int32_t y = 0; y < ph / 2; y++ ) {

		for ( int32_t x = 0; x < pw / 2; x++ ) {

			int32_t b = 0;
			int32_t g = 0;
			int32_t r = 0;

			for ( int32_t k = 0; k < 4; k++ ) {

				b += pixel ( x * 2 + ( k & 1 ), y * 2 + ( k >> 1 ), 0 );
				g += pixel ( x * 2 + ( k & 1 ), y * 2 + ( k >> 1 ), 1 );
				r += pixel ( x * 2 + ( k & 1 ), y * 2 + ( k >> 1 ), 2 );

			}

			b = ( b + 2 ) / 4;
			g = ( g + 2 ) / 4;
			r = ( r + 2 ) / 4;

			size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( pw / 2 ) + static_cast < size_t > ( x );

			video.blue [ at ] = sample ( ( ( -38 * r - 74 * g + 112 * b + 128 ) >> 8 ) + 128 );
			video.red [ at ] = sample ( ( ( 112 * r - 94 * g - 18 * b + 128 ) >> 8 ) + 128 );

		}

	}

	bit_writer slice;
	int32_t frame = video.sizes.count ( );

	slice.bytes.reserve ( static_cast < size_t > ( pw ) * static_cast < size_t > ( ph ) * 3 / 2 + static_cast < size_t > ( pw * ph / 256 ) * 2 + 64 );
	bits_ue ( slice, 0 );
	bits_ue ( slice, 7 );
	bits_ue ( slice, 0 );
	bits_put ( slice, 0, 4 );
	bits_ue ( slice, static_cast < uint32_t > ( frame & 0xFFFF ) );
	bits_put ( slice, 0, 1 );
	bits_put ( slice, 0, 1 );
	bits_se ( slice, 0 );
	bits_ue ( slice, 1 );

	for ( int32_t my = 0; my < ph / 16; my++ ) {

		for ( int32_t mx = 0; mx < pw / 16; mx++ ) {

			bits_ue ( slice, video_pcm_type );
			bits_align ( slice );

			for ( int32_t y = 0; y < 16; y++ )
				for ( int32_t x = 0; x < 16; x++ )
					slice.bytes.push ( video.luma [ static_cast < size_t > ( my * 16 + y ) * static_cast < size_t > ( pw ) + static_cast < size_t > ( mx * 16 + x ) ] );

			const base::list < uint8_t >* planes [ 2 ] = { &video.blue, &video.red };

			for ( const base::list < uint8_t >* plane : planes )
				for ( int32_t y = 0; y < 8; y++ )
					for ( int32_t x = 0; x < 8; x++ )
						slice.bytes.push ( ( *plane ) [ static_cast < size_t > ( my * 8 + y ) * static_cast < size_t > ( pw / 2 ) + static_cast < size_t > ( mx * 8 + x ) ] );

		}

	}

	bits_trailing ( slice );

	base::list < uint8_t > nal;

	nal_escape ( slice.bytes, 0x65, nal );

	uint32_t length = static_cast < uint32_t > ( nal.count ( ) );

	box_u32 ( video.media, length );

	for ( uint8_t value : nal )
		video.media.push ( value );

	video.sizes.push ( length + 4 );

}

void render::box_u32 ( base::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value >> 24 ) );
	out.push ( static_cast < uint8_t > ( value >> 16 ) );
	out.push ( static_cast < uint8_t > ( value >> 8 ) );
	out.push ( static_cast < uint8_t > ( value ) );

}

void render::box_u16 ( base::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value >> 8 ) );
	out.push ( static_cast < uint8_t > ( value ) );

}

void render::box_tag ( base::list < uint8_t >& out, const char* tag ) {

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( tag [ i ] ) );

}

size_t render::box_open ( base::list < uint8_t >& out, const char* tag ) {

	size_t start = out.size ( );

	box_u32 ( out, 0 );
	box_tag ( out, tag );

	return start;

}

void render::box_close ( base::list < uint8_t >& out, size_t start ) {

	uint32_t size = static_cast < uint32_t > ( out.size ( ) - start );

	out [ start ] = static_cast < uint8_t > ( size >> 24 );
	out [ start + 1 ] = static_cast < uint8_t > ( size >> 16 );
	out [ start + 2 ] = static_cast < uint8_t > ( size >> 8 );
	out [ start + 3 ] = static_cast < uint8_t > ( size );

}

void render::box_matrix ( base::list < uint8_t >& out ) {

	const uint32_t matrix [ 9 ] = { 0x00010000u, 0, 0, 0, 0x00010000u, 0, 0, 0, 0x40000000u };

	for ( uint32_t value : matrix )
		box_u32 ( out, value );

}

void render::video_finish ( const video_writer& video, base::list < uint8_t >& out ) {

	uint32_t frames = static_cast < uint32_t > ( video.sizes.count ( ) );
	uint32_t delta = video_timescale / static_cast < uint32_t > ( video.fps );
	uint32_t duration = frames * delta;

	out.clear ( );

	size_t ftyp = box_open ( out, "ftyp" );

	box_tag ( out, "isom" );
	box_u32 ( out, 512 );
	box_tag ( out, "isom" );
	box_tag ( out, "iso2" );
	box_tag ( out, "avc1" );
	box_tag ( out, "mp41" );
	box_close ( out, ftyp );

	size_t mdat = box_open ( out, "mdat" );
	uint32_t media_at = static_cast < uint32_t > ( out.size ( ) );

	out.reserve ( out.size ( ) + video.media.size ( ) + 4096 );

	for ( uint8_t value : video.media )
		out.push ( value );

	box_close ( out, mdat );

	size_t moov = box_open ( out, "moov" );
	size_t mvhd = box_open ( out, "mvhd" );

	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_u32 ( out, video_timescale );
	box_u32 ( out, duration );
	box_u32 ( out, 0x00010000u );
	box_u16 ( out, 0x0100 );
	box_u16 ( out, 0 );
	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_matrix ( out );

	for ( int32_t i = 0; i < 6; i++ )
		box_u32 ( out, 0 );

	box_u32 ( out, 2 );
	box_close ( out, mvhd );

	size_t trak = box_open ( out, "trak" );
	size_t tkhd = box_open ( out, "tkhd" );

	box_u32 ( out, 3 );
	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_u32 ( out, 1 );
	box_u32 ( out, 0 );
	box_u32 ( out, duration );
	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_u16 ( out, 0 );
	box_u16 ( out, 0 );
	box_u16 ( out, 0 );
	box_u16 ( out, 0 );
	box_matrix ( out );
	box_u32 ( out, static_cast < uint32_t > ( video.width ) << 16 );
	box_u32 ( out, static_cast < uint32_t > ( video.height ) << 16 );
	box_close ( out, tkhd );

	size_t mdia = box_open ( out, "mdia" );
	size_t mdhd = box_open ( out, "mdhd" );

	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_u32 ( out, video_timescale );
	box_u32 ( out, duration );
	box_u16 ( out, 0x55C4 );
	box_u16 ( out, 0 );
	box_close ( out, mdhd );

	size_t hdlr = box_open ( out, "hdlr" );
	const char* handler_name = "VideoHandler";

	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_tag ( out, "vide" );
	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_u32 ( out, 0 );

	for ( const char* at = handler_name; *at; at++ )
		out.push ( static_cast < uint8_t > ( *at ) );

	out.push ( 0 );
	box_close ( out, hdlr );

	size_t minf = box_open ( out, "minf" );
	size_t vmhd = box_open ( out, "vmhd" );

	box_u32 ( out, 1 );
	box_u16 ( out, 0 );
	box_u16 ( out, 0 );
	box_u16 ( out, 0 );
	box_u16 ( out, 0 );
	box_close ( out, vmhd );

	size_t dinf = box_open ( out, "dinf" );
	size_t dref = box_open ( out, "dref" );

	box_u32 ( out, 0 );
	box_u32 ( out, 1 );

	size_t url = box_open ( out, "url " );

	box_u32 ( out, 1 );
	box_close ( out, url );
	box_close ( out, dref );
	box_close ( out, dinf );

	size_t stbl = box_open ( out, "stbl" );
	size_t stsd = box_open ( out, "stsd" );

	box_u32 ( out, 0 );
	box_u32 ( out, 1 );

	size_t avc1 = box_open ( out, "avc1" );

	box_u32 ( out, 0 );
	box_u16 ( out, 0 );
	box_u16 ( out, 1 );
	box_u16 ( out, 0 );
	box_u16 ( out, 0 );
	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_u16 ( out, static_cast < uint32_t > ( video.width ) );
	box_u16 ( out, static_cast < uint32_t > ( video.height ) );
	box_u32 ( out, 0x00480000u );
	box_u32 ( out, 0x00480000u );
	box_u32 ( out, 0 );
	box_u16 ( out, 1 );

	for ( int32_t i = 0; i < 32; i++ )
		out.push ( 0 );

	box_u16 ( out, 0x0018 );
	box_u16 ( out, 0xFFFF );

	size_t avcc = box_open ( out, "avcC" );

	out.push ( 1 );
	out.push ( video.sps [ 1 ] );
	out.push ( video.sps [ 2 ] );
	out.push ( video.sps [ 3 ] );
	out.push ( 0xFF );
	out.push ( 0xE1 );
	box_u16 ( out, static_cast < uint32_t > ( video.sps.count ( ) ) );

	for ( uint8_t value : video.sps )
		out.push ( value );

	out.push ( 1 );
	box_u16 ( out, static_cast < uint32_t > ( video.pps.count ( ) ) );

	for ( uint8_t value : video.pps )
		out.push ( value );

	box_close ( out, avcc );
	box_close ( out, avc1 );
	box_close ( out, stsd );

	size_t stts = box_open ( out, "stts" );

	box_u32 ( out, 0 );
	box_u32 ( out, 1 );
	box_u32 ( out, frames );
	box_u32 ( out, delta );
	box_close ( out, stts );

	size_t stsc = box_open ( out, "stsc" );

	box_u32 ( out, 0 );
	box_u32 ( out, 1 );
	box_u32 ( out, 1 );
	box_u32 ( out, frames );
	box_u32 ( out, 1 );
	box_close ( out, stsc );

	size_t stsz = box_open ( out, "stsz" );

	box_u32 ( out, 0 );
	box_u32 ( out, 0 );
	box_u32 ( out, frames );

	for ( uint32_t size : video.sizes )
		box_u32 ( out, size );

	box_close ( out, stsz );

	size_t stco = box_open ( out, "stco" );

	box_u32 ( out, 0 );
	box_u32 ( out, 1 );
	box_u32 ( out, media_at );
	box_close ( out, stco );
	box_close ( out, stbl );
	box_close ( out, minf );
	box_close ( out, mdia );
	box_close ( out, trak );
	box_close ( out, moov );

}