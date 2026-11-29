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

		uint8_t bytes [ 8 ];
		uint8_t length;
		flow control;
		role kind;

	};

	struct range_case {

		uint32_t prefix;
		uint32_t first;
		uint32_t last;

	};

	extern const text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const text_case named_cases [ ];

	extern const int32_t named_case_count;

	extern const flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	extern const range_case range_cases [ ];

	extern const int32_t range_case_count;

	extern const uint8_t locals_case [ 9 ];

	extern const uint8_t typed_locals_case [ 9 ];

	bool test_names ( const void* context, kind type, uint32_t index, uint64_t scope, wchar_t* out, int32_t room );

}
