#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"

namespace gauge {

	enum class value_type : int32_t {

		BYTE,
		WORD,
		DWORD,
		QWORD,
		FLOAT,
		DOUBLE,
		ASCII,
		UTF16,
		BYTES,
		COUNT,

	};

	enum class rule : int32_t {

		EXACT,
		BIGGER,
		SMALLER,
		BETWEEN,
		UNKNOWN,
		CHANGED,
		UNCHANGED,
		INCREASED,
		DECREASED,
		INCREASED_BY,
		DECREASED_BY,
		COUNT,

	};

	constexpr int32_t pattern_room = 256;

	struct pattern {

		uint8_t bytes [ pattern_room ] = { };
		uint8_t mask [ pattern_room ] = { };
		int32_t length = 0;
		bool wild = false;

	};

	struct query {

		value_type type = value_type::DWORD;
		rule test = rule::EXACT;
		uint64_t first = 0;
		uint64_t second = 0;
		double low = 0.0;
		double high = 0.0;
		double tolerance = 0.0;
		pattern text;
		bool aligned = true;
		bool case_blind = false;

	};

	extern const wchar_t* const type_names [ static_cast < int32_t > ( value_type::COUNT ) ];

	extern const wchar_t* const type_keys [ static_cast < int32_t > ( value_type::COUNT ) ];

	extern const wchar_t* const rule_names [ static_cast < int32_t > ( rule::COUNT ) ];

	bool is_real ( value_type type );

	bool is_sequence ( value_type type );

	bool needs_value ( rule test );

	bool needs_second ( rule test );

	bool needs_history ( rule test );

	int32_t fixed_size ( value_type type );

	int32_t query_size ( const query& q );

	int32_t query_step ( const query& q );

	value_type type_from_key ( const wchar_t* key );

	int32_t typed_decimals ( const wchar_t* text );

	bool parse_number ( value_type type, const wchar_t* text, bool hex, uint64_t& bits, double& real );

	bool parse_pattern ( value_type type, const wchar_t* text, pattern& out );

	bool build_query ( query& q, value_type type, rule test, const wchar_t* a, const wchar_t* b, bool hex, base::writer& problem );

	uint64_t load_bits ( const uint8_t* at, int32_t size );

	double load_real ( value_type type, const uint8_t* at );

	int64_t load_signed ( value_type type, const uint8_t* at );

	bool test_first ( const query& q, const uint8_t* at );

	bool test_next ( const query& q, const uint8_t* now, const uint8_t* before );

	void format_value ( value_type type, const uint8_t* at, int32_t length, bool hex, base::writer& out );

	bool encode_value ( value_type type, const wchar_t* text, bool hex, uint8_t* out, int32_t room, int32_t& length );

}
