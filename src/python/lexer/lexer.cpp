#include "python/lexer/lexer.h"
#include "python/floats/floats.h"
#include "base/strings/strings.h"

const python::operator_spelling python::spellings [ ] = {
	{ L"**=", op::DOUBLE_STAR_ASSIGN }, { L"//=", op::DOUBLE_SLASH_ASSIGN }, { L">>=", op::SHIFT_RIGHT_ASSIGN }, { L"<<=", op::SHIFT_LEFT_ASSIGN },
	{ L"...", op::ELLIPSIS }, { L"->", op::ARROW }, { L":=", op::WALRUS }, { L"**", op::DOUBLE_STAR }, { L"//", op::DOUBLE_SLASH },
	{ L"<<", op::SHIFT_LEFT }, { L">>", op::SHIFT_RIGHT }, { L"<=", op::LESS_EQUAL }, { L">=", op::GREATER_EQUAL }, { L"==", op::EQUAL },
	{ L"!=", op::NOT_EQUAL }, { L"+=", op::PLUS_ASSIGN }, { L"-=", op::MINUS_ASSIGN }, { L"*=", op::STAR_ASSIGN }, { L"/=", op::SLASH_ASSIGN },
	{ L"%=", op::PERCENT_ASSIGN }, { L"&=", op::AND_ASSIGN }, { L"|=", op::OR_ASSIGN }, { L"^=", op::XOR_ASSIGN }, { L"@=", op::AT_ASSIGN },
	{ L"(", op::OPEN_PAREN }, { L")", op::CLOSE_PAREN }, { L"[", op::OPEN_BRACKET }, { L"]", op::CLOSE_BRACKET }, { L"{", op::OPEN_BRACE },
	{ L"}", op::CLOSE_BRACE }, { L",", op::COMMA }, { L":", op::COLON }, { L";", op::SEMICOLON }, { L".", op::DOT }, { L"@", op::AT },
	{ L"=", op::ASSIGN }, { L"+", op::PLUS }, { L"-", op::MINUS }, { L"*", op::STAR }, { L"/", op::SLASH }, { L"%", op::PERCENT },
	{ L"&", op::AMPERSAND }, { L"|", op::PIPE }, { L"^", op::CARET }, { L"~", op::TILDE }, { L"<", op::LESS }, { L">", op::GREATER }
};

const int32_t python::spelling_count = sizeof ( spellings ) / sizeof ( spellings [ 0 ] );

bool python::name_start ( wchar_t c ) {

	return ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) || c == L'_' || c >= 0x80;

}

bool python::name_part ( wchar_t c ) {

	return name_start ( c ) || ( c >= L'0' && c <= L'9' );

}

bool python::set_problem ( problem& error, int32_t line, int32_t column, const wchar_t* message ) {

	error.set = true;
	error.line = line;
	error.column = column;
	base::copy_text ( message, error.message, 400 );

	return false;

}

bool python::unescape ( const wchar_t* text, int32_t length, bool bytes, base::list < wchar_t >& out ) {

	for ( int32_t i = 0; i < length; i++ ) {

		wchar_t c = text [ i ];

		if ( c != L'\\' || i + 1 >= length ) {

			out.push ( c );

			continue;

		}

		wchar_t e = text [ ++i ];

		switch ( e ) {

			case L'\n':
				break;

			case L'\r':

				if ( i + 1 < length && text [ i + 1 ] == L'\n' )
					i++;

				break;

			case L'\\':
				out.push ( L'\\' );
				break;

			case L'\'':
				out.push ( L'\'' );
				break;

			case L'"':
				out.push ( L'"' );
				break;

			case L'a':
				out.push ( 7 );
				break;

			case L'b':
				out.push ( 8 );
				break;

			case L'f':
				out.push ( 12 );
				break;

			case L'n':
				out.push ( L'\n' );
				break;

			case L'r':
				out.push ( L'\r' );
				break;

			case L't':
				out.push ( L'\t' );
				break;

			case L'v':
				out.push ( 11 );
				break;

			case L'x':
			case L'u':
			case L'U': {

				if ( bytes && e != L'x' ) {

					out.push ( L'\\' );
					out.push ( e );

					break;

				}

				int32_t wanted = e == L'x' ? 2 : ( e == L'u' ? 4 : 8 );
				uint32_t code = 0;

				for ( int32_t k = 0; k < wanted; k++ ) {

					if ( i + 1 >= length || base::hex_value ( text [ i + 1 ] ) < 0 )
						return false;

					code = code * 16 + static_cast < uint32_t > ( base::hex_value ( text [ ++i ] ) );

				}

				if ( code > 0x10FFFF )
					return false;

				if ( code >= 0x10000 ) {

					code -= 0x10000;
					out.push ( static_cast < wchar_t > ( 0xD800 + ( code >> 10 ) ) );
					out.push ( static_cast < wchar_t > ( 0xDC00 + ( code & 0x3FF ) ) );

				} else
					out.push ( static_cast < wchar_t > ( code ) );

				break;

			}

			default: {

				if ( e >= L'0' && e <= L'7' ) {

					uint32_t code = static_cast < uint32_t > ( e - L'0' );

					for ( int32_t k = 0; k < 2 && i + 1 < length && text [ i + 1 ] >= L'0' && text [ i + 1 ] <= L'7'; k++ )
						code = code * 8 + static_cast < uint32_t > ( text [ ++i ] - L'0' );

					out.push ( static_cast < wchar_t > ( code ) );

					break;

				}

				out.push ( L'\\' );
				out.push ( e );

				break;

			}

		}

	}

	return true;

}

bool python::lexer::fail ( const wchar_t* message ) {

	return set_problem ( error, line, static_cast < int32_t > ( at - line_start ) + 1, message );

}

void python::lexer::advance ( ) {

	if ( *at == L'\n' ) {

		line++;
		line_start = at + 1;

	}

	at++;

}

bool python::lexer::read_number ( token& item ) {

	const wchar_t* start = at;
	base::list < wchar_t > digits;
	int32_t radix = 10;
	bool real = false;

	if ( at [ 0 ] == L'0' && ( at [ 1 ] == L'x' || at [ 1 ] == L'X' || at [ 1 ] == L'o' || at [ 1 ] == L'O' || at [ 1 ] == L'b' || at [ 1 ] == L'B' ) ) {

		wchar_t marker = at [ 1 ] | 0x20;

		radix = marker == L'x' ? 16 : ( marker == L'o' ? 8 : 2 );
		at += 2;

		while ( name_part ( *at ) )
			digits.push ( *at++ );

	} else {

		while ( ( *at >= L'0' && *at <= L'9' ) || *at == L'_' )
			digits.push ( *at++ );

		if ( *at == L'.' && at [ 1 ] != L'.' ) {

			real = true;
			digits.push ( *at++ );

			while ( ( *at >= L'0' && *at <= L'9' ) || *at == L'_' )
				digits.push ( *at++ );

		}

		if ( ( *at == L'e' || *at == L'E' ) && ( ( at [ 1 ] >= L'0' && at [ 1 ] <= L'9' ) || ( ( at [ 1 ] == L'+' || at [ 1 ] == L'-' ) && at [ 2 ] >= L'0' && at [ 2 ] <= L'9' ) ) ) {

			real = true;
			digits.push ( *at++ );

			if ( *at == L'+' || *at == L'-' )
				digits.push ( *at++ );

			while ( ( *at >= L'0' && *at <= L'9' ) || *at == L'_' )
				digits.push ( *at++ );

		}

		if ( *at == L'j' || *at == L'J' )
			return fail ( L"Complex numbers are not supported." );

		if ( name_start ( *at ) )
			return fail ( L"Invalid decimal literal." );

	}

	item.type = token_kind::NUMBER;

	if ( real ) {

		double number = 0.0;

		if ( !float_parse ( digits.data ( ), digits.count ( ), number ) )
			return fail ( L"Invalid float literal." );

		item.text = code.constant ( value::real ( number ) );

		return true;

	}

	big parsed;

	if ( !big_from_text ( parsed, digits.data ( ), digits.count ( ), radix ) ) {

		at = start;

		return fail ( L"Invalid integer literal." );

	}

	int64_t small = 0;

	if ( big_fits ( parsed, small ) ) {

		item.text = code.constant ( value::integer ( small ) );

		return true;

	}

	big_object* made = new_big ( *code.memory );

	made->number = base::move ( parsed );
	item.text = code.constant ( value::adopt ( made ) );

	return true;

}

bool python::lexer::read_string ( token& item, uint8_t flags ) {

	wchar_t quote = *at;
	bool triple = at [ 1 ] == quote && at [ 2 ] == quote;
	int32_t open_line = line;

	at += triple ? 3 : 1;

	const wchar_t* body = at;

	for ( ;; ) {

		if ( !*at ) {

			line = open_line;

			return fail ( L"This string is never closed." );

		}

		if ( *at == L'\\' && at [ 1 ] ) {

			advance ( );
			advance ( );

			continue;

		}

		if ( !triple && ( *at == L'\n' || *at == L'\r' ) )
			return fail ( L"This string is never closed before the end of the line." );

		if ( *at == quote && ( !triple || ( at [ 1 ] == quote && at [ 2 ] == quote ) ) )
			break;

		advance ( );

	}

	int32_t length = static_cast < int32_t > ( at - body );

	at += triple ? 3 : 1;
	item.type = token_kind::STRING;
	item.flags = flags;

	base::list < wchar_t > text;

	if ( ( flags & STRING_RAW ) || ( flags & STRING_FORMAT ) ) {

		for ( int32_t i = 0; i < length; i++ ) {

			if ( body [ i ] == L'\r' && i + 1 < length && body [ i + 1 ] == L'\n' )
				continue;

			text.push ( body [ i ] );

		}

	} else {

		base::list < wchar_t > clean;

		for ( int32_t i = 0; i < length; i++ ) {

			if ( body [ i ] == L'\r' && i + 1 < length && body [ i + 1 ] == L'\n' )
				continue;

			clean.push ( body [ i ] );

		}

		if ( !unescape ( clean.data ( ), clean.count ( ), ( flags & STRING_BYTES ) != 0, text ) )
			return fail ( L"Invalid escape sequence in a string." );

	}

	if ( flags & STRING_BYTES ) {

		bytes_object* made = new_bytes ( *code.memory );

		for ( wchar_t c : text ) {

			if ( c > 0xFF )
				return fail ( L"Bytes can only contain ASCII literal characters." );

			made->data.push ( static_cast < uint8_t > ( c ) );

		}

		item.text = code.constant ( value::adopt ( made ) );

		return true;

	}

	item.text = code.constant ( value::adopt ( new_str ( *code.memory, text.data ( ), text.count ( ) ) ) );

	return true;

}

bool python::lexer::run ( const wchar_t* source, base::list < token >& out ) {

	base::list < int32_t > indents;
	int32_t depth = 0;
	bool line_begin = true;
	bool line_tokens = false;

	at = source;
	line_start = source;
	line = 1;
	indents.push ( 0 );

	auto emit = [ & ] ( token_kind type, int32_t token_line, int32_t token_column ) -> token& {

		token& made = out.emplace ( );

		made.type = type;
		made.line = token_line;
		made.column = token_column;

		return made;

	};

	if ( *at == 0xFEFF )
		at++;

	for ( ;; ) {

		if ( line_begin && depth == 0 ) {

			int32_t width = 0;

			while ( *at == L' ' || *at == L'\t' || *at == L'\f' ) {

				width = *at == L'\t' ? ( width / 8 + 1 ) * 8 : ( *at == L' ' ? width + 1 : 0 );
				at++;

			}

			if ( *at == L'#' ) {

				while ( *at && *at != L'\n' )
					at++;

			}

			if ( *at == L'\r' && at [ 1 ] == L'\n' )
				at++;

			if ( *at == L'\n' ) {

				advance ( );

				continue;

			}

			if ( !*at )
				break;

			if ( *at == L'\r' ) {

				at++;

				continue;

			}

			line_begin = false;

			int32_t column = static_cast < int32_t > ( at - line_start ) + 1;

			if ( width > indents.back ( ) ) {

				indents.push ( width );
				emit ( token_kind::INDENT, line, column );

			} else {

				while ( width < indents.back ( ) ) {

					indents.pop ( );
					emit ( token_kind::DEDENT, line, column );

				}

				if ( width != indents.back ( ) )
					return fail ( L"Unindent does not match any outer indentation level." );

			}

		}

		wchar_t c = *at;

		if ( !c )
			break;

		if ( c == L' ' || c == L'\t' || c == L'\f' ) {

			at++;

			continue;

		}

		if ( c == L'#' ) {

			while ( *at && *at != L'\n' && *at != L'\r' )
				at++;

			continue;

		}

		if ( c == L'\\' && ( at [ 1 ] == L'\n' || ( at [ 1 ] == L'\r' && at [ 2 ] == L'\n' ) ) ) {

			at++;

			if ( *at == L'\r' )
				at++;

			advance ( );

			continue;

		}

		if ( c == L'\n' || c == L'\r' ) {

			if ( c == L'\r' && at [ 1 ] == L'\n' )
				at++;

			if ( depth == 0 && line_tokens )
				emit ( token_kind::NEWLINE, line, static_cast < int32_t > ( at - line_start ) + 1 );

			if ( *at == L'\n' )
				advance ( );
			else
				at++;

			if ( depth == 0 ) {

				line_begin = true;
				line_tokens = false;

			}

			continue;

		}

		int32_t column = static_cast < int32_t > ( at - line_start ) + 1;
		token item;

		item.line = line;
		item.column = column;
		line_tokens = true;

		if ( name_start ( c ) ) {

			const wchar_t* start = at;

			while ( name_part ( *at ) )
				at++;

			int32_t length = static_cast < int32_t > ( at - start );

			if ( length <= 2 && ( *at == L'"' || *at == L'\'' ) ) {

				uint8_t flags = 0;
				bool prefix = true;

				for ( int32_t i = 0; i < length && prefix; i++ ) {

					wchar_t p = start [ i ] | 0x20;

					if ( p == L'r' && !( flags & STRING_RAW ) )
						flags |= STRING_RAW;
					else if ( p == L'b' && !( flags & ( STRING_BYTES | STRING_FORMAT ) ) )
						flags |= STRING_BYTES;
					else if ( p == L'f' && !( flags & ( STRING_BYTES | STRING_FORMAT ) ) )
						flags |= STRING_FORMAT;
					else
						prefix = false;

				}

				if ( prefix ) {

					if ( !read_string ( item, flags ) )
						return false;

					out.push ( item );

					continue;

				}

			}

			item.type = token_kind::NAME;
			item.text = code.intern ( start, length );
			out.push ( item );

			continue;

		}

		if ( ( c >= L'0' && c <= L'9' ) || ( c == L'.' && at [ 1 ] >= L'0' && at [ 1 ] <= L'9' ) ) {

			if ( !read_number ( item ) )
				return false;

			out.push ( item );

			continue;

		}

		if ( c == L'"' || c == L'\'' ) {

			if ( !read_string ( item, 0 ) )
				return false;

			out.push ( item );

			continue;

		}

		bool matched = false;

		for ( int32_t s = 0; s < spelling_count; s++ ) {

			const operator_spelling& spelling = spellings [ s ];
			int32_t k = 0;

			while ( spelling.text [ k ] && at [ k ] == spelling.text [ k ] )
				k++;

			if ( spelling.text [ k ] )
				continue;

			at += k;
			item.type = token_kind::OPERATOR;
			item.mark = spelling.mark;
			matched = true;

			if ( spelling.mark == op::OPEN_PAREN || spelling.mark == op::OPEN_BRACKET || spelling.mark == op::OPEN_BRACE )
				depth++;
			else if ( ( spelling.mark == op::CLOSE_PAREN || spelling.mark == op::CLOSE_BRACKET || spelling.mark == op::CLOSE_BRACE ) && depth > 0 )
				depth--;

			out.push ( item );

			break;

		}

		if ( !matched ) {

			wchar_t message [ 64 ] = L"Unexpected character in the source.";

			return fail ( message );

		}

	}

	int32_t column = static_cast < int32_t > ( at - line_start ) + 1;

	if ( line_tokens )
		emit ( token_kind::NEWLINE, line, column );

	while ( indents.count ( ) > 1 ) {

		indents.pop ( );
		emit ( token_kind::DEDENT, line, column );

	}

	emit ( token_kind::END, line, column );

	return true;

}
