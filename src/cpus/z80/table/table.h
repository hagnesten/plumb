#pragma once

#include "isa/description/description.h"

namespace cpus::z80 {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const byte_registers [ 8 ];

	extern const char* const pair_registers [ 4 ];

	extern const char* const stack_registers [ 4 ];

	extern const char* const conditions [ 8 ];

	extern const char* const rotations [ 8 ];

	extern const char* const plain_registers [ 8 ];

	extern const char* const ix_registers [ 8 ];

	extern const char* const iy_registers [ 8 ];

	extern const char* const ix_halves [ 2 ];

	extern const char* const iy_halves [ 2 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}
