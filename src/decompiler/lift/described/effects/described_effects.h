#pragma once

#include "decompiler/lift/described/operands/described_operands.h"

namespace decompiler {

	uint64_t described_bit ( const dcpu& cpu, int32_t reg );

	uint64_t described_arguments ( const dcpu& cpu );

	uint64_t described_argument_mask ( const dcpu& cpu, int32_t count );

	uint64_t described_used_arguments ( const dcpu& cpu, uint64_t live, int32_t window );

	bool described_is_call ( const dins& ins );

	bool described_is_return ( const dins& ins );

	int32_t described_window ( const dcpu& cpu, const dins& ins );

	uint64_t described_call_clobbers ( const dcpu& cpu, const dins& ins );

	void described_effects ( const dcpu& cpu, const dins& ins, uint64_t& use, uint64_t& def );

}