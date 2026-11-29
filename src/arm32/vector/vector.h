#pragma once

#include "base/types/types.h"
#include "arm32/decoder/decoder.h"

namespace arm32 {

	bool vector_arm ( draft& d, uint32_t code );

	bool vector_extra ( draft& d, uint32_t code );

	bool neon_data ( draft& d, uint32_t code );

	bool neon_memory ( draft& d, uint32_t code );

	uint32_t double_register ( uint32_t code, int32_t low, int32_t high );

	uint32_t single_register ( uint32_t code, int32_t low, int32_t high );

	void add_vfp ( draft& d, bool wide, uint32_t code, int32_t low, int32_t high );

	bool add_neon ( draft& d, uint32_t number, bool quad );

	bool vfp_data ( draft& d, uint32_t code );

	bool vfp_other ( draft& d, uint32_t code );

	bool vfp_transfer ( draft& d, uint32_t code );

	bool vfp_long ( draft& d, uint32_t code );

	bool vfp_memory ( draft& d, uint32_t code );

	const char* vfp_system_name ( uint32_t number );

	bool neon_same ( draft& d, uint32_t code );

	bool neon_shift ( draft& d, uint32_t code );

	bool neon_immediate ( draft& d, uint32_t code );

	bool neon_different ( draft& d, uint32_t code );

	bool neon_scalar ( draft& d, uint32_t code );

	bool neon_misc ( draft& d, uint32_t code );

	bool neon_other ( draft& d, uint32_t code );

}
