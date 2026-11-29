#pragma once

#include "loader/crash/image/image.h"

namespace loader {

	struct crash_xstate {

		const uint8_t* header = nullptr;
		uint64_t room = 0;
		bool standard = false;

	};

	extern const uint64_t crash_xstate_offsets [ 10 ];

	extern const uint64_t crash_xstate_sizes [ 10 ];

	const uint8_t* crash_xstate_area ( const crash_xstate& state, int32_t feature, uint64_t size );

	bool crash_xstate_live ( const crash_xstate& state, int32_t feature );

	void crash_x87_vectors ( crash_image& image, crash_thread& thread, const uint8_t* fxsave, int32_t xmm_count, const crash_xstate* state );

	void crash_fsave_vectors ( crash_image& image, crash_thread& thread, const uint8_t* fsave );

	void crash_simd_vectors ( crash_image& image, crash_thread& thread, const uint8_t* bytes, int32_t count, uint8_t width, const wchar_t* name );

}
