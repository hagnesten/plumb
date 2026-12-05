#pragma once

#include "base/types/types.h"
#include "jvm/instruction/instruction.h"
#include "base/list/list.h"

namespace jvm {

	int32_t self_test ( wchar_t* report, int32_t room );

	struct text_case {

		uint8_t bytes [ 32 ];
		uint8_t length;
		uint8_t at;
		const wchar_t* text;

	};

	extern const text_case text_cases [ ];

	extern const int32_t text_case_count;

	extern const uint8_t sample_class [ ];

	extern const int32_t sample_class_size;

	extern const uint8_t lambda_class [ ];

	extern const int32_t lambda_class_size;

	extern const wchar_t* const lambda_lines [ ];

	extern const int32_t lambda_line_count;

	bool has_line ( const base::list < wchar_t >& text, const base::list < int32_t >& starts, const wchar_t* want );

	constexpr uint64_t test_base = 0x10000;

	void test_put16 ( base::list < uint8_t >& out, uint32_t value );

	void test_put32 ( base::list < uint8_t >& out, uint32_t value );

	void test_make_zip ( base::list < uint8_t >& out, const uint8_t* content, uint32_t size, bool deflated );

	void test_put64 ( base::list < uint8_t >& out, uint64_t value );

	void test_make_zip64 ( base::list < uint8_t >& out, const uint8_t* content, uint32_t size );

}