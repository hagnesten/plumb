#pragma once

#include "base/types/types.h"
#include "decompiler/lift/arm32/tests/arm32_tests.h"
#include "decompiler/namer/namer.h"
#include "loader/binary/binary.h"

namespace decompiler {

	struct wasm_test_names : namer {

		const loader::binary* file = nullptr;

		bool name ( uint64_t address, bool code, wchar_t* out, int32_t room ) override;

		bool literal ( uint64_t address, wchar_t* out, int32_t room ) override;

	};

	extern const uint8_t wasm_sample_bytes [ ];

	extern const int32_t wasm_sample_size;

	extern const arm32_case wasm_sample_cases [ ];

	extern const int32_t wasm_sample_case_count;

	int32_t wasm_self_test ( wchar_t* report, int32_t room );

}