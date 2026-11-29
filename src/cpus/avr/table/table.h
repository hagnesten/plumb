#pragma once

#include "isa/description/description.h"

namespace cpus::avr {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const upper_registers [ 16 ];

	extern const char* const middle_registers [ 8 ];

	extern const char* const word_registers [ 4 ];

	extern const char* const set_flags [ 8 ];

	extern const char* const clear_flags [ 8 ];

	extern const char* const set_branches [ 8 ];

	extern const char* const clear_branches [ 8 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}
