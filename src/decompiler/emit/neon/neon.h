#pragma once

#include "decompiler/emit/emitter/emitter.h"

namespace decompiler {

	void neon_type ( emitter& e, int32_t code );

	void neon_arg ( emitter& e, int32_t argument, int32_t expected );

	bool neon_value ( emitter& e, int32_t index, int32_t parent );

}
