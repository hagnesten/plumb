#include "platform/audio/audio.h"

#if defined ( _WIN32 )

#include <windows.h>
#include <mmsystem.h>

bool platform::audio_play ( audio_out& out, const int16_t* samples, int64_t frames, int32_t channels, int32_t rate, int64_t start ) {

	audio_stop ( out );

	if ( !samples || frames <= 0 || start >= frames || channels < 1 || channels > 2 || rate <= 0 )
		return false;

	static_assert ( sizeof ( WAVEHDR ) <= sizeof ( out.header ), "header room" );

	WAVEFORMATEX format = { };
	HWAVEOUT device = nullptr;

	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nChannels = static_cast < WORD > ( channels );
	format.nSamplesPerSec = static_cast < DWORD > ( rate );
	format.wBitsPerSample = 16;
	format.nBlockAlign = static_cast < WORD > ( channels * 2 );
	format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;

	if ( waveOutOpen ( &device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL ) != MMSYSERR_NOERROR )
		return false;

	WAVEHDR* header = reinterpret_cast < WAVEHDR* > ( out.header );

	*header = WAVEHDR ( );
	header->lpData = reinterpret_cast < LPSTR > ( const_cast < int16_t* > ( samples + start * channels ) );
	header->dwBufferLength = static_cast < DWORD > ( ( frames - start ) * channels * 2 );

	if ( waveOutPrepareHeader ( device, header, sizeof ( WAVEHDR ) ) != MMSYSERR_NOERROR || waveOutWrite ( device, header, sizeof ( WAVEHDR ) ) != MMSYSERR_NOERROR ) {

		waveOutUnprepareHeader ( device, header, sizeof ( WAVEHDR ) );
		waveOutClose ( device );

		return false;

	}

	out.device = reinterpret_cast < uint64_t > ( device );
	out.queued = true;
	out.start = start;
	out.frames = frames;
	out.rate = rate;

	return true;

}

void platform::audio_stop ( audio_out& out ) {

	if ( !out.device )
		return;

	HWAVEOUT device = reinterpret_cast < HWAVEOUT > ( out.device );
	WAVEHDR* header = reinterpret_cast < WAVEHDR* > ( out.header );

	waveOutReset ( device );

	if ( out.queued )
		waveOutUnprepareHeader ( device, header, sizeof ( WAVEHDR ) );

	waveOutClose ( device );
	out.device = 0;
	out.queued = false;

}

bool platform::audio_playing ( const audio_out& out ) {

	if ( !out.device || !out.queued )
		return false;

	const WAVEHDR* header = reinterpret_cast < const WAVEHDR* > ( out.header );

	return ( header->dwFlags & WHDR_DONE ) == 0;

}

int64_t platform::audio_position ( const audio_out& out ) {

	if ( !out.device )
		return out.start;

	MMTIME time = { };

	time.wType = TIME_SAMPLES;

	if ( waveOutGetPosition ( reinterpret_cast < HWAVEOUT > ( out.device ), &time, sizeof ( time ) ) != MMSYSERR_NOERROR || time.wType != TIME_SAMPLES )
		return out.start;

	int64_t at = out.start + static_cast < int64_t > ( time.u.sample );

	return at < out.frames ? at : out.frames;

}

#else

bool platform::audio_play ( audio_out& out, const int16_t* samples, int64_t frames, int32_t channels, int32_t rate, int64_t start ) {

	out.start = start;

	return samples && frames > 0 && channels > 0 && rate > 0 && false;

}

void platform::audio_stop ( audio_out& out ) {

	out.queued = false;

}

bool platform::audio_playing ( const audio_out& out ) {

	return out.queued;

}

int64_t platform::audio_position ( const audio_out& out ) {

	return out.start;

}

#endif