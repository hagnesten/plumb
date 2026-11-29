#pragma once

#include "base/types/types.h"
#include "ppc/decoder/decoder.h"

namespace ppc {

	extern const entry vector_a_entries [ ];

	extern const int32_t vector_a_count;

	extern const entry vector_x_entries [ ];

	extern const int32_t vector_x_count;

	extern const entry vector_compare_entries [ ];

	extern const int32_t vector_compare_count;

	extern const entry vector_memory_entries [ ];

	extern const int32_t vector_memory_count;

	extern const entry vsx_three_entries [ ];

	extern const int32_t vsx_three_count;

	extern const entry vsx_two_entries [ ];

	extern const int32_t vsx_two_count;

	bool vector ( uint32_t code, instruction& out );

	bool vector_memory ( uint32_t code, instruction& out, bool& handled );

	bool vsx_permute ( uint32_t code, instruction& out );

	bool vsx_compare ( uint32_t code, instruction& out );

	bool vsx ( uint32_t code, instruction& out );

}
