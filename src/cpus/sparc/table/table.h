#pragma once

#include "isa/description/description.h"

namespace cpus::sparc {

	enum mode_bit : uint16_t {

		V9 = 1,

	};

	struct asi_name {

		uint8_t value;
		const char* name;

	};

	extern const asi_name asi_names [ ];

	extern const int32_t asi_name_count;

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const registers [ 32 ];

	extern const char* const alu_names [ 64 ];

	extern const char* const integer_conditions [ 16 ];

	extern const char* const annul_suffix [ 2 ];

	extern const char* const predict_suffix [ 2 ];

	extern const char* const float_conditions [ 16 ];

	extern const char* const coprocessor_conditions [ 16 ];

	extern const char* const register_conditions [ 8 ];

	extern const char* const condition_codes [ 4 ];

	extern const char* const float_codes [ 4 ];

	extern const char* const single_registers [ 32 ];

	extern const char* const double_registers [ 32 ];

	extern const char* const load_names [ 16 ];

	extern const char* const store_names [ 16 ];

	extern const char* const privileged_names [ 32 ];

	extern const char* const state_names [ 32 ];

	extern const char* const shift_names [ 4 ];

	extern const char* const index_registers [ 32 ];

	extern const char* const coprocessor_registers [ 32 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

	extern const isa::description wide;

}