#pragma once

#include "isa/description/description.h"

namespace cpus::tricore {

	struct core_register {

		uint16_t address;
		const char* name;

	};

	extern const isa::entry entries [ ];

	extern const int32_t entry_count;

	extern const char* const data_registers [ 16 ];

	extern const char* const extended_registers [ 16 ];

	extern const char* const address_registers [ 16 ];

	extern const char* const quad_registers [ 16 ];

	extern const core_register core_registers [ ];

	extern const int32_t core_register_count;

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern const isa::description cpu;

}