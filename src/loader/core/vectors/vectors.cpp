#include "loader/core/vectors/vectors.h"

bool loader::core_vector_note ( uint32_t type ) {

	return type == core_fpregset || type == core_prxfpreg || type == core_x86_xstate || type == core_arm_vfp;

}

void loader::core_read_vectors ( const elf_reader& r, uint64_t at, uint64_t size, uint32_t type, uint16_t machine_code, crash_image& image ) {

	if ( image.threads.empty ( ) || at > r.size || size > r.size - at )
		return;

	crash_thread& thread = image.threads.back ( );
	const uint8_t* bytes = r.data + at;

	if ( type == core_fpregset ) {

		if ( machine_code == 62 && size >= 512 )
			crash_x87_vectors ( image, thread, bytes, 16, nullptr );
		else if ( machine_code == 3 && size >= 108 )
			crash_fsave_vectors ( image, thread, bytes );
		else if ( machine_code == 183 && size >= 520 ) {

			crash_begin_vectors ( image, thread );
			crash_add_vector ( image, thread, L"fpsr", -1, bytes + 512, 4, 2 );
			crash_add_vector ( image, thread, L"fpcr", -1, bytes + 516, 4, 2 );
			crash_simd_vectors ( image, thread, bytes, 32, 16, L"v" );

		}

	} else if ( type == core_prxfpreg ) {

		if ( machine_code == 3 && size >= 512 )
			crash_x87_vectors ( image, thread, bytes, 8, nullptr );

	} else if ( type == core_x86_xstate ) {

		if ( ( machine_code == 62 || machine_code == 3 ) && size >= 576 ) {

			crash_xstate state;

			state.header = bytes + 512;
			state.room = size - 512;
			state.standard = true;
			crash_x87_vectors ( image, thread, bytes, machine_code == 62 ? 16 : 8, &state );

		}

	} else if ( type == core_arm_vfp ) {

		if ( machine_code == 40 && size >= 260 ) {

			crash_begin_vectors ( image, thread );
			crash_add_vector ( image, thread, L"fpscr", -1, bytes + 256, 4, 2 );
			crash_simd_vectors ( image, thread, bytes, 32, 8, L"d" );

		}

	}

}
