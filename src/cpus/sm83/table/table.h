#pragma once

#include "isa/description/description.h"

namespace cpus::sm83 {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const byte_registers [ 8 ];

	extern const char* const pair_registers [ 4 ];

	extern const char* const stack_registers [ 4 ];

	extern const char* const conditions [ 4 ];

	extern const char* const rotations [ 8 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}
