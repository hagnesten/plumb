#pragma once

#include "isa/description/description.h"

namespace cpus::loongarch {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const registers [ 32 ];

	extern const char* const float_registers [ 32 ];

	extern const char* const flag_registers [ 8 ];

	extern const char* const compare_conditions [ 32 ];

	extern const char* const shift_amounts [ 4 ];

	extern const char* const control_registers [ 32 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}
