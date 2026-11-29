#pragma once

#include "base/types/types.h"
#include "x86/decoder/decoder.h"

namespace x86 {

	struct sixteen_case {

		mode bits;
		const char* bytes;
		const wchar_t* text;

	};

	struct sixteen_flow {

		const char* bytes;
		flow control;
		bool direct;
		uint64_t target;

	};

	struct segment_prefix {

		uint8_t code;
		const wchar_t* name;

	};

	extern const sixteen_case sixteen_cases [ ];

	extern const int32_t sixteen_case_count;

	extern const sixteen_flow sixteen_flows [ ];

	extern const int32_t sixteen_flow_count;

	extern const wchar_t* const modrm_forms [ 8 ];

	extern const wchar_t* const wide_names [ 8 ];

	extern const wchar_t* const byte_names [ 8 ];

	extern const segment_prefix segment_prefixes [ 7 ];

	constexpr uint64_t sixteen_base = 0x100;

	int32_t parse_bytes ( const char* text, uint8_t* out, int32_t room );

	void signed_text ( wchar_t* out, int32_t& length, int64_t value );

	void append_text ( wchar_t* out, int32_t& length, const wchar_t* text );

	int32_t modrm_case ( uint8_t opcode, int32_t prefix, int32_t mod, int32_t reg, int32_t rm, uint8_t* bytes, wchar_t* text );

	bool check_case ( mode bits, const uint8_t* bytes, int32_t count, const wchar_t* expected, wchar_t* got );

	void report_text ( wchar_t* report, int32_t room, int32_t& used, const wchar_t* text );

	void report_ascii ( wchar_t* report, int32_t room, int32_t& used, const char* text );

	void report_number ( wchar_t* report, int32_t room, int32_t& used, int32_t value );

	int32_t self_test ( wchar_t* report, int32_t room );

}
