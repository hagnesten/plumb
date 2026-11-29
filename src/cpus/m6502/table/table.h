#pragma once

#include "isa/description/description.h"

namespace cpus::m6502 {

	enum mode_bit : uint16_t {

		CMOS = 1,
		ROCKWELL = 2,
		NATIVE = 4,
		WIDE_A = 8,
		WIDE_INDEX = 16,

	};

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const arithmetic_names [ 8 ];

	extern const char* const immediate_names [ 8 ];

	extern const char* const branch_names [ 8 ];

	extern const char* const shift_names [ 4 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

	extern const isa::description cmos;

	extern const isa::description wide;

	extern const isa::description wide_a;

	extern const isa::description wide_x;

	extern const isa::description native;

}
