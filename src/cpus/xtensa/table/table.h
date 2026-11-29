#pragma once

#include "isa/description/description.h"

namespace cpus::xtensa {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const registers [ 16 ];

	extern const char* const booleans [ 16 ];

	extern const char* const floats [ 16 ];

	extern const char* const call_sizes [ 4 ];

	extern const char* const masks [ 16 ];

	extern const char* const constants [ 16 ];

	extern const char* const unsigned_constants [ 16 ];

	extern const char* const accumulators [ 4 ];

	extern const char* const compare_branches [ 16 ];

	extern const char* const zero_branches [ 4 ];

	extern const char* const immediate_branches [ 4 ];

	extern const char* const halves [ 4 ];

	extern const char* const mac_operations [ 4 ];

	extern const char* const signed_operations [ 4 ];

	extern const char* const low_accumulators [ 2 ];

	extern const char* const high_accumulators [ 2 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}
