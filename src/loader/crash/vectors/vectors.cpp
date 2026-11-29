#include "loader/crash/vectors/vectors.h"

const uint64_t loader::crash_xstate_offsets [ 10 ] = { 0, 160, 576, 960, 1024, 1088, 1152, 1664, 0, 2688 };

const uint64_t loader::crash_xstate_sizes [ 10 ] = { 160, 256, 256, 64, 64, 64, 512, 1024, 0, 8 };

const uint8_t* loader::crash_xstate_area ( const crash_xstate& state, int32_t feature, uint64_t size ) {

	if ( !state.header || state.room < 64 || feature < 2 || feature > 9 )
		return nullptr;

	uint64_t compact = 0;

	for ( int32_t i = 0; i < 8; i++ )
		compact |= static_cast < uint64_t > ( state.header [ 8 + i ] ) << ( i * 8 );

	uint64_t offset = 0;

	if ( !state.standard && ( compact >> 63 ) ) {

		if ( !( ( compact >> feature ) & 1 ) )
			return nullptr;

		offset = 64;

		for ( int32_t j = 2; j < feature; j++ ) {

			if ( ( compact >> j ) & 1 )
				offset += crash_xstate_sizes [ j ];

		}

	} else {

		if ( !crash_xstate_offsets [ feature ] )
			return nullptr;

		offset = crash_xstate_offsets [ feature ] - 512;

	}

	if ( offset + size > state.room )
		return nullptr;

	return state.header + offset;

}

bool loader::crash_xstate_live ( const crash_xstate& state, int32_t feature ) {

	if ( !state.header || state.room < 64 )
		return false;

	return ( state.header [ feature / 8 ] >> ( feature % 8 ) ) & 1;

}

void loader::crash_x87_vectors ( crash_image& image, crash_thread& thread, const uint8_t* fxsave, int32_t xmm_count, const crash_xstate* state ) {

	uint8_t zero [ 64 ] = { };
	uint8_t wide [ 64 ];

	crash_begin_vectors ( image, thread );
	crash_add_vector ( image, thread, L"fcw", -1, fxsave, 2, 2 );
	crash_add_vector ( image, thread, L"fsw", -1, fxsave + 2, 2, 2 );
	crash_add_vector ( image, thread, L"ftw", -1, fxsave + 4, 1, 2 );
	crash_add_vector ( image, thread, L"mxcsr", -1, fxsave + 24, 4, 2 );

	for ( int32_t i = 0; i < 8; i++ )
		crash_add_vector ( image, thread, L"st", i, fxsave + 32 + i * 16, 10, 1 );

	const uint8_t* upper = state ? crash_xstate_area ( *state, 2, static_cast < uint64_t > ( xmm_count ) * 16 ) : nullptr;
	const uint8_t* masks = state ? crash_xstate_area ( *state, 5, 64 ) : nullptr;
	const uint8_t* top = state ? crash_xstate_area ( *state, 6, static_cast < uint64_t > ( xmm_count ) * 32 ) : nullptr;
	const uint8_t* high = state && xmm_count == 16 ? crash_xstate_area ( *state, 7, 1024 ) : nullptr;
	bool live_upper = state && crash_xstate_live ( *state, 2 );
	bool live_masks = state && crash_xstate_live ( *state, 5 );
	bool live_top = state && crash_xstate_live ( *state, 6 );
	bool live_high = state && crash_xstate_live ( *state, 7 );
	uint8_t width = top ? 64 : ( upper ? 32 : 16 );
	const wchar_t* name = top ? L"zmm" : ( upper ? L"ymm" : L"xmm" );

	for ( int32_t i = 0; i < xmm_count; i++ ) {

		for ( int32_t b = 0; b < 64; b++ )
			wide [ b ] = 0;

		for ( int32_t b = 0; b < 16; b++ )
			wide [ b ] = fxsave [ 160 + i * 16 + b ];

		if ( upper && live_upper ) {

			for ( int32_t b = 0; b < 16; b++ )
				wide [ 16 + b ] = upper [ i * 16 + b ];

		}

		if ( top && live_top ) {

			for ( int32_t b = 0; b < 32; b++ )
				wide [ 32 + b ] = top [ i * 32 + b ];

		}

		crash_add_vector ( image, thread, name, i, wide, width, 0 );

	}

	if ( high ) {

		for ( int32_t i = 0; i < 16; i++ )
			crash_add_vector ( image, thread, L"zmm", 16 + i, live_high ? high + i * 64 : zero, 64, 0 );

	}

	if ( masks ) {

		for ( int32_t i = 0; i < 8; i++ )
			crash_add_vector ( image, thread, L"k", i, live_masks ? masks + i * 8 : zero, 8, 2 );

	}

}

void loader::crash_fsave_vectors ( crash_image& image, crash_thread& thread, const uint8_t* fsave ) {

	crash_begin_vectors ( image, thread );
	crash_add_vector ( image, thread, L"fcw", -1, fsave, 2, 2 );
	crash_add_vector ( image, thread, L"fsw", -1, fsave + 4, 2, 2 );
	crash_add_vector ( image, thread, L"ftw", -1, fsave + 8, 2, 2 );

	for ( int32_t i = 0; i < 8; i++ )
		crash_add_vector ( image, thread, L"st", i, fsave + 28 + i * 10, 10, 1 );

}

void loader::crash_simd_vectors ( crash_image& image, crash_thread& thread, const uint8_t* bytes, int32_t count, uint8_t width, const wchar_t* name ) {

	for ( int32_t i = 0; i < count; i++ )
		crash_add_vector ( image, thread, name, i, bytes + static_cast < size_t > ( i ) * width, width, 0 );

}
