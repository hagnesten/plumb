#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	uint16_t float_to_half ( float value );

	void exr_attribute ( base::list < uint8_t >& out, const char* name, const char* type, const uint8_t* value, int32_t size );

	bool build_exr ( const float* rgba, int32_t width, int32_t height, base::list < uint8_t >& out );

}