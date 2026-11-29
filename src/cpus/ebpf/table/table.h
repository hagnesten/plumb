#pragma once

#include "isa/description/description.h"

namespace cpus::ebpf {

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const registers [ 11 ];

	extern const char* const wide_operations [ 16 ];

	extern const char* const narrow_operations [ 16 ];

	extern const char* const wide_jumps [ 16 ];

	extern const char* const narrow_jumps [ 16 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

	extern const isa::description big;

	extern const isa::entry classic_entries [ ];

	extern const int32_t classic_entry_count;

	extern const char* const classic_operations [ 16 ];

	extern const char* const classic_jumps [ 8 ];

	extern const isa::name_table classic_tables [ ];

	extern isa::compiled classic_cache;

	extern const isa::description classic;

}
