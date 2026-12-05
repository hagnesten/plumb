#pragma once

#include "isa/description/description.h"

namespace cpus::niosii {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const registers [ 32 ];

	extern const char* const controls [ 32 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}