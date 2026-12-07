#pragma once

#include "base/types/types.h"
#include "base/text/text.h"
#include "assets/audio/wave/wave.h"

namespace assets {

	enum class vsnd_format : int32_t {

		NONE,
		PCM16,
		PCM8,
		MP3,
		ADPCM,
		GRAPH,

	};

	struct vsnd_info {

		vsnd_format format = vsnd_format::NONE;
		int32_t rate = 0;
		int32_t channels = 0;
		int64_t sample_count = 0;
		double duration = 0.0;
		int64_t loop_start = -1;
		int64_t loop_end = 0;
		uint64_t payload = 0;
		uint64_t payload_size = 0;
		base::text container;

	};

	constexpr int32_t mp3_encoder_delay = 529;

	const wchar_t* vsnd_format_name ( vsnd_format format );

	bool read_vsnd ( const uint8_t* data, uint64_t size, vsnd_info& out );

	bool decode_vsnd ( const uint8_t* data, uint64_t size, const vsnd_info& info, sound_pcm& out );

}