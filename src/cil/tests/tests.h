#pragma once

#include "base/types/types.h"
#include "cil/instruction/instruction.h"

namespace cil {

	int32_t self_test ( wchar_t* report, int32_t room );

	struct text_case {

		uint8_t bytes [ 16 ];
		uint8_t length;
		const wchar_t* text;

	};

	struct flow_case {

		uint8_t bytes [ 8 ];
		uint8_t length;
		flow control;
		uint64_t target;

	};

	struct real_case {

		double value;
		bool single;
		const wchar_t* text;

	};

	extern const real_case real_cases [ ];

	extern const int32_t real_case_count;

	extern const text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	constexpr uint64_t test_base = 0x2050;

}
