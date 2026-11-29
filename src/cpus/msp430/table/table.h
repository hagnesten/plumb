#pragma once

#include "isa/description/description.h"

namespace cpus::msp430 {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const registers [ 16 ];

	extern const char* const double_names [ 16 ];

	extern const char* const jump_names [ 8 ];

	extern const char* const single_names [ 8 ];

	extern const char* const rotate_names [ 4 ];

	extern const char* const address_sizes [ 2 ];

	extern const char* const counts [ 16 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}
