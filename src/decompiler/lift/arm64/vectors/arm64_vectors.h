#pragma once

#include "base/types/types.h"
#include "arm64/instruction/instruction.h"

namespace decompiler {

	struct a64_vector_op {

		const char* mnemonic;
		const wchar_t* base;
		uint8_t flavor;
		uint8_t suffix;
		bool merges;
		bool widens;

	};

	constexpr int32_t arm64_vector_base = 6000;

	constexpr int32_t arm64_vector_slots = 16;

	extern const a64_vector_op a64_vector_ops [ ];

	extern const int32_t a64_vector_op_count;

	extern wchar_t a64_vector_names [ 128 * arm64_vector_slots ] [ 40 ];

	int32_t a64_vector_layout ( const arm64::instruction& ins, bool widens );

	int32_t arm64_vector_intrinsic ( const arm64::instruction& ins, const char* mnemonic );

	bool arm64_vector_merges ( int32_t id );

	const wchar_t* arm64_vector_name ( int32_t id );

}
