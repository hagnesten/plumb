#pragma once

#include "isa/description/description.h"

namespace cpus::pic {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const destinations [ 2 ];

	extern const char* const pointers [ 2 ];

	extern const char* const modes [ 2 ];

	extern const char* const registers [ 12 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}