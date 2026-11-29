#pragma once

#include "base/types/types.h"
#include "base/extended/extended.h"

namespace idc {

	enum class symbol : uint8_t {

		END,
		NUMBER,
		REAL,
		STRING,
		NAME,
		LPAREN,
		RPAREN,
		LBRACE,
		RBRACE,
		LBRACKET,
		RBRACKET,
		COMMA,
		SEMICOLON,
		COLON,
		SCOPE,
		DOT,
		QUESTION,
		ASSIGN,
		PLUS,
		MINUS,
		STAR,
		SLASH,
		PERCENT,
		AMP,
		PIPE,
		CARET,
		TILDE,
		BANG,
		LESS,
		GREATER,
		LESS_EQUAL,
		GREATER_EQUAL,
		EQUAL,
		NOT_EQUAL,
		AND_AND,
		OR_OR,
		SHIFT_LEFT,
		SHIFT_RIGHT,
		PLUS_PLUS,
		MINUS_MINUS,
		PLUS_ASSIGN,
		MINUS_ASSIGN,
		STAR_ASSIGN,
		SLASH_ASSIGN,
		PERCENT_ASSIGN,
		AMP_ASSIGN,
		PIPE_ASSIGN,
		CARET_ASSIGN,
		SHIFT_LEFT_ASSIGN,
		SHIFT_RIGHT_ASSIGN,

	};

	struct token {

		symbol type = symbol::END;
		int32_t line = 0;
		int32_t column = 0;
		int32_t file = 0;
		int32_t text = -1;
		int64_t number = 0;
		base::extended real;

	};

	struct lex_cursor {

		const wchar_t* source = nullptr;
		int32_t at = 0;
		int32_t line = 1;
		int32_t line_start = 0;
		int32_t file = 0;
		bool line_begin = true;

	};

}
