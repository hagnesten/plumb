#pragma once

#include "isa/description/description.h"

namespace cpus::hexagon {

	extern const isa::entry entries [ ];

	extern const isa::entry sub_a_entries [ ];

	extern const isa::entry sub_l1_entries [ ];

	extern const isa::entry sub_l2_entries [ ];

	extern const isa::entry sub_s1_entries [ ];

	extern const isa::entry sub_s2_entries [ ];

	extern const int32_t entry_count;

	extern const char* const registers [ 32 ];

	extern const char* const doubles [ 32 ];

	extern const char* const predicates [ 4 ];

	extern const char* const modifiers [ 2 ];

	extern const char* const controls [ 32 ];

	extern const char* const control_pairs [ 32 ];

	extern const char* const vectors [ 32 ];

	extern const char* const vector_pairs [ 32 ];

	extern const char* const vector_predicates [ 4 ];

	extern const char* const systems [ 128 ];

	extern const char* const system_pairs [ 128 ];

	extern const char* const guests [ 32 ];

	extern const char* const guest_pairs [ 32 ];

	extern const char* const vector_quads [ 32 ];

	extern const char* const sub_registers [ 16 ];

	extern const char* const sub_doubles [ 8 ];

	extern const isa::name_table tables [ ];

	extern isa::compiled cache;

	extern isa::compiled sub_a_cache;

	extern isa::compiled sub_l1_cache;

	extern isa::compiled sub_l2_cache;

	extern isa::compiled sub_s1_cache;

	extern isa::compiled sub_s2_cache;

	extern const isa::description sub_a;

	extern const isa::description sub_l1;

	extern const isa::description sub_l2;

	extern const isa::description sub_s1;

	extern const isa::description sub_s2;

	extern const isa::description cpu;

	extern const isa::description second;

	extern const isa::description third;

	extern const isa::description fourth;

}