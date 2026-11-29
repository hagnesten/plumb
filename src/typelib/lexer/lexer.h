#pragma once

#include "base/types/types.h"
#include "typelib/pool/pool.h"

namespace typelib {

	enum class token_kind : uint8_t {

		END,
		NAME,
		NUMBER,
		CHARACTER,
		STRING,
		PUNCT,
		OTHER,
		PACK,
		PLACEMARKER,

	};

	enum class mark : uint8_t {

		NONE,
		OPEN_BRACKET,
		CLOSE_BRACKET,
		OPEN_PAREN,
		CLOSE_PAREN,
		OPEN_BRACE,
		CLOSE_BRACE,
		DOT,
		ARROW,
		INCREMENT,
		DECREMENT,
		AMPERSAND,
		STAR,
		PLUS,
		MINUS,
		TILDE,
		BANG,
		SLASH,
		PERCENT,
		SHIFT_LEFT,
		SHIFT_RIGHT,
		LESS,
		GREATER,
		LESS_EQUAL,
		GREATER_EQUAL,
		EQUAL,
		NOT_EQUAL,
		CARET,
		BAR,
		AND_AND,
		OR_OR,
		QUESTION,
		COLON,
		SEMICOLON,
		ELLIPSIS,
		ASSIGN,
		STAR_ASSIGN,
		SLASH_ASSIGN,
		PERCENT_ASSIGN,
		PLUS_ASSIGN,
		MINUS_ASSIGN,
		SHIFT_LEFT_ASSIGN,
		SHIFT_RIGHT_ASSIGN,
		AND_ASSIGN,
		XOR_ASSIGN,
		OR_ASSIGN,
		COMMA,
		HASH,
		HASH_HASH,
		SCOPE,
		DOT_STAR,
		ARROW_STAR,
		COUNT,

	};

	enum token_flag : uint8_t {

		AT_LINE_START = 1,
		AFTER_SPACE = 2,
		NO_EXPAND = 4,

	};

	struct token {

		uint32_t text = 0;
		int32_t line = 0;
		uint16_t file = 0;
		token_kind kind = token_kind::END;
		uint8_t flags = 0;
		mark punct = mark::NONE;
		uint8_t arg = 0;

	};

	extern const char* const mark_texts [ static_cast < int32_t > ( mark::COUNT ) ];

	bool name_start ( char c );

	bool name_char ( char c );

	bool digit_char ( char c );

	class lexer {

	public:

		void start ( const char* data, int32_t size, const int32_t* splices, int32_t splice_count, uint16_t file, pool* names, const uint32_t* mark_ids );

		void next ( token& out );

		int32_t line ( ) const;

		bool finished ( ) const;

	private:

		const char* data = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t line_number = 1;
		const int32_t* splices = nullptr;
		int32_t splice_count = 0;
		int32_t splice_at = 0;
		uint16_t file = 0;
		bool line_start = true;
		pool* names = nullptr;
		const uint32_t* mark_ids = nullptr;

		int32_t match_mark ( mark& out ) const;

		int32_t scan_quoted ( int32_t from, char quote ) const;

		int32_t scan_number ( int32_t from ) const;

		int32_t literal_prefix ( int32_t from ) const;

	};

}
