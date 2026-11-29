#include "idc/lexer/lexer.h"
#include "idc/convert/convert.h"
#include "base/strings/strings.h"

bool idc::name_start ( wchar_t c ) {

	return ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) || c == L'_' || c == L'$';

}

bool idc::name_char ( wchar_t c ) {

	return name_start ( c ) || ( c >= L'0' && c <= L'9' );

}

bool idc::space_char ( wchar_t c ) {

	return c == L' ' || c == L'\t' || c == L'\r' || c == L'\f' || c == L'\v';

}

bool idc::engine::lex_error ( const lex_cursor& cursor, const wchar_t* message ) {

	error.set = true;
	error.line = cursor.line;
	error.column = cursor.at - cursor.line_start + 1;
	base::copy_text ( message, error.message, 400 );

	if ( cursor.file >= 0 && cursor.file < files.count ( ) )
		base::copy_text ( files [ static_cast < size_t > ( cursor.file ) ].data ( ), error.file, 260 );

	return false;

}

bool idc::engine::active ( ) const {

	return conditions.empty ( ) || ( conditions.back ( ) & 1 );

}

void idc::engine::skip_line ( lex_cursor& cursor ) {

	const wchar_t* source = cursor.source;

	while ( source [ cursor.at ] && source [ cursor.at ] != L'\n' )
		cursor.at++;

	if ( source [ cursor.at ] == L'\n' ) {

		cursor.at++;
		cursor.line++;
		cursor.line_start = cursor.at;

	}

	cursor.line_begin = true;

}

bool idc::engine::lex ( const wchar_t* source, int32_t file, int32_t nesting ) {

	lex_cursor cursor;

	cursor.source = source;
	cursor.file = file;

	for ( ;; ) {

		if ( cursor.line_begin ) {

			while ( space_char ( source [ cursor.at ] ) )
				cursor.at++;

			if ( source [ cursor.at ] == L'#' ) {

				cursor.at++;

				if ( !directive ( cursor, nesting ) )
					return false;

				continue;

			}

			if ( !active ( ) ) {

				if ( !source [ cursor.at ] )
					break;

				skip_line ( cursor );

				continue;

			}

		}

		token item;

		if ( !next_raw ( cursor, item ) )
			return false;

		if ( item.type == symbol::END ) {

			if ( !source [ cursor.at ] )
				break;

			continue;

		}

		if ( !emit ( cursor, item ) )
			return false;

	}

	return true;

}

bool idc::engine::next_raw ( lex_cursor& cursor, token& out ) {

	const wchar_t* source = cursor.source;

	out = token ( );

	for ( ;; ) {

		wchar_t c = source [ cursor.at ];

		if ( space_char ( c ) ) {

			cursor.at++;

			continue;

		}

		if ( c == L'\\' && ( source [ cursor.at + 1 ] == L'\n' || ( source [ cursor.at + 1 ] == L'\r' && source [ cursor.at + 2 ] == L'\n' ) ) ) {

			cursor.at += source [ cursor.at + 1 ] == L'\n' ? 2 : 3;
			cursor.line++;
			cursor.line_start = cursor.at;

			continue;

		}

		if ( c == L'\n' ) {

			cursor.at++;
			cursor.line++;
			cursor.line_start = cursor.at;
			cursor.line_begin = true;
			out.type = symbol::END;

			return true;

		}

		if ( c == L'/' && source [ cursor.at + 1 ] == L'/' ) {

			while ( source [ cursor.at ] && source [ cursor.at ] != L'\n' )
				cursor.at++;

			continue;

		}

		if ( c == L'/' && source [ cursor.at + 1 ] == L'*' ) {

			lex_cursor opened = cursor;

			cursor.at += 2;

			while ( source [ cursor.at ] && !( source [ cursor.at ] == L'*' && source [ cursor.at + 1 ] == L'/' ) ) {

				if ( source [ cursor.at ] == L'\n' ) {

					cursor.line++;
					cursor.line_start = cursor.at + 1;

				}

				cursor.at++;

			}

			if ( !source [ cursor.at ] )
				return lex_error ( opened, L"This comment is never closed." );

			cursor.at += 2;

			continue;

		}

		break;

	}

	cursor.line_begin = false;
	out.line = cursor.line;
	out.column = cursor.at - cursor.line_start + 1;
	out.file = cursor.file;

	wchar_t c = source [ cursor.at ];

	if ( !c ) {

		out.type = symbol::END;

		return true;

	}

	if ( name_start ( c ) ) {

		int32_t start = cursor.at;

		while ( name_char ( source [ cursor.at ] ) )
			cursor.at++;

		out.type = symbol::NAME;
		out.text = intern ( source + start, cursor.at - start );

		return true;

	}

	if ( ( c >= L'0' && c <= L'9' ) || ( c == L'.' && source [ cursor.at + 1 ] >= L'0' && source [ cursor.at + 1 ] <= L'9' ) )
		return lex_number ( cursor, out );

	if ( c == L'"' || c == L'\'' )
		return lex_quoted ( cursor, out, c );

	wchar_t d = source [ cursor.at + 1 ];
	wchar_t e = d ? source [ cursor.at + 2 ] : 0;
	int32_t width = 1;
	symbol mark = symbol::END;

	if ( c == L'<' && d == L'<' && e == L'=' ) {

		mark = symbol::SHIFT_LEFT_ASSIGN;
		width = 3;

	} else if ( c == L'>' && d == L'>' && e == L'=' ) {

		mark = symbol::SHIFT_RIGHT_ASSIGN;
		width = 3;

	} else {

		width = 2;

		if ( c == L':' && d == L':' )
			mark = symbol::SCOPE;
		else if ( c == L'+' && d == L'+' )
			mark = symbol::PLUS_PLUS;
		else if ( c == L'-' && d == L'-' )
			mark = symbol::MINUS_MINUS;
		else if ( c == L'+' && d == L'=' )
			mark = symbol::PLUS_ASSIGN;
		else if ( c == L'-' && d == L'=' )
			mark = symbol::MINUS_ASSIGN;
		else if ( c == L'*' && d == L'=' )
			mark = symbol::STAR_ASSIGN;
		else if ( c == L'/' && d == L'=' )
			mark = symbol::SLASH_ASSIGN;
		else if ( c == L'%' && d == L'=' )
			mark = symbol::PERCENT_ASSIGN;
		else if ( c == L'&' && d == L'=' )
			mark = symbol::AMP_ASSIGN;
		else if ( c == L'|' && d == L'=' )
			mark = symbol::PIPE_ASSIGN;
		else if ( c == L'^' && d == L'=' )
			mark = symbol::CARET_ASSIGN;
		else if ( c == L'<' && d == L'<' )
			mark = symbol::SHIFT_LEFT;
		else if ( c == L'>' && d == L'>' )
			mark = symbol::SHIFT_RIGHT;
		else if ( c == L'<' && d == L'=' )
			mark = symbol::LESS_EQUAL;
		else if ( c == L'>' && d == L'=' )
			mark = symbol::GREATER_EQUAL;
		else if ( c == L'=' && d == L'=' )
			mark = symbol::EQUAL;
		else if ( c == L'!' && d == L'=' )
			mark = symbol::NOT_EQUAL;
		else if ( c == L'&' && d == L'&' )
			mark = symbol::AND_AND;
		else if ( c == L'|' && d == L'|' )
			mark = symbol::OR_OR;
		else {

			width = 1;

			switch ( c ) {

				case L'(': mark = symbol::LPAREN; break;
				case L')': mark = symbol::RPAREN; break;
				case L'{': mark = symbol::LBRACE; break;
				case L'}': mark = symbol::RBRACE; break;
				case L'[': mark = symbol::LBRACKET; break;
				case L']': mark = symbol::RBRACKET; break;
				case L',': mark = symbol::COMMA; break;
				case L';': mark = symbol::SEMICOLON; break;
				case L':': mark = symbol::COLON; break;
				case L'.': mark = symbol::DOT; break;
				case L'?': mark = symbol::QUESTION; break;
				case L'=': mark = symbol::ASSIGN; break;
				case L'+': mark = symbol::PLUS; break;
				case L'-': mark = symbol::MINUS; break;
				case L'*': mark = symbol::STAR; break;
				case L'/': mark = symbol::SLASH; break;
				case L'%': mark = symbol::PERCENT; break;
				case L'&': mark = symbol::AMP; break;
				case L'|': mark = symbol::PIPE; break;
				case L'^': mark = symbol::CARET; break;
				case L'~': mark = symbol::TILDE; break;
				case L'!': mark = symbol::BANG; break;
				case L'<': mark = symbol::LESS; break;
				case L'>': mark = symbol::GREATER; break;
				default: break;

			}

		}

	}

	if ( mark == symbol::END ) {

		base::writer message;

		message.add ( L"Unexpected character '" ).add ( c ).add ( L"'." );

		return lex_error ( cursor, message.text ( ) );

	}

	cursor.at += width;
	out.type = mark;

	return true;

}

bool idc::engine::lex_number ( lex_cursor& cursor, token& out ) {

	const wchar_t* source = cursor.source;
	int32_t start = cursor.at;
	bool real = false;
	uint64_t number = 0;

	if ( source [ cursor.at ] == L'0' && ( source [ cursor.at + 1 ] == L'x' || source [ cursor.at + 1 ] == L'X' ) ) {

		cursor.at += 2;

		if ( base::hex_value ( source [ cursor.at ] ) < 0 )
			return lex_error ( cursor, L"A hex number needs digits after 0x." );

		while ( base::hex_value ( source [ cursor.at ] ) >= 0 )
			number = ( number << 4 ) | static_cast < uint64_t > ( base::hex_value ( source [ cursor.at++ ] ) );

	} else if ( source [ cursor.at ] == L'0' && ( source [ cursor.at + 1 ] == L'b' || source [ cursor.at + 1 ] == L'B' ) && ( source [ cursor.at + 2 ] == L'0' || source [ cursor.at + 2 ] == L'1' ) ) {

		cursor.at += 2;

		while ( source [ cursor.at ] == L'0' || source [ cursor.at ] == L'1' )
			number = ( number << 1 ) | static_cast < uint64_t > ( source [ cursor.at++ ] - L'0' );

	} else {

		while ( source [ cursor.at ] >= L'0' && source [ cursor.at ] <= L'9' )
			cursor.at++;

		if ( source [ cursor.at ] == L'.' && !( source [ cursor.at + 1 ] == L'.' ) ) {

			real = true;
			cursor.at++;

			while ( source [ cursor.at ] >= L'0' && source [ cursor.at ] <= L'9' )
				cursor.at++;

		}

		if ( ( source [ cursor.at ] == L'e' || source [ cursor.at ] == L'E' ) && ( ( source [ cursor.at + 1 ] >= L'0' && source [ cursor.at + 1 ] <= L'9' ) || ( ( source [ cursor.at + 1 ] == L'-' || source [ cursor.at + 1 ] == L'+' ) && source [ cursor.at + 2 ] >= L'0' && source [ cursor.at + 2 ] <= L'9' ) ) ) {

			real = true;
			cursor.at += 2;

			while ( source [ cursor.at ] >= L'0' && source [ cursor.at ] <= L'9' )
				cursor.at++;

		}

		if ( real ) {

			out.type = symbol::REAL;

			if ( name_char ( source [ cursor.at ] ) )
				return lex_error ( cursor, L"Bad number." );

			if ( !base::extended_parse ( source + start, cursor.at - start, out.real ) )
				return lex_error ( cursor, L"Floating point constant conversion error" );

			return true;

		}

		bool octal = source [ start ] == L'0' && cursor.at - start > 1;

		for ( int32_t i = start; i < cursor.at; i++ ) {

			int32_t digit = source [ i ] - L'0';

			if ( octal && digit > 7 )
				return lex_error ( cursor, L"Bad octal number." );

			number = number * ( octal ? 8 : 10 ) + static_cast < uint64_t > ( digit );

		}

	}

	for ( ;; ) {

		wchar_t c = source [ cursor.at ];

		if ( c == L'u' || c == L'U' || c == L'l' || c == L'L' ) {

			cursor.at++;

			continue;

		}

		if ( ( c == L'i' || c == L'I' ) && source [ cursor.at + 1 ] == L'6' && source [ cursor.at + 2 ] == L'4' ) {

			cursor.at += 3;

			continue;

		}

		break;

	}

	if ( name_char ( source [ cursor.at ] ) )
		return lex_error ( cursor, L"Bad number." );

	out.type = symbol::NUMBER;
	out.number = static_cast < int64_t > ( number );

	return true;

}

bool idc::engine::lex_escape ( lex_cursor& cursor, uint32_t& out ) {

	const wchar_t* source = cursor.source;
	wchar_t c = source [ cursor.at ];

	if ( !c || c == L'\n' )
		return lex_error ( cursor, L"This string is never closed." );

	cursor.at++;

	switch ( c ) {

		case L'n': out = L'\n'; return true;
		case L't': out = L'\t'; return true;
		case L'r': out = L'\r'; return true;
		case L'a': out = 7; return true;
		case L'b': out = 8; return true;
		case L'f': out = 12; return true;
		case L'v': out = 11; return true;
		default: break;

	}

	if ( c == L'x' || c == L'X' ) {

		uint32_t number = 0;
		int32_t digits = 0;

		while ( digits < 2 && base::hex_value ( source [ cursor.at ] ) >= 0 ) {

			number = number * 16 + static_cast < uint32_t > ( base::hex_value ( source [ cursor.at++ ] ) );
			digits++;

		}

		out = number;

		return true;

	}

	if ( c >= L'0' && c <= L'7' ) {

		uint32_t number = static_cast < uint32_t > ( c - L'0' );
		int32_t digits = 1;

		while ( digits < 3 && source [ cursor.at ] >= L'0' && source [ cursor.at ] <= L'7' ) {

			number = number * 8 + static_cast < uint32_t > ( source [ cursor.at++ ] - L'0' );
			digits++;

		}

		out = number;

		return true;

	}

	out = c;

	return true;

}

bool idc::engine::lex_quoted ( lex_cursor& cursor, token& out, wchar_t quote ) {

	const wchar_t* source = cursor.source;
	lex_cursor opened = cursor;
	base::list < wchar_t > text;

	cursor.at++;

	for ( ;; ) {

		wchar_t c = source [ cursor.at ];

		if ( !c || c == L'\n' )
			return lex_error ( opened, quote == L'"' ? L"This string is never closed." : L"This character constant is never closed." );

		if ( c == quote ) {

			cursor.at++;

			break;

		}

		if ( c == L'\\' ) {

			uint32_t code = 0;

			cursor.at++;

			if ( !lex_escape ( cursor, code ) )
				return false;

			text.push ( static_cast < wchar_t > ( code ) );

			continue;

		}

		text.push ( c );
		cursor.at++;

	}

	if ( quote == L'"' ) {

		out.type = symbol::STRING;
		out.text = store_text ( text.data ( ), text.count ( ) );

		return true;

	}

	if ( text.empty ( ) || text.count ( ) > 8 )
		return lex_error ( opened, L"A character constant holds one to eight characters." );

	uint64_t number = 0;

	for ( wchar_t c : text )
		number = ( number << 8 ) | ( static_cast < uint64_t > ( c ) & 0xFF );

	out.type = symbol::NUMBER;
	out.number = static_cast < int64_t > ( number );

	return true;

}

bool idc::engine::line_tokens ( lex_cursor& cursor, base::list < token >& out ) {

	for ( ;; ) {

		token item;

		if ( !next_raw ( cursor, item ) )
			return false;

		if ( item.type == symbol::END )
			return true;

		out.push ( item );

	}

}

int32_t idc::engine::find_macro ( int32_t name ) const {

	for ( int32_t i = macros.count ( ) - 1; i >= 0; i-- ) {

		if ( macros [ static_cast < size_t > ( i ) ].name == name )
			return i;

	}

	return -1;

}

bool idc::engine::directive ( lex_cursor& cursor, int32_t nesting ) {

	const wchar_t* source = cursor.source;

	while ( space_char ( source [ cursor.at ] ) )
		cursor.at++;

	int32_t start = cursor.at;

	while ( name_char ( source [ cursor.at ] ) )
		cursor.at++;

	int32_t length = cursor.at - start;
	const wchar_t* word = source + start;

	auto named = [ & ] ( const wchar_t* wanted ) {

		int32_t k = 0;

		while ( k < length && wanted [ k ] == word [ k ] )
			k++;

		return k == length && !wanted [ k ];

	};

	cursor.line_begin = false;

	if ( named ( L"ifdef" ) || named ( L"ifndef" ) || named ( L"if" ) ) {

		if ( !active ( ) ) {

			conditions.push ( 4 );
			skip_line ( cursor );

			return true;

		}

		base::list < token > line;

		if ( !line_tokens ( cursor, line ) )
			return false;

		bool truth = false;

		if ( named ( L"if" ) ) {

			if ( !condition_value ( line, truth ) )
				return lex_error ( cursor, L"#if needs a constant expression." );

		} else {

			if ( line.empty ( ) || line [ 0 ].type != symbol::NAME )
				return lex_error ( cursor, L"#ifdef needs a name." );

			truth = find_macro ( line [ 0 ].text ) >= 0;

			if ( named ( L"ifndef" ) )
				truth = !truth;

		}

		conditions.push ( truth ? 3 : 0 );

		return true;

	}

	if ( named ( L"elif" ) || named ( L"else" ) || named ( L"endif" ) ) {

		if ( conditions.empty ( ) )
			return lex_error ( cursor, base::writer ( ).add ( L"#" ).add ( named ( L"endif" ) ? L"endif" : ( named ( L"else" ) ? L"else" : L"elif" ) ).add ( L" without #if." ).text ( ) );

		if ( named ( L"endif" ) ) {

			conditions.pop ( );
			skip_line ( cursor );

			return true;

		}

		uint8_t& top = conditions.back ( );

		if ( top & 4 ) {

			skip_line ( cursor );

			return true;

		}

		if ( top & 2 ) {

			top = 2;
			skip_line ( cursor );

			return true;

		}

		if ( named ( L"else" ) ) {

			top = 3;
			skip_line ( cursor );

			return true;

		}

		base::list < token > line;
		bool truth = false;

		if ( !line_tokens ( cursor, line ) )
			return false;

		if ( !condition_value ( line, truth ) )
			return lex_error ( cursor, L"#elif needs a constant expression." );

		top = truth ? 3 : 0;

		return true;

	}

	if ( !active ( ) ) {

		skip_line ( cursor );

		return true;

	}

	if ( named ( L"define" ) ) {

		while ( space_char ( source [ cursor.at ] ) )
			cursor.at++;

		token name;

		if ( !next_raw ( cursor, name ) )
			return false;

		if ( name.type != symbol::NAME )
			return lex_error ( cursor, L"#define needs a name." );

		macro_def made;

		made.name = name.text;

		if ( source [ cursor.at ] == L'(' ) {

			made.function_like = true;
			cursor.at++;

			for ( ;; ) {

				token param;

				if ( !next_raw ( cursor, param ) )
					return false;

				if ( param.type == symbol::RPAREN )
					break;

				if ( param.type == symbol::COMMA )
					continue;

				if ( param.type != symbol::NAME )
					return lex_error ( cursor, L"Macro parameters must be names." );

				made.params.push ( param.text );

			}

		}

		if ( !line_tokens ( cursor, made.body ) )
			return false;

		int32_t old = find_macro ( made.name );

		if ( old >= 0 )
			macros [ static_cast < size_t > ( old ) ] = made;
		else
			macros.push ( made );

		return true;

	}

	if ( named ( L"undef" ) ) {

		base::list < token > line;

		if ( !line_tokens ( cursor, line ) )
			return false;

		if ( !line.empty ( ) && line [ 0 ].type == symbol::NAME ) {

			int32_t old = find_macro ( line [ 0 ].text );

			if ( old >= 0 )
				macros [ static_cast < size_t > ( old ) ].name = -1;

		}

		return true;

	}

	if ( named ( L"include" ) ) {

		while ( space_char ( source [ cursor.at ] ) )
			cursor.at++;

		wchar_t close = source [ cursor.at ] == L'<' ? L'>' : ( source [ cursor.at ] == L'"' ? L'"' : 0 );

		if ( !close )
			return lex_error ( cursor, L"#include needs a file name in quotes or angle brackets." );

		cursor.at++;

		base::list < wchar_t > path;

		while ( source [ cursor.at ] && source [ cursor.at ] != close && source [ cursor.at ] != L'\n' )
			path.push ( source [ cursor.at++ ] );

		if ( source [ cursor.at ] != close )
			return lex_error ( cursor, L"The #include file name isn't closed." );

		cursor.at++;
		path.push ( 0 );

		const wchar_t* shown = path.data ( );

		for ( const wchar_t* c = path.data ( ); *c; c++ ) {

			if ( *c == L'\\' || *c == L'/' )
				shown = c + 1;

		}

		skip_line ( cursor );

		if ( base::compare_folded ( shown, L"idc.idc" ) == 0 || base::compare_folded ( shown, L"ida.idc" ) == 0 )
			return true;

		if ( nesting >= 16 )
			return lex_error ( cursor, L"#include goes too deep." );

		base::list < wchar_t > included_source;
		base::writer resolved;

		if ( !current->read_file ( path.data ( ), files [ static_cast < size_t > ( cursor.file ) ].data ( ), included_source, resolved ) ) {

			base::writer message;

			message.add ( L"Can't open the include file '" ).add ( path.data ( ) ).add ( L"'." );

			return lex_error ( cursor, message.text ( ) );

		}

		int32_t key = intern ( resolved.text ( ), resolved.size ( ) );

		for ( int32_t seen : included ) {

			if ( seen == key )
				return true;

		}

		included.push ( key );
		included_source.push ( 0 );

		base::list < wchar_t >& label = files.emplace ( );

		append ( label, resolved.text ( ) );
		label.push ( 0 );

		return lex ( included_source.data ( ), files.count ( ) - 1, nesting + 1 );

	}

	if ( named ( L"error" ) ) {

		base::list < wchar_t > message;

		while ( space_char ( source [ cursor.at ] ) )
			cursor.at++;

		append ( message, L"#error " );

		while ( source [ cursor.at ] && source [ cursor.at ] != L'\n' && source [ cursor.at ] != L'\r' )
			message.push ( source [ cursor.at++ ] );

		message.push ( 0 );

		return lex_error ( cursor, message.data ( ) );

	}

	if ( named ( L"pragma" ) || named ( L"line" ) || named ( L"warning" ) || !length ) {

		skip_line ( cursor );

		return true;

	}

	base::writer message;

	message.add ( L"Unknown directive #" );

	for ( int32_t i = 0; i < length && i < 60; i++ )
		message.add ( word [ i ] );

	message.add ( L"." );

	return lex_error ( cursor, message.text ( ) );

}

bool idc::engine::macro_arguments ( lex_cursor* cursor, const base::list < token >* input, int32_t& at, base::list < base::list < token > >& out ) {

	int32_t level = 0;

	out.clear ( );

	auto next = [ & ] ( token& item ) {

		if ( input ) {

			if ( at >= input->count ( ) ) {

				item = token ( );

				return true;

			}

			item = ( *input ) [ static_cast < size_t > ( at++ ) ];

			return true;

		}

		for ( ;; ) {

			if ( !next_raw ( *cursor, item ) )
				return false;

			if ( item.type != symbol::END || !cursor->source [ cursor->at ] )
				return true;

		}

	};

	token item;

	if ( !next ( item ) )
		return false;

	if ( item.type != symbol::LPAREN )
		return false;

	out.emplace ( );

	for ( ;; ) {

		if ( !next ( item ) )
			return false;

		if ( item.type == symbol::END ) {

			if ( cursor )
				return lex_error ( *cursor, L"This macro call is never closed." );

			return false;

		}

		if ( item.type == symbol::LPAREN || item.type == symbol::LBRACKET || item.type == symbol::LBRACE )
			level++;

		if ( item.type == symbol::RPAREN || item.type == symbol::RBRACKET || item.type == symbol::RBRACE ) {

			if ( level == 0 && item.type == symbol::RPAREN )
				break;

			level--;

		}

		if ( level == 0 && item.type == symbol::COMMA ) {

			out.emplace ( );

			continue;

		}

		out.back ( ).push ( item );

	}

	if ( out.count ( ) == 1 && out [ 0 ].empty ( ) )
		out.clear ( );

	return true;

}

bool idc::engine::emit ( lex_cursor& cursor, const token& item ) {

	int32_t found = item.type == symbol::NAME ? find_macro ( item.text ) : -1;

	if ( found < 0 ) {

		tokens.push ( item );

		return true;

	}

	base::list < token > single;
	base::list < int32_t > busy;

	if ( macros [ static_cast < size_t > ( found ) ].function_like ) {

		lex_cursor probe = cursor;
		token ahead;

		for ( ;; ) {

			if ( !next_raw ( probe, ahead ) )
				return false;

			if ( ahead.type != symbol::END || !probe.source [ probe.at ] )
				break;

		}

		if ( ahead.type != symbol::LPAREN ) {

			tokens.push ( item );

			return true;

		}

		base::list < base::list < token > > args;
		int32_t unused = 0;

		if ( !macro_arguments ( &cursor, nullptr, unused, args ) )
			return error.set ? false : lex_error ( cursor, L"Bad macro call." );

		const macro_def& macro = macros [ static_cast < size_t > ( found ) ];

		if ( args.count ( ) != macro.params.count ( ) ) {

			base::writer message;

			message.add ( L"The macro '" ).add ( name_of ( macro.name ) ).add ( L"' takes " ).number ( macro.params.count ( ) ).add ( L" arguments." );

			return lex_error ( cursor, message.text ( ) );

		}

		for ( const token& part : macro.body ) {

			int32_t param = -1;

			for ( int32_t p = 0; part.type == symbol::NAME && p < macro.params.count ( ); p++ ) {

				if ( macro.params [ static_cast < size_t > ( p ) ] == part.text )
					param = p;

			}

			if ( param >= 0 ) {

				for ( token copy : args [ static_cast < size_t > ( param ) ] ) {

					copy.line = item.line;
					copy.column = item.column;
					copy.file = item.file;
					single.push ( copy );

				}

				continue;

			}

			token copy = part;

			copy.line = item.line;
			copy.column = item.column;
			copy.file = item.file;
			single.push ( copy );

		}

	} else {

		for ( token copy : macros [ static_cast < size_t > ( found ) ].body ) {

			copy.line = item.line;
			copy.column = item.column;
			copy.file = item.file;
			single.push ( copy );

		}

	}

	busy.push ( found );

	base::list < token > expanded;

	if ( !expand ( single, expanded, busy, 1 ) )
		return error.set ? false : lex_error ( cursor, L"Bad macro expansion." );

	for ( const token& part : expanded )
		tokens.push ( part );

	return true;

}

bool idc::engine::expand ( const base::list < token >& input, base::list < token >& out, base::list < int32_t >& busy, int32_t nesting ) {

	if ( nesting > 64 )
		return false;

	for ( int32_t i = 0; i < input.count ( ); ) {

		const token& item = input [ static_cast < size_t > ( i ) ];
		int32_t found = item.type == symbol::NAME ? find_macro ( item.text ) : -1;
		bool blocked = false;

		for ( int32_t held : busy )
			blocked = blocked || held == found;

		if ( found < 0 || blocked ) {

			out.push ( item );
			i++;

			continue;

		}

		const macro_def& macro = macros [ static_cast < size_t > ( found ) ];
		base::list < token > single;

		i++;

		if ( macro.function_like ) {

			if ( i >= input.count ( ) || input [ static_cast < size_t > ( i ) ].type != symbol::LPAREN ) {

				out.push ( item );

				continue;

			}

			base::list < base::list < token > > args;

			if ( !macro_arguments ( nullptr, &input, i, args ) || args.count ( ) != macro.params.count ( ) )
				return false;

			for ( const token& part : macro.body ) {

				int32_t param = -1;

				for ( int32_t p = 0; part.type == symbol::NAME && p < macro.params.count ( ); p++ ) {

					if ( macro.params [ static_cast < size_t > ( p ) ] == part.text )
						param = p;

				}

				if ( param >= 0 ) {

					for ( token copy : args [ static_cast < size_t > ( param ) ] ) {

						copy.line = item.line;
						copy.column = item.column;
						single.push ( copy );

					}

					continue;

				}

				token copy = part;

				copy.line = item.line;
				copy.column = item.column;
				copy.file = item.file;
				single.push ( copy );

			}

		} else {

			for ( token copy : macro.body ) {

				copy.line = item.line;
				copy.column = item.column;
				copy.file = item.file;
				single.push ( copy );

			}

		}

		busy.push ( found );

		bool ok = expand ( single, out, busy, nesting + 1 );

		busy.pop ( );

		if ( !ok )
			return false;

	}

	return true;

}

bool idc::engine::condition_value ( const base::list < token >& line, bool& out ) {

	base::list < token > plain;

	for ( int32_t i = 0; i < line.count ( ); i++ ) {

		const token& item = line [ static_cast < size_t > ( i ) ];

		if ( item.type == symbol::NAME && same_name ( item.text, L"defined" ) ) {

			int32_t at = i + 1;
			bool wrapped = at < line.count ( ) && line [ static_cast < size_t > ( at ) ].type == symbol::LPAREN;

			if ( wrapped )
				at++;

			if ( at >= line.count ( ) || line [ static_cast < size_t > ( at ) ].type != symbol::NAME )
				return false;

			token made;

			made.type = symbol::NUMBER;
			made.number = find_macro ( line [ static_cast < size_t > ( at ) ].text ) >= 0 ? 1 : 0;
			plain.push ( made );
			i = at;

			if ( wrapped ) {

				if ( i + 1 >= line.count ( ) || line [ static_cast < size_t > ( i + 1 ) ].type != symbol::RPAREN )
					return false;

				i++;

			}

			continue;

		}

		plain.push ( item );

	}

	base::list < token > expanded;
	base::list < int32_t > busy;

	if ( !expand ( plain, expanded, busy, 1 ) )
		return false;

	int32_t at = 0;

	out = condition_expression ( expanded, at, 0 ) != 0;

	return at == expanded.count ( );

}

int64_t idc::engine::condition_expression ( const base::list < token >& line, int32_t& at, int32_t level ) {

	auto kind_at = [ & ] ( int32_t index ) {

		return index < line.count ( ) ? line [ static_cast < size_t > ( index ) ].type : symbol::END;

	};

	if ( level >= 10 ) {

		symbol mark = kind_at ( at );

		if ( mark == symbol::BANG || mark == symbol::MINUS || mark == symbol::TILDE || mark == symbol::PLUS ) {

			at++;

			int64_t inner = condition_expression ( line, at, 10 );

			return mark == symbol::BANG ? !inner : ( mark == symbol::MINUS ? -inner : ( mark == symbol::TILDE ? ~inner : inner ) );

		}

		if ( mark == symbol::LPAREN ) {

			at++;

			int64_t inner = condition_expression ( line, at, 0 );

			if ( kind_at ( at ) == symbol::RPAREN )
				at++;
			else
				at = line.count ( ) + 1;

			return inner;

		}

		if ( mark == symbol::NUMBER )
			return line [ static_cast < size_t > ( at++ ) ].number;

		if ( mark == symbol::NAME || mark == symbol::STRING ) {

			at++;

			return 0;

		}

		at = line.count ( ) + 1;

		return 0;

	}

	int64_t left = condition_expression ( line, at, level + 1 );

	for ( ;; ) {

		symbol mark = kind_at ( at );
		bool fits = false;

		switch ( level ) {

			case 0: fits = mark == symbol::OR_OR; break;
			case 1: fits = mark == symbol::AND_AND; break;
			case 2: fits = mark == symbol::PIPE; break;
			case 3: fits = mark == symbol::CARET; break;
			case 4: fits = mark == symbol::AMP; break;
			case 5: fits = mark == symbol::EQUAL || mark == symbol::NOT_EQUAL; break;
			case 6: fits = mark == symbol::LESS || mark == symbol::GREATER || mark == symbol::LESS_EQUAL || mark == symbol::GREATER_EQUAL; break;
			case 7: fits = mark == symbol::SHIFT_LEFT || mark == symbol::SHIFT_RIGHT; break;
			case 8: fits = mark == symbol::PLUS || mark == symbol::MINUS; break;
			case 9: fits = mark == symbol::STAR || mark == symbol::SLASH || mark == symbol::PERCENT; break;
			default: break;

		}

		if ( !fits )
			return left;

		at++;

		int64_t right = condition_expression ( line, at, level + 1 );

		switch ( mark ) {

			case symbol::OR_OR: left = left || right; break;
			case symbol::AND_AND: left = left && right; break;
			case symbol::PIPE: left |= right; break;
			case symbol::CARET: left ^= right; break;
			case symbol::AMP: left &= right; break;
			case symbol::EQUAL: left = left == right; break;
			case symbol::NOT_EQUAL: left = left != right; break;
			case symbol::LESS: left = left < right; break;
			case symbol::GREATER: left = left > right; break;
			case symbol::LESS_EQUAL: left = left <= right; break;
			case symbol::GREATER_EQUAL: left = left >= right; break;
			case symbol::SHIFT_LEFT: left = static_cast < int64_t > ( static_cast < uint64_t > ( left ) << ( right & 63 ) ); break;
			case symbol::SHIFT_RIGHT: left >>= ( right & 63 ); break;
			case symbol::PLUS: left += right; break;
			case symbol::MINUS: left -= right; break;
			case symbol::STAR: left *= right; break;
			case symbol::SLASH: left = right ? left / right : 0; break;
			case symbol::PERCENT: left = right ? left % right : 0; break;
			default: break;

		}

	}

}
