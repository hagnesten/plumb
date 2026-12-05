#pragma once

#include "isa/description/description.h"

namespace cpus::v850 {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const registers [ 32 ];

	extern const char* const conditions [ 16 ];

	extern const char* const system_registers [ 32 ];

	extern const char* const bit_operations [ 4 ];

	extern const char* const flag_conditions [ 16 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}