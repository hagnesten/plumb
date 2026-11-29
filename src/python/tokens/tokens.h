#pragma once

#include "base/types/types.h"

namespace python {

	enum class token_kind : uint8_t {

		END,
		NEWLINE,
		INDENT,
		DEDENT,
		NAME,
		NUMBER,
		STRING,
		OPERATOR,

	};

	enum class op : uint8_t {

		NONE,
		OPEN_PAREN,
		CLOSE_PAREN,
		OPEN_BRACKET,
		CLOSE_BRACKET,
		OPEN_BRACE,
		CLOSE_BRACE,
		COMMA,
		COLON,
		SEMICOLON,
		DOT,
		AT,
		ASSIGN,
		ARROW,
		ELLIPSIS,
		WALRUS,
		PLUS,
		MINUS,
		STAR,
		SLASH,
		DOUBLE_SLASH,
		PERCENT,
		DOUBLE_STAR,
		SHIFT_LEFT,
		SHIFT_RIGHT,
		AMPERSAND,
		PIPE,
		CARET,
		TILDE,
		LESS,
		GREATER,
		LESS_EQUAL,
		GREATER_EQUAL,
		EQUAL,
		NOT_EQUAL,
		PLUS_ASSIGN,
		MINUS_ASSIGN,
		STAR_ASSIGN,
		SLASH_ASSIGN,
		DOUBLE_SLASH_ASSIGN,
		PERCENT_ASSIGN,
		DOUBLE_STAR_ASSIGN,
		SHIFT_LEFT_ASSIGN,
		SHIFT_RIGHT_ASSIGN,
		AND_ASSIGN,
		OR_ASSIGN,
		XOR_ASSIGN,
		AT_ASSIGN,
		IN_OP,
		NOT_IN,
		IS,
		IS_NOT,
		NOT,

	};

	enum string_flag : uint8_t {

		STRING_BYTES = 1,
		STRING_FORMAT = 2,
		STRING_RAW = 4,

	};

	struct operator_spelling {

		const wchar_t* text;
		op mark;

	};

	struct token {

		token_kind type = token_kind::END;
		op mark = op::NONE;
		uint8_t flags = 0;
		int32_t text = -1;
		int32_t line = 0;
		int32_t column = 0;

	};

}
