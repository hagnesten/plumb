#pragma once

#include "base/types/types.h"
#include "cil/instruction/instruction.h"

namespace cil {

	bool decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out );

	uint32_t read16 ( const uint8_t* bytes );

	uint32_t read32 ( const uint8_t* bytes );

	uint64_t read64 ( const uint8_t* bytes );

}
