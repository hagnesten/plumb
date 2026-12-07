#pragma once

#include "base/types/types.h"

namespace platform {

	struct audio_out {

		uint64_t device = 0;
		alignas ( 8 ) uint8_t header [ 64 ] = { };
		bool queued = false;
		int64_t start = 0;
		int64_t frames = 0;
		int32_t rate = 0;

	};

	bool audio_play ( audio_out& out, const int16_t* samples, int64_t frames, int32_t channels, int32_t rate, int64_t start );

	void audio_stop ( audio_out& out );

	bool audio_playing ( const audio_out& out );

	int64_t audio_position ( const audio_out& out );

}