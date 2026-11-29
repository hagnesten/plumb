#pragma once

#include "isa/description/description.h"

namespace cpus::superh {

	enum mode_bit : uint16_t {

		SH3 = 1,
		SH4 = 2,

	};

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const registers [ 16 ];

	extern const char* const bank_registers [ 8 ];

	extern const char* const float_registers [ 16 ];

	extern const char* const double_registers [ 8 ];

	extern const char* const vector_registers [ 4 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description little;

	extern const isa::description big;

	extern const isa::description older;

	extern const isa::description older_little;

}
