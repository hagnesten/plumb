#include "assets/audio/mp3/mp3.h"
#include "assets/audio/spec/spec.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

const uint16_t assets::mp3_tree_start [ 34 ] = { 0, 0, 7, 24, 0, 41, 72, 103, 174, 245, 316, 443, 570, 697, 0, 1208, 1719, 1719, 1719, 1719, 1719, 1719, 1719, 1719, 2230, 2230, 2230, 2230, 2230, 2230, 2230, 2230, 2742, 2773 };

const uint8_t assets::mp3_linbits [ 34 ] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 6, 8, 10, 13, 4, 5, 6, 7, 8, 9, 11, 13, 0, 0 };

const uint16_t assets::mp3_bitrates [ 2 ] [ 15 ] = {

	{ 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320 },
	{ 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160 },

};

const uint16_t assets::mp3_rates [ 3 ] [ 3 ] = {

	{ 44100, 48000, 32000 },
	{ 22050, 24000, 16000 },
	{ 11025, 12000, 8000 },

};

const uint16_t assets::mp3_long_bands [ 9 ] [ 23 ] = {

	{ 0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 52, 62, 74, 90, 110, 134, 162, 196, 238, 288, 342, 418, 576 },
	{ 0, 4, 8, 12, 16, 20, 24, 30, 36, 42, 50, 60, 72, 88, 106, 128, 156, 190, 230, 276, 330, 384, 576 },
	{ 0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 54, 66, 82, 102, 126, 156, 194, 240, 296, 364, 448, 550, 576 },
	{ 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576 },
	{ 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 114, 136, 162, 194, 232, 278, 332, 394, 464, 540, 576 },
	{ 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576 },
	{ 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576 },
	{ 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576 },
	{ 0, 12, 24, 36, 48, 60, 72, 88, 108, 132, 160, 192, 232, 280, 336, 400, 476, 566, 568, 570, 572, 574, 576 },

};

const uint16_t assets::mp3_short_bands [ 9 ] [ 14 ] = {

	{ 0, 4, 8, 12, 16, 22, 30, 40, 52, 66, 84, 106, 136, 192 },
	{ 0, 4, 8, 12, 16, 22, 28, 38, 50, 64, 80, 100, 126, 192 },
	{ 0, 4, 8, 12, 16, 22, 30, 42, 58, 78, 104, 138, 180, 192 },
	{ 0, 4, 8, 12, 18, 24, 32, 42, 56, 74, 100, 132, 174, 192 },
	{ 0, 4, 8, 12, 18, 26, 36, 48, 62, 80, 104, 136, 180, 192 },
	{ 0, 4, 8, 12, 18, 26, 36, 48, 62, 80, 104, 134, 174, 192 },
	{ 0, 4, 8, 12, 18, 26, 36, 48, 62, 80, 104, 134, 174, 192 },
	{ 0, 4, 8, 12, 18, 26, 36, 48, 62, 80, 104, 134, 174, 192 },
	{ 0, 8, 16, 24, 36, 52, 72, 96, 124, 160, 162, 164, 166, 192 },

};

const uint8_t assets::mp3_pretab [ 22 ] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 3, 2, 0 };

const uint8_t assets::mp3_slen [ 16 ] [ 2 ] = {

	{ 0, 0 }, { 0, 1 }, { 0, 2 }, { 0, 3 }, { 3, 0 }, { 1, 1 }, { 1, 2 }, { 1, 3 },
	{ 2, 1 }, { 2, 2 }, { 2, 3 }, { 3, 1 }, { 3, 2 }, { 3, 3 }, { 4, 2 }, { 4, 3 },

};

const uint8_t assets::mp3_lsf_blocks [ 6 ] [ 3 ] [ 4 ] = {

	{ { 6, 5, 5, 5 }, { 9, 9, 9, 9 }, { 6, 9, 9, 9 } },
	{ { 6, 5, 7, 3 }, { 9, 9, 12, 6 }, { 6, 9, 12, 6 } },
	{ { 11, 10, 0, 0 }, { 18, 18, 0, 0 }, { 15, 18, 0, 0 } },
	{ { 7, 7, 7, 0 }, { 12, 12, 12, 0 }, { 6, 15, 12, 0 } },
	{ { 6, 6, 6, 3 }, { 12, 9, 9, 6 }, { 6, 12, 9, 6 } },
	{ { 8, 8, 5, 0 }, { 15, 12, 9, 0 }, { 6, 18, 9, 0 } },

};

const float assets::mp3_alias_ci [ 8 ] = { -0.6f, -0.535f, -0.33f, -0.185f, -0.095f, -0.041f, -0.0142f, -0.0037f };

bool assets::read_mp3_header ( const uint8_t* data, int64_t size, mp3_header& out ) {

	if ( size < 4 || data [ 0 ] != 0xFF || ( data [ 1 ] & 0xE0 ) != 0xE0 )
		return false;

	int32_t version = ( data [ 1 ] >> 3 ) & 3;
	int32_t layer = ( data [ 1 ] >> 1 ) & 3;
	int32_t bitrate_index = data [ 2 ] >> 4;
	int32_t rate_index = ( data [ 2 ] >> 2 ) & 3;

	if ( version == 1 || layer != 1 || bitrate_index == 0 || bitrate_index == 15 || rate_index == 3 )
		return false;

	int32_t family = version == 3 ? 0 : ( version == 2 ? 1 : 2 );

	out.lsf = version != 3;
	out.mpeg25 = version == 0;
	out.crc = ( data [ 1 ] & 1 ) == 0;
	out.bitrate = mp3_bitrates [ out.lsf ? 1 : 0 ] [ bitrate_index ];
	out.rate = mp3_rates [ family ] [ rate_index ];
	out.rate_index = rate_index;
	out.band_set = family * 3 + rate_index;
	out.padding = ( data [ 2 ] >> 1 ) & 1;
	out.mode = data [ 3 ] >> 6;
	out.mode_extension = ( data [ 3 ] >> 4 ) & 3;
	out.channels = out.mode == 3 ? 1 : 2;
	out.length = ( out.lsf ? 72000 : 144000 ) * out.bitrate / out.rate + ( out.padding ? 1 : 0 );
	out.side_size = out.lsf ? ( out.channels == 1 ? 9 : 17 ) : ( out.channels == 1 ? 17 : 32 );

	return out.length > 4 + out.side_size;

}

uint32_t assets::mp3_read ( mp3_bits& bits, int32_t count ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t at = bits.pos++;
		uint32_t bit = at >= 0 && ( at >> 3 ) < bits.size ? ( bits.data [ at >> 3 ] >> ( 7 - ( at & 7 ) ) ) & 1 : 0;

		value = ( value << 1 ) | bit;

	}

	return value;

}

void assets::mp3_prepare ( mp3_state& state ) {

	float pi = math::pi;

	for ( int32_t i = 0; i < 36; i++ )
		for ( int32_t k = 0; k < 18; k++ )
			state.long_cos [ i ] [ k ] = math::cos ( pi / 72.0f * static_cast < float > ( ( 2 * i + 1 + 18 ) * ( 2 * k + 1 ) ) );

	for ( int32_t i = 0; i < 12; i++ )
		for ( int32_t k = 0; k < 6; k++ )
			state.short_cos [ i ] [ k ] = math::cos ( pi / 24.0f * static_cast < float > ( ( 2 * i + 1 + 6 ) * ( 2 * k + 1 ) ) );

	for ( int32_t i = 0; i < 36; i++ ) {

		float wide = math::sin ( pi / 36.0f * ( static_cast < float > ( i ) + 0.5f ) );

		state.windows [ 0 ] [ i ] = wide;
		state.windows [ 1 ] [ i ] = i < 18 ? wide : ( i < 24 ? 1.0f : ( i < 30 ? math::sin ( pi / 12.0f * ( static_cast < float > ( i - 18 ) + 0.5f ) ) : 0.0f ) );
		state.windows [ 3 ] [ i ] = i < 6 ? 0.0f : ( i < 12 ? math::sin ( pi / 12.0f * ( static_cast < float > ( i - 6 ) + 0.5f ) ) : ( i < 18 ? 1.0f : wide ) );
		state.windows [ 2 ] [ i ] = i < 12 ? math::sin ( pi / 12.0f * ( static_cast < float > ( i ) + 0.5f ) ) : 0.0f;

	}

	for ( int32_t i = 0; i < 64; i++ )
		for ( int32_t k = 0; k < 32; k++ )
			state.matrix [ i ] [ k ] = math::cos ( static_cast < float > ( ( 16 + i ) * ( 2 * k + 1 ) ) * pi / 64.0f );

	for ( int32_t i = 0; i < 8; i++ ) {

		float root = math::sqrt ( 1.0f + mp3_alias_ci [ i ] * mp3_alias_ci [ i ] );

		state.alias_cs [ i ] = 1.0f / root;
		state.alias_ca [ i ] = mp3_alias_ci [ i ] / root;

	}

	state.power.resize ( 8207 );

	for ( int32_t i = 0; i < 8207; i++ )
		state.power [ static_cast < size_t > ( i ) ] = i == 0 ? 0.0f : math::pow ( static_cast < float > ( i ), 4.0f / 3.0f );

}

void assets::mp3_side_info ( mp3_bits& bits, const mp3_header& header, mp3_side& side ) {

	bool mono = header.channels == 1;

	side.main_begin = static_cast < int32_t > ( mp3_read ( bits, header.lsf ? 8 : 9 ) );
	mp3_read ( bits, header.lsf ? ( mono ? 1 : 2 ) : ( mono ? 5 : 3 ) );

	if ( !header.lsf )
		for ( int32_t ch = 0; ch < header.channels; ch++ )
			for ( int32_t g = 0; g < 4; g++ )
				side.scfsi [ ch ] [ g ] = static_cast < int32_t > ( mp3_read ( bits, 1 ) );

	for ( int32_t gr = 0; gr < ( header.lsf ? 1 : 2 ); gr++ ) {

		for ( int32_t ch = 0; ch < header.channels; ch++ ) {

			mp3_channel& info = side.granule [ gr ] [ ch ];

			info = mp3_channel ( );
			info.part23 = static_cast < int32_t > ( mp3_read ( bits, 12 ) );
			info.big_values = base::min ( static_cast < int32_t > ( mp3_read ( bits, 9 ) ), 288 );
			info.global_gain = static_cast < int32_t > ( mp3_read ( bits, 8 ) );
			info.scalefac_compress = static_cast < int32_t > ( mp3_read ( bits, header.lsf ? 9 : 4 ) );
			info.window_switching = mp3_read ( bits, 1 ) != 0;

			if ( info.window_switching ) {

				info.block_type = static_cast < int32_t > ( mp3_read ( bits, 2 ) );
				info.mixed = mp3_read ( bits, 1 ) != 0;
				info.table [ 0 ] = static_cast < int32_t > ( mp3_read ( bits, 5 ) );
				info.table [ 1 ] = static_cast < int32_t > ( mp3_read ( bits, 5 ) );

				for ( int32_t w = 0; w < 3; w++ )
					info.subblock_gain [ w ] = static_cast < int32_t > ( mp3_read ( bits, 3 ) );

				info.region0 = info.block_type == 2 && !info.mixed ? 8 : 7;
				info.region1 = 36;

			} else {

				for ( int32_t t = 0; t < 3; t++ )
					info.table [ t ] = static_cast < int32_t > ( mp3_read ( bits, 5 ) );

				info.region0 = static_cast < int32_t > ( mp3_read ( bits, 4 ) );
				info.region1 = static_cast < int32_t > ( mp3_read ( bits, 3 ) );

			}

			if ( !header.lsf )
				info.preflag = mp3_read ( bits, 1 ) != 0;

			info.scalefac_scale = mp3_read ( bits, 1 ) != 0;
			info.count1_table = static_cast < int32_t > ( mp3_read ( bits, 1 ) );

		}

	}

}

void assets::mp3_scalefactors ( mp3_bits& bits, const mp3_header& header, const mp3_side& side, int32_t gr, int32_t ch, mp3_state& state, mp3_channel& info ) {

	int32_t* longs = state.scale_long [ ch ];
	bool short_block = info.window_switching && info.block_type == 2;

	if ( !header.lsf ) {

		int32_t slen1 = mp3_slen [ info.scalefac_compress ] [ 0 ];
		int32_t slen2 = mp3_slen [ info.scalefac_compress ] [ 1 ];

		if ( short_block ) {

			int32_t first = 0;

			if ( info.mixed ) {

				for ( int32_t sfb = 0; sfb < 8; sfb++ )
					longs [ sfb ] = static_cast < int32_t > ( mp3_read ( bits, slen1 ) );

				first = 3;

			}

			for ( int32_t sfb = first; sfb < 12; sfb++ )
				for ( int32_t w = 0; w < 3; w++ )
					state.scale_short [ ch ] [ sfb ] [ w ] = static_cast < int32_t > ( mp3_read ( bits, sfb < 6 ? slen1 : slen2 ) );

			for ( int32_t w = 0; w < 3; w++ )
				state.scale_short [ ch ] [ 12 ] [ w ] = 0;

			return;

		}

		const int32_t groups [ 5 ] = { 0, 6, 11, 16, 21 };

		for ( int32_t g = 0; g < 4; g++ ) {

			if ( gr == 1 && side.scfsi [ ch ] [ g ] )
				continue;

			for ( int32_t sfb = groups [ g ]; sfb < groups [ g + 1 ]; sfb++ )
				longs [ sfb ] = static_cast < int32_t > ( mp3_read ( bits, g < 2 ? slen1 : slen2 ) );

		}

		longs [ 21 ] = 0;

		return;

	}

	bool intensity_right = ch == 1 && header.mode == 1 && ( header.mode_extension & 1 );
	int32_t compress = info.scalefac_compress;
	int32_t slen [ 4 ] = { };
	int32_t row = 0;

	info.preflag = false;

	if ( !intensity_right ) {

		if ( compress < 400 ) {

			slen [ 0 ] = ( compress >> 4 ) / 5;
			slen [ 1 ] = ( compress >> 4 ) % 5;
			slen [ 2 ] = ( compress & 15 ) >> 2;
			slen [ 3 ] = compress & 3;

		} else if ( compress < 500 ) {

			compress -= 400;
			slen [ 0 ] = ( compress >> 2 ) / 5;
			slen [ 1 ] = ( compress >> 2 ) % 5;
			slen [ 2 ] = compress & 3;
			row = 1;

		} else {

			compress -= 500;
			slen [ 0 ] = compress / 3;
			slen [ 1 ] = compress % 3;
			row = 2;
			info.preflag = true;

		}

	} else {

		compress >>= 1;

		if ( compress < 180 ) {

			slen [ 0 ] = compress / 36;
			slen [ 1 ] = ( compress % 36 ) / 6;
			slen [ 2 ] = ( compress % 36 ) % 6;
			row = 3;

		} else if ( compress < 244 ) {

			compress -= 180;
			slen [ 0 ] = ( compress & 63 ) >> 4;
			slen [ 1 ] = ( compress & 15 ) >> 2;
			slen [ 2 ] = compress & 3;
			row = 4;

		} else {

			compress -= 244;
			slen [ 0 ] = compress / 3;
			slen [ 1 ] = compress % 3;
			row = 5;

		}

	}

	int32_t column = short_block ? ( info.mixed ? 2 : 1 ) : 0;
	int32_t values [ 48 ] = { };
	int32_t count = 0;

	for ( int32_t i = 0; i < 4; i++ )
		for ( int32_t j = 0; j < mp3_lsf_blocks [ row ] [ column ] [ i ] && count < 48; j++ )
			values [ count++ ] = static_cast < int32_t > ( mp3_read ( bits, slen [ i ] ) );

	for ( int32_t sfb = 0; sfb < 22; sfb++ )
		longs [ sfb ] = 0;

	for ( int32_t sfb = 0; sfb < 13; sfb++ )
		for ( int32_t w = 0; w < 3; w++ )
			state.scale_short [ ch ] [ sfb ] [ w ] = 0;

	if ( column == 0 ) {

		for ( int32_t s = 0; s < count && s < 21; s++ )
			longs [ s ] = values [ s ];

	} else {

		int32_t skip = column == 2 ? 6 : 0;
		int32_t first = column == 2 ? 3 : 0;

		for ( int32_t s = 0; s < skip; s++ )
			longs [ s ] = values [ s ];

		for ( int32_t s = skip; s < count; s++ ) {

			int32_t sfb = first + ( s - skip ) / 3;

			if ( sfb < 12 )
				state.scale_short [ ch ] [ sfb ] [ ( s - skip ) % 3 ] = values [ s ];

		}

	}

}

bool assets::mp3_huffman_pair ( mp3_bits& bits, int32_t table, int32_t& x, int32_t& y ) {

	x = 0;
	y = 0;

	if ( table == 0 || table == 4 || table == 14 )
		return true;

	const uint16_t* tree = mp3_tree + mp3_tree_start [ table ];
	int32_t limit = mp3_tree_size - mp3_tree_start [ table ];
	int32_t point = 0;

	for ( int32_t steps = 0; steps < 64; steps++ ) {

		if ( point < 0 || point >= limit )
			return false;

		uint16_t node = tree [ point ];

		if ( ( node & 0xFF00 ) == 0 ) {

			x = ( node >> 4 ) & 15;
			y = node & 15;

			return true;

		}

		bool right = mp3_read ( bits, 1 ) != 0;

		while ( point < limit && ( right ? ( tree [ point ] & 0xFF ) : ( tree [ point ] >> 8 ) ) >= 250 )
			point += right ? ( tree [ point ] & 0xFF ) : ( tree [ point ] >> 8 );

		if ( point >= limit )
			return false;

		point += right ? ( tree [ point ] & 0xFF ) : ( tree [ point ] >> 8 );

	}

	return false;

}

void assets::mp3_huffman ( mp3_bits& bits, const mp3_header& header, const mp3_channel& info, int64_t end, int32_t ch, mp3_state& state ) {

	const uint16_t* longs = mp3_long_bands [ header.band_set ];
	const uint16_t* shorts = mp3_short_bands [ header.band_set ];
	int32_t* quant = state.quant [ ch ];
	int32_t region1 = 576;
	int32_t region2 = 576;

	if ( info.window_switching ) {

		region1 = info.block_type == 2 ? shorts [ 3 ] * 3 : longs [ 8 ];

	} else {

		region1 = longs [ base::min ( info.region0 + 1, 22 ) ];
		region2 = longs [ base::min ( info.region0 + info.region1 + 2, 22 ) ];

	}

	int32_t big = base::min ( info.big_values * 2, 576 );
	int32_t i = 0;

	for ( ; i < big; i += 2 ) {

		int32_t table = i < region1 ? info.table [ 0 ] : ( i < region2 ? info.table [ 1 ] : info.table [ 2 ] );
		int32_t linbits = mp3_linbits [ table ];
		int32_t x = 0;
		int32_t y = 0;

		mp3_huffman_pair ( bits, table, x, y );

		if ( linbits && x == 15 )
			x += static_cast < int32_t > ( mp3_read ( bits, linbits ) );

		if ( x && mp3_read ( bits, 1 ) )
			x = -x;

		if ( linbits && y == 15 )
			y += static_cast < int32_t > ( mp3_read ( bits, linbits ) );

		if ( y && mp3_read ( bits, 1 ) )
			y = -y;

		quant [ i ] = x;
		quant [ i + 1 ] = y;

	}

	int32_t count1 = 32 + info.count1_table;

	while ( i + 4 <= 576 && bits.pos < end ) {

		int32_t high = 0;
		int32_t low = 0;
		int32_t quad [ 4 ] = { };

		mp3_huffman_pair ( bits, count1, high, low );

		int32_t value = ( high << 4 ) | low;

		for ( int32_t q = 0; q < 4; q++ ) {

			quad [ q ] = ( value >> ( 3 - q ) ) & 1;

			if ( quad [ q ] && mp3_read ( bits, 1 ) )
				quad [ q ] = -1;

		}

		if ( bits.pos > end )
			break;

		for ( int32_t q = 0; q < 4; q++ )
			quant [ i + q ] = quad [ q ];

		i += 4;

	}

	state.nonzero [ ch ] = i;

	for ( ; i < 576; i++ )
		quant [ i ] = 0;

	bits.pos = end;

}

void assets::mp3_requantize ( const mp3_header& header, const mp3_channel& info, int32_t ch, mp3_state& state ) {

	const uint16_t* longs = mp3_long_bands [ header.band_set ];
	const uint16_t* shorts = mp3_short_bands [ header.band_set ];
	const int32_t* quant = state.quant [ ch ];
	float* lines = state.lines [ ch ];
	float scale = info.scalefac_scale ? 1.0f : 0.5f;
	float base_gain = 0.25f * static_cast < float > ( info.global_gain - 210 );
	int32_t limit = state.nonzero [ ch ];

	auto put = [ & ] ( int32_t i, float exponent ) {

		int32_t q = quant [ i ];
		int32_t magnitude = base::min ( q < 0 ? -q : q, 8206 );
		float value = q == 0 ? 0.0f : state.power [ static_cast < size_t > ( magnitude ) ] * math::pow ( 2.0f, exponent );

		lines [ i ] = q < 0 ? -value : value;

	};

	for ( int32_t i = 0; i < 576; i++ )
		lines [ i ] = 0.0f;

	bool short_block = info.window_switching && info.block_type == 2;
	int32_t long_end = short_block ? ( info.mixed ? longs [ header.lsf ? 6 : 8 ] : 0 ) : 576;

	for ( int32_t sfb = 0; sfb < 22 && longs [ sfb ] < long_end; sfb++ ) {

		float exponent = base_gain - scale * static_cast < float > ( state.scale_long [ ch ] [ sfb ] + ( info.preflag ? mp3_pretab [ sfb ] : 0 ) );

		for ( int32_t i = longs [ sfb ]; i < longs [ sfb + 1 ] && i < long_end && i < limit; i++ )
			put ( i, exponent );

	}

	if ( !short_block )
		return;

	for ( int32_t sfb = info.mixed ? 3 : 0; sfb < 13; sfb++ ) {

		int32_t width = shorts [ sfb + 1 ] - shorts [ sfb ];
		int32_t at = shorts [ sfb ] * 3;

		for ( int32_t w = 0; w < 3; w++ ) {

			float exponent = 0.25f * static_cast < float > ( info.global_gain - 210 - 8 * info.subblock_gain [ w ] ) - scale * static_cast < float > ( state.scale_short [ ch ] [ sfb ] [ w ] );

			for ( int32_t j = 0; j < width; j++, at++ )
				if ( at < limit )
					put ( at, exponent );

		}

	}

}

void assets::mp3_stereo ( const mp3_header& header, const mp3_channel& right, mp3_state& state ) {

	if ( header.channels != 2 || header.mode != 1 )
		return;

	float* left = state.lines [ 0 ];
	float* other = state.lines [ 1 ];
	const uint16_t* longs = mp3_long_bands [ header.band_set ];
	const uint16_t* shorts = mp3_short_bands [ header.band_set ];
	bool mid_side = ( header.mode_extension & 2 ) != 0;
	bool intensity = ( header.mode_extension & 1 ) != 0 && !header.lsf;
	int32_t bound = 576;
	int32_t used = base::max ( state.nonzero [ 0 ], state.nonzero [ 1 ] );

	auto split = [ & ] ( int32_t from, int32_t to, int32_t position, int32_t step ) {

		if ( position >= 7 ) {

			if ( mid_side ) {

				for ( int32_t i = from; i < to; i += step ) {

					float m = left [ i ];
					float s = other [ i ];

					left [ i ] = ( m + s ) * 0.70710678f;
					other [ i ] = ( m - s ) * 0.70710678f;

				}

			}

			return;

		}

		float angle = static_cast < float > ( position ) * math::pi / 12.0f;
		float ratio = math::sin ( angle ) / math::cos ( angle );
		float keep = ratio / ( 1.0f + ratio );
		float give = 1.0f / ( 1.0f + ratio );

		for ( int32_t i = from; i < to; i += step ) {

			float value = left [ i ];

			left [ i ] = value * keep;
			other [ i ] = value * give;

		}

	};

	if ( intensity ) {

		if ( right.window_switching && right.block_type == 2 ) {

			int32_t first = 0;

			while ( first < 13 && shorts [ first ] * 3 < state.nonzero [ 1 ] )
				first++;

			bound = shorts [ first ] * 3;

			for ( int32_t sfb = first; sfb < 13; sfb++ ) {

				int32_t width = shorts [ sfb + 1 ] - shorts [ sfb ];

				for ( int32_t w = 0; w < 3; w++ ) {

					int32_t from = shorts [ sfb ] * 3 + w * width;

					split ( from, from + width, state.scale_short [ 1 ] [ base::min ( sfb, 11 ) ] [ w ], 1 );

				}

			}

		} else {

			int32_t first = 0;

			while ( first < 22 && longs [ first ] < state.nonzero [ 1 ] )
				first++;

			bound = longs [ first ];

			for ( int32_t sfb = first; sfb < 22; sfb++ )
				split ( longs [ sfb ], longs [ sfb + 1 ], state.scale_long [ 1 ] [ base::min ( sfb, 20 ) ], 1 );

		}

	}

	if ( mid_side ) {

		for ( int32_t i = 0; i < bound && i < used; i++ ) {

			float m = left [ i ];
			float s = other [ i ];

			left [ i ] = ( m + s ) * 0.70710678f;
			other [ i ] = ( m - s ) * 0.70710678f;

		}

	}

}

void assets::mp3_reorder ( const mp3_header& header, const mp3_channel& info, int32_t ch, mp3_state& state ) {

	if ( !info.window_switching || info.block_type != 2 )
		return;

	const uint16_t* shorts = mp3_short_bands [ header.band_set ];
	float* lines = state.lines [ ch ];
	float temp [ 576 ];

	for ( int32_t sfb = info.mixed ? 3 : 0; sfb < 13; sfb++ ) {

		int32_t width = shorts [ sfb + 1 ] - shorts [ sfb ];
		int32_t at = shorts [ sfb ] * 3;

		for ( int32_t w = 0; w < 3; w++ )
			for ( int32_t j = 0; j < width; j++ )
				temp [ at + 3 * j + w ] = lines [ at + w * width + j ];

		for ( int32_t i = at; i < at + 3 * width; i++ )
			lines [ i ] = temp [ i ];

	}

}

void assets::mp3_antialias ( const mp3_channel& info, int32_t ch, mp3_state& state ) {

	bool short_block = info.window_switching && info.block_type == 2;

	if ( short_block && !info.mixed )
		return;

	float* lines = state.lines [ ch ];
	int32_t limit = short_block ? 2 : 32;

	for ( int32_t sb = 1; sb < limit; sb++ ) {

		for ( int32_t i = 0; i < 8; i++ ) {

			int32_t low = 18 * sb - 1 - i;
			int32_t high = 18 * sb + i;
			float a = lines [ low ];
			float b = lines [ high ];

			lines [ low ] = a * state.alias_cs [ i ] - b * state.alias_ca [ i ];
			lines [ high ] = b * state.alias_cs [ i ] + a * state.alias_ca [ i ];

		}

	}

}

void assets::mp3_hybrid ( const mp3_channel& info, int32_t ch, mp3_state& state ) {

	for ( int32_t sb = 0; sb < 32; sb++ ) {

		int32_t type = info.window_switching ? ( info.mixed && sb < 2 ? 0 : info.block_type ) : 0;
		const float* in = state.lines [ ch ] + 18 * sb;
		float out [ 36 ] = { };

		if ( type == 2 ) {

			for ( int32_t w = 0; w < 3; w++ ) {

				for ( int32_t i = 0; i < 12; i++ ) {

					float sum = 0.0f;

					for ( int32_t k = 0; k < 6; k++ )
						sum += in [ 3 * k + w ] * state.short_cos [ i ] [ k ];

					out [ 6 + 6 * w + i ] += sum * state.windows [ 2 ] [ i ];

				}

			}

		} else {

			for ( int32_t i = 0; i < 36; i++ ) {

				float sum = 0.0f;

				for ( int32_t k = 0; k < 18; k++ )
					sum += in [ k ] * state.long_cos [ i ] [ k ];

				out [ i ] = sum * state.windows [ type ] [ i ];

			}

		}

		for ( int32_t i = 0; i < 18; i++ ) {

			float value = out [ i ] + state.overlap [ ch ] [ sb ] [ i ];

			state.overlap [ ch ] [ sb ] [ i ] = out [ i + 18 ];
			state.hybrid [ ch ] [ sb ] [ i ] = ( sb & 1 ) && ( i & 1 ) ? -value : value;

		}

	}

}

void assets::mp3_synthesis ( int32_t ch, int32_t channels, mp3_state& state, sound_pcm& out, int64_t at ) {

	float* v = state.synth [ ch ];

	for ( int32_t t = 0; t < 18; t++ ) {

		state.synth_at [ ch ] = ( state.synth_at [ ch ] - 64 ) & 1023;

		int32_t offset = state.synth_at [ ch ];

		for ( int32_t i = 0; i < 64; i++ ) {

			float sum = 0.0f;

			for ( int32_t k = 0; k < 32; k++ )
				sum += state.matrix [ i ] [ k ] * state.hybrid [ ch ] [ k ] [ t ];

			v [ offset + i ] = sum;

		}

		for ( int32_t j = 0; j < 32; j++ ) {

			float sum = 0.0f;

			for ( int32_t i = 0; i < 8; i++ ) {

				sum += mp3_synthesis_window [ 64 * i + j ] * v [ ( offset + 128 * i + j ) & 1023 ];
				sum += mp3_synthesis_window [ 64 * i + 32 + j ] * v [ ( offset + 128 * i + 96 + j ) & 1023 ];

			}

			int64_t index = ( at + t * 32 + j ) * channels + ch;
			float scaled = base::clamp ( sum * 32768.0f, -32768.0f, 32767.0f );

			if ( index >= 0 && index < static_cast < int64_t > ( out.samples.count ( ) ) )
				out.samples [ static_cast < size_t > ( index ) ] = static_cast < int16_t > ( scaled );

		}

	}

}

bool assets::decode_mp3 ( const uint8_t* data, uint64_t size, sound_pcm& out ) {

	base::list < mp3_state > holder;

	holder.resize ( 1 );

	mp3_state& state = holder [ 0 ];
	base::list < uint8_t > stream;
	int64_t pos = 0;
	int64_t frames = 0;
	int64_t total = static_cast < int64_t > ( size );
	bool first = true;

	mp3_prepare ( state );
	out.samples.clear ( );
	out.rate = 0;
	out.channels = 0;

	while ( pos + 4 <= total ) {

		mp3_header header;

		if ( !read_mp3_header ( data + pos, total - pos, header ) || pos + header.length > total ) {

			pos++;

			continue;

		}

		if ( out.channels == 0 ) {

			out.rate = header.rate;
			out.channels = header.channels;

		}

		if ( header.channels != out.channels || header.rate != out.rate ) {

			pos += header.length;

			continue;

		}

		const uint8_t* frame = data + pos;
		int32_t head = 4 + ( header.crc ? 2 : 0 );
		mp3_bits side_bits = { frame + head, header.side_size, 0 };
		mp3_side side;

		mp3_side_info ( side_bits, header, side );

		const uint8_t* main = frame + head + header.side_size;
		int32_t main_size = header.length - head - header.side_size;

		if ( first ) {

			first = false;

			bool tagged = false;

			for ( int32_t i = 0; i + 4 <= main_size && i < 48; i++ )
				tagged = tagged || ( ( main [ i ] == 'X' && main [ i + 1 ] == 'i' && main [ i + 2 ] == 'n' && main [ i + 3 ] == 'g' ) || ( main [ i ] == 'I' && main [ i + 1 ] == 'n' && main [ i + 2 ] == 'f' && main [ i + 3 ] == 'o' ) );

			if ( tagged ) {

				pos += header.length;

				continue;

			}

		}

		int32_t granules = header.lsf ? 1 : 2;
		bool ready = side.main_begin <= static_cast < int32_t > ( state.reservoir.count ( ) );

		stream.clear ( );

		if ( ready )
			for ( size_t i = state.reservoir.count ( ) - static_cast < size_t > ( side.main_begin ); i < state.reservoir.count ( ); i++ )
				stream.push ( state.reservoir [ i ] );

		for ( int32_t i = 0; i < main_size; i++ ) {

			stream.push ( main [ i ] );
			state.reservoir.push ( main [ i ] );

		}

		if ( state.reservoir.count ( ) > 4096 ) {

			size_t drop = state.reservoir.count ( ) - 2048;

			for ( size_t i = 0; i + drop < state.reservoir.count ( ); i++ )
				state.reservoir [ i ] = state.reservoir [ i + drop ];

			state.reservoir.resize ( state.reservoir.count ( ) - drop );

		}

		out.samples.resize ( out.samples.count ( ) + static_cast < size_t > ( 576 * granules * header.channels ) );

		if ( ready ) {

			mp3_bits bits = { stream.data ( ), static_cast < int64_t > ( stream.count ( ) ), 0 };

			for ( int32_t gr = 0; gr < granules; gr++ ) {

				mp3_channel infos [ 2 ];

				for ( int32_t ch = 0; ch < header.channels; ch++ ) {

					infos [ ch ] = side.granule [ gr ] [ ch ];

					int64_t start = bits.pos;

					mp3_scalefactors ( bits, header, side, gr, ch, state, infos [ ch ] );
					mp3_huffman ( bits, header, infos [ ch ], start + infos [ ch ].part23, ch, state );
					mp3_requantize ( header, infos [ ch ], ch, state );

				}

				mp3_stereo ( header, infos [ 1 ], state );

				for ( int32_t ch = 0; ch < header.channels; ch++ ) {

					mp3_reorder ( header, infos [ ch ], ch, state );
					mp3_antialias ( infos [ ch ], ch, state );
					mp3_hybrid ( infos [ ch ], ch, state );
					mp3_synthesis ( ch, header.channels, state, out, ( frames + gr ) * 576 );

				}

			}

		}

		frames += granules;
		pos += header.length;

	}

	return out.channels > 0 && !out.samples.empty ( );

}