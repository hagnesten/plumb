#pragma once

#include "isa/description/description.h"

namespace cpus::m68k {

	enum mode_bit : uint16_t {

		M010 = 1,
		M020 = 2,
		M030 = 4,
		M040 = 8,
		FPU = 16,
		CF = 32,
		CFB = 64,
		CFC = 128,
		ONLY020 = 256,

	};

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const immediate_names [ 8 ];

	extern const char* const bit_names [ 4 ];

	extern const char* const conditions [ 16 ];

	extern const char* const branches [ 16 ];

	extern const char* const sizes [ 4 ];

	extern const char* const move_sizes [ 4 ];

	extern const char* const word_sizes [ 2 ];

	extern const char* const signs [ 2 ];

	extern const char* const shift_names [ 4 ];

	extern const char* const directions [ 2 ];

	extern const char* const field_names [ 8 ];

	extern const char* const float_conditions [ 64 ];

	extern const char* const unary_names [ 4 ];

	extern const char* const float_operations [ 128 ];

	extern const char* const float_formats [ 8 ];

	extern const char* const cache_names [ 4 ];

	extern const char* const cache_scopes [ 4 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description m68000;

	extern const isa::description m68010;

	extern const isa::description m68020;

	extern const isa::description m68030;

	extern const isa::description m68040;

	extern const isa::description coldfire_a;

	extern const isa::description coldfire_b;

	extern const isa::description coldfire_c;

}
