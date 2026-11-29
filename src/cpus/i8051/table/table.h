#pragma once

#include "isa/description/description.h"

namespace cpus::i8051 {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const special_names [ 128 ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}
