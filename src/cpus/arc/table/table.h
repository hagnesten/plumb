#pragma once

#include "isa/description/description.h"

namespace cpus::arc {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const registers [ 64 ];

	extern const char* const alu_names [ 64 ];

	extern const char* const flag_suffix [ 2 ];

	extern const char* const compact_registers [ 8 ];

	extern const char* const conditions [ 32 ];

	extern const char* const sizes [ 4 ];

	extern const char* const branch_conditions [ 16 ];

	extern const char* const delay_suffix [ 2 ];

	extern const char* const extend_suffix [ 2 ];

	extern const char* const address_modes [ 4 ];

	extern const char* const cache_suffix [ 2 ];

	extern const char* const single_names [ 64 ];

	extern const char* const extension_names [ 64 ];

	extern const char* const short_conditions [ 8 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}