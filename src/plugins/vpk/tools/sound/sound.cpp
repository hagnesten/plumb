#include "plugins/vpk/tools/sound/sound.h"
#include "base/files/files.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

void vpk::browser::assets_load_sound_view ( ) {

	assets_sound_stop ( );
	assets_is_vsnd = false;
	assets_has_pcm = false;
	assets_pcm = assets::sound_pcm ( );
	assets_wave.clear ( );
	assets_play_at = 0;

	const uint8_t* data = assets_bytes.data ( );
	uint64_t size = static_cast < uint64_t > ( assets_bytes.count ( ) );

	assets_is_vsnd = assets::read_vsnd ( data, size, assets_vsnd );

	if ( !assets_is_vsnd )
		return;

	assets_has_pcm = assets_vsnd.format != assets::vsnd_format::GRAPH && assets::decode_vsnd ( data, size, assets_vsnd, assets_pcm );

	if ( assets_has_pcm )
		assets_sound_wave ( );

}

void vpk::browser::assets_sound_wave ( ) {

	int32_t channels = base::max ( assets_pcm.channels, 1 );
	int64_t frames = assets::sound_frames ( assets_pcm );

	assets_wave.resize ( static_cast < size_t > ( channels * sound_wave_buckets * 2 ) );

	for ( int32_t ch = 0; ch < channels; ch++ ) {

		for ( int32_t b = 0; b < sound_wave_buckets; b++ ) {

			int64_t from = frames * b / sound_wave_buckets;
			int64_t to = base::max ( frames * ( b + 1 ) / sound_wave_buckets, from + 1 );
			int16_t low = 0;
			int16_t high = 0;

			for ( int64_t f = from; f < to && f < frames; f++ ) {

				int16_t value = assets_pcm.samples [ static_cast < size_t > ( f * channels + ch ) ];

				low = base::min ( low, value );
				high = base::max ( high, value );

			}

			size_t at = static_cast < size_t > ( ( ch * sound_wave_buckets + b ) * 2 );

			assets_wave [ at ] = low;
			assets_wave [ at + 1 ] = high;

		}

	}

}

void vpk::browser::assets_sound_play ( int64_t from ) {

	int64_t frames = assets::sound_frames ( assets_pcm );

	if ( !assets_has_pcm || frames <= 0 )
		return;

	assets_play_at = from >= frames ? 0 : base::max ( from, static_cast < int64_t > ( 0 ) );

	if ( !platform::audio_play ( assets_audio, assets_pcm.samples.data ( ), frames, assets_pcm.channels, assets_pcm.rate, assets_play_at ) )
		assets_note.set ( L"No audio output device is available." );

}

void vpk::browser::assets_sound_stop ( ) {

	if ( assets_audio.device )
		assets_play_at = platform::audio_position ( assets_audio );

	platform::audio_stop ( assets_audio );

}

int64_t vpk::browser::assets_sound_position ( ) {

	if ( !assets_audio.device )
		return assets_play_at;

	if ( !platform::audio_playing ( assets_audio ) ) {

		platform::audio_stop ( assets_audio );

		if ( assets_play_loop ) {

			assets_sound_play ( 0 );

			return 0;

		}

		assets_play_at = 0;

		return 0;

	}

	return platform::audio_position ( assets_audio );

}

void vpk::browser::assets_export_sound ( ) {

	if ( !assets_has_pcm || assets_pick < 0 )
		return;

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to export into first." );

		return;

	}

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( );
	const wchar_t* leaf = path;
	base::writer target;
	base::list < uint8_t > wav;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	target.add ( assets_folder.text ).add ( L"\\" );

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		target.add ( *at );

	target.add ( L".wav" );
	assets::build_wav ( assets_pcm, wav );

	bool written = files::write ( target.text ( ), reinterpret_cast < const char* > ( wav.data ( ) ), static_cast < int32_t > ( wav.count ( ) ) );

	assets_note.set ( written ? base::writer ( ).add ( L"Saved " ).add ( target.text ( ) ).text ( ) : L"The sound could not be written. Check that the folder exists." );

}