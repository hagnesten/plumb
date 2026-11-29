#include "typelib/lexer/lexer.h"

const char* const typelib::mark_texts [ static_cast < int32_t > ( mark::COUNT ) ] = {
	"", "[", "]", "(", ")", "{", "}", ".", "->", "++", "--", "&", "*", "+", "-", "~", "!",
	"/", "%", "<<", ">>", "<", ">", "<=", ">=", "==", "!=", "^", "|", "&&", "||", "?", ":", ";", "...",
	"=", "*=", "/=", "%=", "+=", "-=", "<<=", ">>=", "&=", "^=", "|=", ",", "#", "##", "::", ".*", "->*"
};

bool typelib::name_start ( char c ) {

	return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_' || c == '$' || static_cast < uint8_t > ( c ) >= 0x80;

}

bool typelib::name_char ( char c ) {

	return name_start ( c ) || ( c >= '0' && c <= '9' );

}

bool typelib::digit_char ( char c ) {

	return c >= '0' && c <= '9';

}

void typelib::lexer::start ( const char* source, int32_t length, const int32_t* splice_list, int32_t splice_total, uint16_t file_index, pool* pool_ref, const uint32_t* ids ) {

	data = source;
	size = length;
	at = 0;
	line_number = 1;
	splices = splice_list;
	splice_count = splice_total;
	splice_at = 0;
	file = file_index;
	line_start = true;
	names = pool_ref;
	mark_ids = ids;

}

int32_t typelib::lexer::line ( ) const {

	return line_number;

}

bool typelib::lexer::finished ( ) const {

	return at >= size;

}

int32_t typelib::lexer::scan_quoted ( int32_t from, char quote ) const {

	int32_t i = from + 1;

	while ( i < size && data [ i ] != quote && data [ i ] != '\n' ) {

		if ( data [ i ] == '\\' && i + 1 < size && data [ i + 1 ] != '\n' )
			i += 2;
		else
			i++;

	}

	if ( i < size && data [ i ] == quote )
		i++;

	return i;

}

int32_t typelib::lexer::scan_number ( int32_t from ) const {

	int32_t i = from + 1;

	while ( i < size ) {

		char c = data [ i ];

		if ( ( c == '+' || c == '-' ) && ( data [ i - 1 ] == 'e' || data [ i - 1 ] == 'E' || data [ i - 1 ] == 'p' || data [ i - 1 ] == 'P' ) ) {

			i++;

			continue;

		}

		if ( c == '\'' && i + 1 < size && name_char ( data [ i + 1 ] ) && name_char ( data [ i - 1 ] ) ) {

			i++;

			continue;

		}

		if ( !name_char ( c ) && c != '.' )
			break;

		i++;

	}

	return i;

}

int32_t typelib::lexer::literal_prefix ( int32_t from ) const {

	char c = data [ from ];
	char d = from + 1 < size ? data [ from + 1 ] : 0;

	if ( c == 'L' || c == 'U' || c == 'u' ) {

		if ( d == '\'' || d == '"' )
			return 1;

		if ( c == 'u' && d == '8' && from + 2 < size && ( data [ from + 2 ] == '\'' || data [ from + 2 ] == '"' ) )
			return 2;

	}

	return 0;

}

int32_t typelib::lexer::match_mark ( mark& out ) const {

	char c = data [ at ];
	char d = at + 1 < size ? data [ at + 1 ] : 0;
	char e = at + 2 < size ? data [ at + 2 ] : 0;

	switch ( c ) {

		case '[': out = mark::OPEN_BRACKET; return 1;
		case ']': out = mark::CLOSE_BRACKET; return 1;
		case '(': out = mark::OPEN_PAREN; return 1;
		case ')': out = mark::CLOSE_PAREN; return 1;
		case '{': out = mark::OPEN_BRACE; return 1;
		case '}': out = mark::CLOSE_BRACE; return 1;
		case '~': out = mark::TILDE; return 1;
		case '?': out = mark::QUESTION; return 1;
		case ';': out = mark::SEMICOLON; return 1;
		case ',': out = mark::COMMA; return 1;

		case '.':

			if ( d == '.' && e == '.' ) {

				out = mark::ELLIPSIS;

				return 3;

			}

			if ( d == '*' ) {

				out = mark::DOT_STAR;

				return 2;

			}

			out = mark::DOT;

			return 1;

		case '-':

			if ( d == '>' && e == '*' ) {

				out = mark::ARROW_STAR;

				return 3;

			}

			if ( d == '>' ) {

				out = mark::ARROW;

				return 2;

			}

			if ( d == '-' ) {

				out = mark::DECREMENT;

				return 2;

			}

			if ( d == '=' ) {

				out = mark::MINUS_ASSIGN;

				return 2;

			}

			out = mark::MINUS;

			return 1;

		case '+':

			if ( d == '+' ) {

				out = mark::INCREMENT;

				return 2;

			}

			if ( d == '=' ) {

				out = mark::PLUS_ASSIGN;

				return 2;

			}

			out = mark::PLUS;

			return 1;

		case '&':

			if ( d == '&' ) {

				out = mark::AND_AND;

				return 2;

			}

			if ( d == '=' ) {

				out = mark::AND_ASSIGN;

				return 2;

			}

			out = mark::AMPERSAND;

			return 1;

		case '|':

			if ( d == '|' ) {

				out = mark::OR_OR;

				return 2;

			}

			if ( d == '=' ) {

				out = mark::OR_ASSIGN;

				return 2;

			}

			out = mark::BAR;

			return 1;

		case '*':

			if ( d == '=' ) {

				out = mark::STAR_ASSIGN;

				return 2;

			}

			out = mark::STAR;

			return 1;

		case '/':

			if ( d == '=' ) {

				out = mark::SLASH_ASSIGN;

				return 2;

			}

			out = mark::SLASH;

			return 1;

		case '%':

			if ( d == ':' && e == '%' && at + 3 < size && data [ at + 3 ] == ':' ) {

				out = mark::HASH_HASH;

				return 4;

			}

			if ( d == ':' ) {

				out = mark::HASH;

				return 2;

			}

			if ( d == '>' ) {

				out = mark::CLOSE_BRACE;

				return 2;

			}

			if ( d == '=' ) {

				out = mark::PERCENT_ASSIGN;

				return 2;

			}

			out = mark::PERCENT;

			return 1;

		case '<':

			if ( d == '<' && e == '=' ) {

				out = mark::SHIFT_LEFT_ASSIGN;

				return 3;

			}

			if ( d == '<' ) {

				out = mark::SHIFT_LEFT;

				return 2;

			}

			if ( d == '=' ) {

				out = mark::LESS_EQUAL;

				return 2;

			}

			if ( d == ':' ) {

				out = mark::OPEN_BRACKET;

				return 2;

			}

			if ( d == '%' ) {

				out = mark::OPEN_BRACE;

				return 2;

			}

			out = mark::LESS;

			return 1;

		case '>':

			if ( d == '>' && e == '=' ) {

				out = mark::SHIFT_RIGHT_ASSIGN;

				return 3;

			}

			if ( d == '>' ) {

				out = mark::SHIFT_RIGHT;

				return 2;

			}

			if ( d == '=' ) {

				out = mark::GREATER_EQUAL;

				return 2;

			}

			out = mark::GREATER;

			return 1;

		case '=':

			if ( d == '=' ) {

				out = mark::EQUAL;

				return 2;

			}

			out = mark::ASSIGN;

			return 1;

		case '!':

			if ( d == '=' ) {

				out = mark::NOT_EQUAL;

				return 2;

			}

			out = mark::BANG;

			return 1;

		case '^':

			if ( d == '=' ) {

				out = mark::XOR_ASSIGN;

				return 2;

			}

			out = mark::CARET;

			return 1;

		case ':':

			if ( d == ':' ) {

				out = mark::SCOPE;

				return 2;

			}

			if ( d == '>' ) {

				out = mark::CLOSE_BRACKET;

				return 2;

			}

			out = mark::COLON;

			return 1;

		case '#':

			if ( d == '#' ) {

				out = mark::HASH_HASH;

				return 2;

			}

			out = mark::HASH;

			return 1;

		default:

			out = mark::NONE;

			return 0;

	}

}

void typelib::lexer::next ( token& out ) {

	out = token ( );
	out.file = file;

	bool spaced = false;

	while ( at < size ) {

		char c = data [ at ];

		if ( c == '\n' ) {

			at++;
			line_number++;
			line_start = true;
			spaced = false;

			continue;

		}

		if ( c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v' || c == 0 ) {

			at++;
			spaced = true;

			continue;

		}

		if ( c == '/' && at + 1 < size && data [ at + 1 ] == '*' ) {

			at += 2;

			while ( at < size && !( data [ at ] == '*' && at + 1 < size && data [ at + 1 ] == '/' ) ) {

				if ( data [ at ] == '\n' )
					line_number++;

				at++;

			}

			at = at + 2 > size ? size : at + 2;
			spaced = true;

			continue;

		}

		if ( c == '/' && at + 1 < size && data [ at + 1 ] == '/' ) {

			while ( at < size && data [ at ] != '\n' )
				at++;

			spaced = true;

			continue;

		}

		break;

	}

	while ( splice_at < splice_count && splices [ splice_at ] <= at ) {

		line_number++;
		splice_at++;

	}

	out.line = line_number;

	if ( line_start )
		out.flags |= AT_LINE_START;

	if ( spaced )
		out.flags |= AFTER_SPACE;

	if ( at >= size ) {

		out.kind = token_kind::END;

		return;

	}

	line_start = false;

	int32_t begin = at;
	char c = data [ at ];
	int32_t prefix = literal_prefix ( at );

	if ( prefix ) {

		char quote = data [ at + prefix ];

		at = scan_quoted ( at + prefix, quote );
		out.kind = quote == '"' ? token_kind::STRING : token_kind::CHARACTER;

	} else if ( name_start ( c ) ) {

		at++;

		while ( at < size && name_char ( data [ at ] ) )
			at++;

		out.kind = token_kind::NAME;

	} else if ( digit_char ( c ) || ( c == '.' && at + 1 < size && digit_char ( data [ at + 1 ] ) ) ) {

		at = scan_number ( at );
		out.kind = token_kind::NUMBER;

	} else if ( c == '"' || c == '\'' ) {

		at = scan_quoted ( at, c );
		out.kind = c == '"' ? token_kind::STRING : token_kind::CHARACTER;

	} else {

		mark found = mark::NONE;
		int32_t length = match_mark ( found );

		if ( length ) {

			at += length;
			out.kind = token_kind::PUNCT;
			out.punct = found;
			out.text = mark_ids [ static_cast < int32_t > ( found ) ];

			return;

		}

		at++;
		out.kind = token_kind::OTHER;

	}

	out.text = names->intern ( data + begin, at - begin );

}
