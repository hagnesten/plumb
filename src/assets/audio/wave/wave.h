#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	struct sound_pcm {

		int32_t rate = 0;
		int32_t channels = 0;
		base::list < int16_t > samples;

	};

	extern const int32_t adpcm_adapt [ 16 ];

	extern const int32_t adpcm_coef1 [ 7 ];

	extern const int32_t adpcm_coef2 [ 7 ];

	int64_t sound_frames ( const sound_pcm& sound );

	void build_wav ( const sound_pcm& sound, base::list < uint8_t >& out );

	bool decode_ms_adpcm ( const uint8_t* data, uint64_t size, int32_t channels, int32_t block_align, sound_pcm& out );

}