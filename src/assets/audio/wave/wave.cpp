#include "assets/audio/wave/wave.h"
#include "base/utility/utility.h"

const int32_t assets::adpcm_adapt [ 16 ] = { 230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230 };

const int32_t assets::adpcm_coef1 [ 7 ] = { 256, 512, 0, 192, 240, 460, 392 };

const int32_t assets::adpcm_coef2 [ 7 ] = { 0, -256, 0, 64, 0, -208, -232 };

int64_t assets::sound_frames ( const sound_pcm& sound ) {

	return sound.channels > 0 ? static_cast < int64_t > ( sound.samples.count ( ) ) / sound.channels : 0;

}

void assets::build_wav ( const sound_pcm& sound, base::list < uint8_t >& out ) {

	uint32_t data_bytes = static_cast < uint32_t > ( sound.samples.count ( ) ) * 2;
	uint32_t channels = static_cast < uint32_t > ( base::max ( sound.channels, 1 ) );
	uint32_t rate = static_cast < uint32_t > ( sound.rate );

	out.clear ( );

	auto tag = [ & ] ( const char* text ) {

		for ( int32_t i = 0; i < 4; i++ )
			out.push ( static_cast < uint8_t > ( text [ i ] ) );

	};

	auto put16 = [ & ] ( uint32_t value ) {

		out.push ( static_cast < uint8_t > ( value ) );
		out.push ( static_cast < uint8_t > ( value >> 8 ) );

	};

	auto put32 = [ & ] ( uint32_t value ) {

		put16 ( value & 0xFFFF );
		put16 ( value >> 16 );

	};

	tag ( "RIFF" );
	put32 ( 36 + data_bytes );
	tag ( "WAVE" );
	tag ( "fmt " );
	put32 ( 16 );
	put16 ( 1 );
	put16 ( channels );
	put32 ( rate );
	put32 ( rate * channels * 2 );
	put16 ( channels * 2 );
	put16 ( 16 );
	tag ( "data" );
	put32 ( data_bytes );

	for ( int16_t sample : sound.samples )
		put16 ( static_cast < uint16_t > ( sample ) );

}

bool assets::decode_ms_adpcm ( const uint8_t* data, uint64_t size, int32_t channels, int32_t block_align, sound_pcm& out ) {

	if ( channels < 1 || channels > 2 || block_align < 7 * channels )
		return false;

	out.channels = channels;
	out.samples.clear ( );

	auto s16 = [ ] ( const uint8_t* at ) {

		return static_cast < int32_t > ( static_cast < int16_t > ( at [ 0 ] | ( at [ 1 ] << 8 ) ) );

	};

	for ( uint64_t block = 0; block + static_cast < uint64_t > ( block_align ) <= size; block += static_cast < uint64_t > ( block_align ) ) {

		const uint8_t* at = data + block;
		int32_t predictor [ 2 ] = { };
		int32_t delta [ 2 ] = { };
		int32_t first [ 2 ] = { };
		int32_t second [ 2 ] = { };

		for ( int32_t c = 0; c < channels; c++ )
			predictor [ c ] = base::min ( static_cast < int32_t > ( at [ c ] ), 6 );

		at += channels;

		for ( int32_t c = 0; c < channels; c++, at += 2 )
			delta [ c ] = s16 ( at );

		for ( int32_t c = 0; c < channels; c++, at += 2 )
			first [ c ] = s16 ( at );

		for ( int32_t c = 0; c < channels; c++, at += 2 )
			second [ c ] = s16 ( at );

		for ( int32_t c = 0; c < channels; c++ )
			out.samples.push ( static_cast < int16_t > ( second [ c ] ) );

		for ( int32_t c = 0; c < channels; c++ )
			out.samples.push ( static_cast < int16_t > ( first [ c ] ) );

		const uint8_t* end = data + block + block_align;
		int32_t lane = 0;

		for ( ; at < end; at++ ) {

			for ( int32_t half = 0; half < 2; half++ ) {

				int32_t nibble = half == 0 ? ( *at >> 4 ) : ( *at & 15 );
				int32_t c = channels == 2 ? lane : 0;
				int32_t predict = ( first [ c ] * adpcm_coef1 [ predictor [ c ] ] + second [ c ] * adpcm_coef2 [ predictor [ c ] ] ) >> 8;
				int32_t value = base::clamp ( predict + ( nibble >= 8 ? nibble - 16 : nibble ) * delta [ c ], -32768, 32767 );

				second [ c ] = first [ c ];
				first [ c ] = value;
				delta [ c ] = base::max ( ( adpcm_adapt [ nibble ] * delta [ c ] ) >> 8, 16 );
				out.samples.push ( static_cast < int16_t > ( value ) );
				lane ^= 1;

			}

		}

	}

	return !out.samples.empty ( );

}