#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "assets/audio/wave/wave.h"

namespace assets {

	struct mp3_bits {

		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t pos = 0;

	};

	struct mp3_header {

		bool lsf = false;
		bool mpeg25 = false;
		bool crc = false;
		int32_t bitrate = 0;
		int32_t rate = 0;
		int32_t rate_index = 0;
		int32_t band_set = 0;
		bool padding = false;
		int32_t mode = 0;
		int32_t mode_extension = 0;
		int32_t channels = 0;
		int32_t length = 0;
		int32_t side_size = 0;

	};

	struct mp3_channel {

		int32_t part23 = 0;
		int32_t big_values = 0;
		int32_t global_gain = 0;
		int32_t scalefac_compress = 0;
		bool window_switching = false;
		int32_t block_type = 0;
		bool mixed = false;
		int32_t table [ 3 ] = { };
		int32_t subblock_gain [ 3 ] = { };
		int32_t region0 = 0;
		int32_t region1 = 0;
		bool preflag = false;
		bool scalefac_scale = false;
		int32_t count1_table = 0;

	};

	struct mp3_side {

		int32_t main_begin = 0;
		int32_t scfsi [ 2 ] [ 4 ] = { };
		mp3_channel granule [ 2 ] [ 2 ];

	};

	struct mp3_state {

		base::list < uint8_t > reservoir;
		float overlap [ 2 ] [ 32 ] [ 18 ] = { };
		float synth [ 2 ] [ 1024 ] = { };
		int32_t synth_at [ 2 ] = { };
		int32_t scale_long [ 2 ] [ 22 ] = { };
		int32_t scale_short [ 2 ] [ 13 ] [ 3 ] = { };
		int32_t is_max [ 2 ] = { };
		float lines [ 2 ] [ 576 ] = { };
		int32_t quant [ 2 ] [ 576 ] = { };
		int32_t nonzero [ 2 ] = { };
		float hybrid [ 2 ] [ 32 ] [ 18 ] = { };
		float long_cos [ 36 ] [ 18 ] = { };
		float short_cos [ 12 ] [ 6 ] = { };
		float windows [ 4 ] [ 36 ] = { };
		float matrix [ 64 ] [ 32 ] = { };
		float alias_cs [ 8 ] = { };
		float alias_ca [ 8 ] = { };
		base::list < float > power;

	};

	extern const uint16_t mp3_tree_start [ 34 ];

	extern const uint8_t mp3_linbits [ 34 ];

	extern const uint16_t mp3_bitrates [ 2 ] [ 15 ];

	extern const uint16_t mp3_rates [ 3 ] [ 3 ];

	extern const uint16_t mp3_long_bands [ 9 ] [ 23 ];

	extern const uint16_t mp3_short_bands [ 9 ] [ 14 ];

	extern const uint8_t mp3_pretab [ 22 ];

	extern const uint8_t mp3_slen [ 16 ] [ 2 ];

	extern const uint8_t mp3_lsf_blocks [ 6 ] [ 3 ] [ 4 ];

	extern const float mp3_alias_ci [ 8 ];

	bool read_mp3_header ( const uint8_t* data, int64_t size, mp3_header& out );

	uint32_t mp3_read ( mp3_bits& bits, int32_t count );

	void mp3_prepare ( mp3_state& state );

	void mp3_side_info ( mp3_bits& bits, const mp3_header& header, mp3_side& side );

	void mp3_scalefactors ( mp3_bits& bits, const mp3_header& header, const mp3_side& side, int32_t gr, int32_t ch, mp3_state& state, mp3_channel& info );

	bool mp3_huffman_pair ( mp3_bits& bits, int32_t table, int32_t& x, int32_t& y );

	void mp3_huffman ( mp3_bits& bits, const mp3_header& header, const mp3_channel& info, int64_t end, int32_t ch, mp3_state& state );

	void mp3_requantize ( const mp3_header& header, const mp3_channel& info, int32_t ch, mp3_state& state );

	void mp3_stereo ( const mp3_header& header, const mp3_channel& right, mp3_state& state );

	void mp3_reorder ( const mp3_header& header, const mp3_channel& info, int32_t ch, mp3_state& state );

	void mp3_antialias ( const mp3_channel& info, int32_t ch, mp3_state& state );

	void mp3_hybrid ( const mp3_channel& info, int32_t ch, mp3_state& state );

	void mp3_synthesis ( int32_t ch, int32_t channels, mp3_state& state, sound_pcm& out, int64_t at );

	bool decode_mp3 ( const uint8_t* data, uint64_t size, sound_pcm& out );

}