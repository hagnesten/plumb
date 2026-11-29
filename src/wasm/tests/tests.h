#pragma once

#include "base/types/types.h"
#include "wasm/instruction/instruction.h"

namespace wasm {

	int32_t self_test ( wchar_t* report, int32_t room );

	struct text_case {

		uint8_t bytes [ 24 ];
		uint8_t length;
		const wchar_t* text;

	};

	struct flow_case {

		uint8_t bytes [ 4 ];
		uint8_t length;
		flow control;
		role kind;

	};

	extern const text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	extern const uint8_t locals_case [ 9 ];

}
