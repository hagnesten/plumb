#pragma once

#include "base/types/types.h"
#include "dalvik/instruction/instruction.h"
#include "dalvik/printer/printer.h"

namespace dalvik {

	int32_t self_test ( wchar_t* report, int32_t room );

	struct text_case {

		uint8_t bytes [ 10 ];
		uint8_t length;
		const wchar_t* text;

	};

	struct flow_case {

		uint8_t bytes [ 6 ];
		uint8_t length;
		flow control;
		uint64_t target;

	};

	struct piece_case {

		uint64_t address;
		uint32_t length;
		const wchar_t* text;

	};

	extern const text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const flow_case flow_cases [ ];

	extern const int32_t flow_case_count;

	extern const piece_case packed_cases [ ];

	extern const int32_t packed_case_count;

	extern const piece_case array_cases [ ];

	extern const int32_t array_case_count;

	extern const uint8_t packed_payload [ 16 ];

	extern const uint8_t array_payload [ 12 ];

	extern const uint8_t mutf8_bytes [ 19 ];

	extern const uint16_t mutf8_units [ 9 ];

	extern const uint8_t value_bytes [ 28 ];

	extern const wchar_t* const value_texts [ 9 ];

	extern const uint8_t debug_bytes [ 18 ];

	extern const uint8_t compact_code [ 16 ];

	extern const uint8_t compact_table [ 32 ];

	struct case_tally {

		text_line* out = nullptr;
		int32_t passed = 0;
		int32_t failures = 0;

		void check ( bool ok, const wchar_t* what );

	};

	void put32 ( uint8_t* at, uint32_t value );

	void fake_dex ( uint8_t* at );

	void dex_tests ( case_tally& tally );

	constexpr uint64_t test_base = 0x100;

}
