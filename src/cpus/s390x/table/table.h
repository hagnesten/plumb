#pragma once

#include "isa/description/description.h"

namespace cpus::s390x {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const registers [ 16 ];

	extern const char* const float_registers [ 16 ];

	extern const char* const access_registers [ 16 ];

	extern const char* const control_registers [ 16 ];

	extern const char* const vector_registers [ 32 ];

	extern const char* const float_vectors [ 32 ];

	extern const char* const optional_registers [ 16 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}