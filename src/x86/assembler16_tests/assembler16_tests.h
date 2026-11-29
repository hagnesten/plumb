#pragma once

#include "base/types/types.h"
#include "x86/assembler16/assembler16.h"

namespace x86 {

	struct asm16_case {

		const wchar_t* text;
		uint64_t address;
		uint64_t code_base;
		const char* bytes;

	};

	struct asm16_test_names : resolver {

		bool lookup ( const wchar_t* name, uint64_t& value ) override;

	};

	extern const asm16_case asm16_cases [ ];

	extern const int32_t asm16_case_count;

	extern const asm16_case asm16_failures [ ];

	extern const int32_t asm16_failure_count;

	extern const uint8_t asm16_sweep_opcodes [ 5 ];

	bool asm16_text_same ( const wchar_t* a, const wchar_t* b );

	int32_t asm16_round_trip ( const uint8_t* bytes, int32_t count, wchar_t* first, wchar_t* second, int32_t room );

	int32_t assembler16_self_test ( wchar_t* report, int32_t room );

}
