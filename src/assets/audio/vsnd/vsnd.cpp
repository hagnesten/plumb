#include "assets/audio/vsnd/vsnd.h"
#include "assets/audio/mp3/mp3.h"
#include "assets/resource/resource.h"
#include "assets/source2/source2.h"
#include "assets/kv3/kv3.h"
#include "assets/model/model.h"
#include "assets/anim/anim.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

const wchar_t* assets::vsnd_format_name ( vsnd_format format ) {

	switch ( format ) {

		case vsnd_format::PCM16: return L"PCM 16-bit";
		case vsnd_format::PCM8: return L"PCM 8-bit";
		case vsnd_format::MP3: return L"MP3";
		case vsnd_format::ADPCM: return L"MS ADPCM";
		case vsnd_format::GRAPH: return L"Sound graph";
		default: return L"Unknown";

	}

}

bool assets::read_vsnd ( const uint8_t* data, uint64_t size, vsnd_info& out ) {

	out = vsnd_info ( );

	resource_info resource;

	if ( !read_resource ( data, size, resource ) || resource.file_size > size )
		return false;

	out.payload = resource.file_size;
	out.payload_size = size - resource.file_size;

	uint64_t offset = 0;
	uint64_t length = 0;
	kv3_document control;

	if ( find_resource_block ( data, size, "CTRL", offset, length ) && length > 0 && parse_kv3 ( data + offset, length, control ) ) {

		const wchar_t* container = kv3_string ( control, 0, L"_class" );
		int32_t sound = kv3_child ( control, 0, L"m_vSound" );

		if ( container )
			out.container.set ( container );

		if ( sound < 0 ) {

			out.format = vsnd_format::GRAPH;

			return true;

		}

		const wchar_t* format = kv3_string ( control, sound, L"m_nFormat" );

		out.rate = static_cast < int32_t > ( kv3_real ( control, sound, L"m_nRate", 0.0 ) );
		out.channels = static_cast < int32_t > ( kv3_real ( control, sound, L"m_nChannels", 0.0 ) );
		out.sample_count = static_cast < int64_t > ( kv3_real ( control, sound, L"m_nSampleCount", 0.0 ) );
		out.duration = kv3_real ( control, sound, L"m_flDuration", 0.0 );
		out.loop_start = static_cast < int64_t > ( kv3_real ( control, sound, L"m_nLoopStart", -1.0 ) );
		out.loop_end = static_cast < int64_t > ( kv3_real ( control, sound, L"m_nLoopEnd", 0.0 ) );

		if ( format && base::same_text ( format, L"MP3" ) )
			out.format = vsnd_format::MP3;
		else if ( format && base::same_text ( format, L"PCM16" ) )
			out.format = vsnd_format::PCM16;
		else if ( format && base::same_text ( format, L"PCM8" ) )
			out.format = vsnd_format::PCM8;
		else if ( format && base::same_text ( format, L"ADPCM" ) )
			out.format = vsnd_format::ADPCM;

		if ( out.payload_size == 0 )
			out.format = vsnd_format::GRAPH;

		return true;

	}

	if ( find_resource_block ( data, size, "DATA", offset, length ) && length >= 16 ) {

		const uint8_t* at = data + offset;
		uint32_t packed = read_u32 ( at );
		uint32_t type = ( packed >> 16 ) & 3;

		out.rate = static_cast < int32_t > ( packed & 0xFFFF );
		out.channels = static_cast < int32_t > ( ( packed >> 24 ) & 3 );
		out.loop_start = static_cast < int32_t > ( read_u32 ( at + 4 ) );
		out.sample_count = read_u32 ( at + 8 );

		out.duration = read_float_bits ( at + 12 );
		out.format = type == 2 ? vsnd_format::MP3 : ( type == 3 ? vsnd_format::ADPCM : ( type == 1 ? vsnd_format::PCM8 : vsnd_format::PCM16 ) );

		if ( out.payload_size == 0 )
			out.format = vsnd_format::GRAPH;

		return true;

	}

	return false;

}

bool assets::decode_vsnd ( const uint8_t* data, uint64_t size, const vsnd_info& info, sound_pcm& out ) {

	out = sound_pcm ( );

	if ( info.payload + info.payload_size > size || info.payload_size == 0 )
		return false;

	const uint8_t* payload = data + info.payload;
	uint64_t bytes = info.payload_size;
	int32_t channels = base::max ( info.channels, 1 );

	if ( info.format == vsnd_format::PCM16 ) {

		out.rate = info.rate;
		out.channels = channels;
		out.samples.resize ( static_cast < size_t > ( bytes / 2 ) );

		for ( uint64_t i = 0; i < bytes / 2; i++ )
			out.samples [ static_cast < size_t > ( i ) ] = static_cast < int16_t > ( payload [ i * 2 ] | ( payload [ i * 2 + 1 ] << 8 ) );

		return !out.samples.empty ( );

	}

	if ( info.format == vsnd_format::PCM8 ) {

		out.rate = info.rate;
		out.channels = channels;
		out.samples.resize ( static_cast < size_t > ( bytes ) );

		for ( uint64_t i = 0; i < bytes; i++ )
			out.samples [ static_cast < size_t > ( i ) ] = static_cast < int16_t > ( ( static_cast < int32_t > ( payload [ i ] ) - 128 ) << 8 );

		return !out.samples.empty ( );

	}

	if ( info.format == vsnd_format::ADPCM ) {

		int32_t best_align = 512 * channels;
		int64_t best_error = -1;

		for ( int32_t align = 128 * channels; align <= 8192 * channels; align *= 2 ) {

			int64_t per_block = ( align - 7 * channels ) * 2 / channels + 2;
			int64_t blocks = static_cast < int64_t > ( bytes ) / align;
			int64_t error = blocks * per_block - info.sample_count;

			error = error < 0 ? -error : error;

			if ( best_error < 0 || error < best_error ) {

				best_error = error;
				best_align = align;

			}

		}

		out.rate = info.rate;

		return decode_ms_adpcm ( payload, bytes, channels, best_align, out );

	}

	if ( info.format != vsnd_format::MP3 || !decode_mp3 ( payload, bytes, out ) )
		return false;

	int64_t frames = sound_frames ( out );

	if ( info.sample_count > 0 && frames > info.sample_count ) {

		int64_t skip = base::min ( static_cast < int64_t > ( mp3_encoder_delay ), frames - info.sample_count );
		size_t from = static_cast < size_t > ( skip * out.channels );
		size_t keep = static_cast < size_t > ( info.sample_count * out.channels );

		for ( size_t i = 0; i < keep; i++ )
			out.samples [ i ] = out.samples [ i + from ];

		out.samples.resize ( keep );

	}

	return true;

}