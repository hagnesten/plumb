#pragma once

#include "inspect/report/report.h"

namespace inspect {

	enum class token_kind : int32_t {

		END,
		WORD,
		VARIABLE,
		COUNT,
		OFFSET,
		NUMBER,
		STRING,
		HEX,
		SYMBOL,

	};

	struct rule_token {

		token_kind kind = token_kind::END;
		base::list < char > text;
		uint64_t number = 0;
		int32_t line = 0;

	};

	struct hex_part {

		int32_t value = 0;
		int32_t mask = 0xFF;
		int32_t skip_low = 0;
		int32_t skip_high = 0;
		bool jump = false;

	};

	struct rule_string {

		base::list < char > name;
		base::list < uint8_t > bytes;
		base::list < hex_part > parts;
		bool hex = false;
		bool nocase = false;
		bool wide = false;
		bool ascii = true;
		base::list < uint64_t > hits;

	};

	enum class node_kind : int32_t {

		NUMBER,
		AND,
		OR,
		NOT,
		LESS,
		LESS_EQUAL,
		GREATER,
		GREATER_EQUAL,
		EQUAL,
		NOT_EQUAL,
		ADD,
		SUBTRACT,
		FOUND,
		COUNT,
		FIRST_OFFSET,
		AT,
		IN_RANGE,
		FILESIZE,
		READ_INT,
		OF,
		ENTRYPOINT,

	};

	struct rule_node {

		node_kind kind = node_kind::NUMBER;
		int64_t number = 0;
		int32_t left = -1;
		int32_t right = -1;
		int32_t extra = -1;
		int32_t string = -1;
		int32_t width = 0;
		bool big = false;
		bool is_signed = false;
		base::list < int32_t > strings;

	};

	struct rule {

		base::list < char > name;
		base::list < base::text > tags;
		base::list < base::text > meta;
		base::list < rule_string > strings;
		base::list < rule_node > nodes;
		int32_t root = -1;
		bool matched = false;

	};

	struct rule_set {

		base::list < rule > rules;
		base::text problem;
		int32_t problem_line = 0;

	};

	struct rule_parser {

		base::list < rule_token > tokens;
		int32_t at = 0;
		rule* current = nullptr;
		rule_set* set = nullptr;
		bool failed = false;

	};

	bool tokenize_rules ( const char* source, uint64_t length, base::list < rule_token >& out, base::writer& problem, int32_t& line );

	bool compile_rules ( const char* source, uint64_t length, rule_set& out );

	int32_t find_string ( const rule& owner, const char* name, int32_t length );

	void search_string ( rule_string& item, const byte_view& view );

	int64_t evaluate_node ( const rule& owner, int32_t index, const byte_view& view, uint64_t entry, bool& ok );

	int32_t match_rules ( rule_set& set, const byte_view& view, uint64_t entry );

	void rules_report ( const rule_set& set, info_report& out );

	bool parse_rule ( rule_parser& p );

	int32_t parse_or ( rule_parser& p );

	int32_t parse_and ( rule_parser& p );

	int32_t parse_not ( rule_parser& p );

	int32_t parse_compare ( rule_parser& p );

	int32_t parse_sum ( rule_parser& p );

	int32_t parse_primary ( rule_parser& p );

	bool parse_hex ( const rule_token& token, rule_string& out );

	extern const char* const default_rules;

}
