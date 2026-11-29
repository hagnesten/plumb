#pragma once

#include "base/types/types.h"
#include "jvm/instruction/instruction.h"

namespace jvm {

	bool decode ( const uint8_t* bytes, size_t size, uint64_t address, uint64_t origin, instruction& out );

	uint32_t read16 ( const uint8_t* bytes );

	uint32_t read32 ( const uint8_t* bytes );

}
