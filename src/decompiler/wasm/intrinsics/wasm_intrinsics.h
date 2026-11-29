#pragma once

#include "base/types/types.h"

namespace decompiler {

	constexpr int32_t wasm_intrinsic_base = 30000;

	constexpr int32_t wasm_intrinsic_limit = 1024;

	constexpr int32_t wasm_intrinsic_width = 48;

	extern wchar_t wasm_intrinsic_texts [ wasm_intrinsic_limit ] [ wasm_intrinsic_width ];

	extern bool wasm_intrinsic_ready;

	int32_t wasm_intrinsic_id ( uint32_t opcode );

	int32_t wasm_result_id ( );

	const wchar_t* wasm_intrinsic_name ( int32_t id );

}
