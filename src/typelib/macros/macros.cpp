#include "typelib/macros/macros.h"
#include "typelib/numbers/numbers.h"
#include "typelib/paths/paths.h"
#include "base/utility/utility.h"

bool typelib::is_punct ( const token& item, mark value ) {

	return item.kind == token_kind::PUNCT && item.punct == value;

}

void typelib::append_spelling ( const pool& names, const token& item, base::list < char >& out ) {

	for ( const char* at = names.text ( item.text ); *at; at++ )
		out.push ( *at );

}

int32_t typelib::preprocessor::find_macro ( uint32_t id ) const {

	if ( static_cast < int32_t > ( id ) >= macro_of.count ( ) )
		return -1;

	int32_t m = macro_of [ id ];

	if ( m < 0 || !macros [ static_cast < size_t > ( m ) ].defined )
		return -1;

	return m;

}

int32_t typelib::preprocessor::make_macro ( uint32_t id ) {

	if ( static_cast < int32_t > ( id ) < macro_of.count ( ) && macro_of [ id ] >= 0 )
		return macro_of [ id ];

	while ( macro_of.count ( ) <= static_cast < int32_t > ( id ) )
		macro_of.push ( -1 );

	int32_t m = macros.count ( );

	macros.emplace ( ).name = id;
	macro_of [ id ] = m;

	return m;

}

void typelib::preprocessor::push_expansion ( base::list < token >& tokens, int32_t macro, bool fence ) {

	expansion_frame* frame = nullptr;

	if ( spare.empty ( ) )
		frame = new expansion_frame ( );
	else {

		frame = spare.back ( );
		spare.pop ( );

	}

	frame->tokens = base::move ( tokens );
	frame->at = 0;
	frame->macro = macro;
	frame->fence = fence;

	if ( macro >= 0 )
		macros [ static_cast < size_t > ( macro ) ].disabled++;

	budget -= frame->tokens.count ( );
	expansions.push ( frame );

}

void typelib::preprocessor::pop_expansion ( ) {

	expansion_frame* frame = expansions.back ( );

	expansions.pop ( );

	if ( frame->macro >= 0 )
		macros [ static_cast < size_t > ( frame->macro ) ].disabled--;

	frame->tokens.clear ( );
	spare.push ( frame );

}

bool typelib::preprocessor::builtin_token ( builtin_macro kind, token& out ) {

	base::list < char > text;

	auto put = [ & ] ( const char* value ) {

		for ( ; *value; value++ )
			text.push ( *value );

	};

	auto number = [ & ] ( int64_t value ) {

		char digits [ 24 ];
		int32_t count = 0;
		uint64_t left = static_cast < uint64_t > ( value < 0 ? 0 : value );

		do {

			digits [ count++ ] = static_cast < char > ( '0' + left % 10 );
			left /= 10;

		} while ( left && count < 24 );

		while ( count )
			text.push ( digits [ --count ] );

	};

	out.flags &= static_cast < uint8_t > ( AFTER_SPACE );

	switch ( kind ) {

		case builtin_macro::FILE_NAME: {

			base::list < char > path;

			narrow ( frames.empty ( ) ? L"" : files [ static_cast < size_t > ( frames.back ( ).file ) ].path.get ( ), path );
			text.push ( '"' );

			for ( int32_t i = 0; i + 1 < path.count ( ); i++ ) {

				if ( path [ static_cast < size_t > ( i ) ] == '\\' || path [ static_cast < size_t > ( i ) ] == '"' )
					text.push ( '\\' );

				text.push ( path [ static_cast < size_t > ( i ) ] );

			}

			text.push ( '"' );
			out.kind = token_kind::STRING;
			break;

		}

		case builtin_macro::LINE_NUMBER:

			number ( out.line );
			out.kind = token_kind::NUMBER;
			break;

		case builtin_macro::COUNTER:

			number ( counter++ );
			out.kind = token_kind::NUMBER;
			break;

		case builtin_macro::DATE:

			put ( "\"Nov 29 2026\"" );
			out.kind = token_kind::STRING;
			break;

		default:

			put ( "\"12:00:00\"" );
			out.kind = token_kind::STRING;
			break;

	}

	out.text = names.intern ( text.data ( ), text.count ( ) );

	return true;

}

bool typelib::preprocessor::next_expanded ( token& out ) {

	while ( true ) {

		if ( !next_raw ( out ) )
			return false;

		if ( out.kind != token_kind::NAME || ( out.flags & NO_EXPAND ) )
			return true;

		int32_t m = find_macro ( out.text );

		if ( m < 0 ) {

			if ( out.text == id_pragma_operator && pragma_operator ( out, false ) )
				continue;

			if ( out.text == id_ms_pragma && target_details ( target ).msvc && pragma_operator ( out, true ) )
				continue;

			return true;

		}

		if ( macros [ static_cast < size_t > ( m ) ].disabled ) {

			out.flags |= NO_EXPAND;

			return true;

		}

		if ( budget < 0 || expansions.count ( ) > expansion_limit ) {

			if ( !budget_spent ) {

				budget_spent = true;
				complain ( out, "macro expansion limit reached; further macros are left unexpanded" );

			}

			return true;

		}

		if ( macros [ static_cast < size_t > ( m ) ].builtin != builtin_macro::NONE )
			return builtin_token ( macros [ static_cast < size_t > ( m ) ].builtin, out );

		token site = out;
		base::list < base::list < token > > args;

		if ( macros [ static_cast < size_t > ( m ) ].function ) {

			token look;

			if ( !peek_raw ( look ) || !is_punct ( look, mark::OPEN_PAREN ) )
				return true;

			if ( !collect_arguments ( m, args, site ) )
				continue;

		}

		base::list < token > body;

		substitute ( m, args, body, site );
		expansions_done++;
		push_expansion ( body, m, false );

	}

}

bool typelib::preprocessor::pragma_operator ( const token& site, bool microsoft ) {

	token look;

	if ( !peek_raw ( look ) || !is_punct ( look, mark::OPEN_PAREN ) )
		return false;

	token item;

	next_raw ( item );

	base::list < token > inner;
	int32_t depth = 0;
	bool saved = stop_at_file_end;

	stop_at_file_end = true;

	while ( next_raw ( item ) ) {

		if ( is_punct ( item, mark::OPEN_PAREN ) )
			depth++;
		else if ( is_punct ( item, mark::CLOSE_PAREN ) ) {

			if ( depth == 0 )
				break;

			depth--;

		}

		inner.push ( item );

	}

	stop_at_file_end = saved;

	if ( microsoft ) {

		do_pragma ( inner, 0, site );

		return true;

	}

	if ( inner.empty ( ) || inner [ 0 ].kind != token_kind::STRING )
		return true;

	base::list < char > text;

	decode_string ( names.text ( inner [ 0 ].text ), names.length ( inner [ 0 ].text ), text );
	text.push ( '\n' );

	lexer scan;
	base::list < token > line;

	scan.start ( text.data ( ), text.count ( ), nullptr, 0, site.file, &names, mark_ids );

	while ( true ) {

		token part;

		scan.next ( part );

		if ( part.kind == token_kind::END )
			break;

		part.line = site.line;
		line.push ( part );

	}

	do_pragma ( line, 0, site );

	return true;

}

bool typelib::preprocessor::collect_arguments ( int32_t macro, base::list < base::list < token > >& args, const token& site ) {

	token item;

	next_raw ( item );

	bool saved = stop_at_file_end;
	int32_t depth = 0;
	int32_t params = macros [ static_cast < size_t > ( macro ) ].params.count ( );
	bool variadic = macros [ static_cast < size_t > ( macro ) ].variadic;
	bool closed = false;

	stop_at_file_end = true;
	args.clear ( );
	args.emplace ( );

	while ( next_raw ( item ) ) {

		if ( item.kind == token_kind::PACK )
			continue;

		if ( item.kind == token_kind::PUNCT ) {

			if ( item.punct == mark::OPEN_PAREN )
				depth++;
			else if ( item.punct == mark::CLOSE_PAREN ) {

				if ( depth == 0 ) {

					closed = true;

					break;

				}

				depth--;

			} else if ( item.punct == mark::COMMA && depth == 0 && !( variadic && args.count ( ) >= params ) ) {

				args.emplace ( );

				continue;

			}

		}

		args.back ( ).push ( item );

	}

	stop_at_file_end = saved;

	const char* name = names.text ( macros [ static_cast < size_t > ( macro ) ].name );

	if ( !closed ) {

		complain ( site, "unterminated call to macro ", name );

		return false;

	}

	if ( params == 0 ) {

		if ( args.count ( ) > 1 || !args [ 0 ].empty ( ) )
			complain ( site, "macro ", name, " takes no arguments" );

		args.clear ( );

		return true;

	}

	if ( args.count ( ) < params && !( variadic && args.count ( ) == params - 1 ) && !( params == 1 && args.count ( ) == 0 ) )
		complain ( site, "too few arguments to macro ", name );

	while ( args.count ( ) < params )
		args.emplace ( );

	if ( args.count ( ) > params ) {

		complain ( site, "too many arguments to macro ", name );
		args.resize ( static_cast < size_t > ( params ) );

	}

	return true;

}

const base::list < typelib::token >& typelib::preprocessor::expanded_argument ( int32_t index, base::list < base::list < token > >& args, base::list < base::list < token > >& expanded, base::list < uint8_t >& done ) {

	if ( !done [ static_cast < size_t > ( index ) ] ) {

		done [ static_cast < size_t > ( index ) ] = 1;

		if ( argument_depth >= argument_depth_limit )
			expanded [ static_cast < size_t > ( index ) ] = args [ static_cast < size_t > ( index ) ];
		else {

			argument_depth++;
			expand_list ( args [ static_cast < size_t > ( index ) ], 0, args [ static_cast < size_t > ( index ) ].count ( ), expanded [ static_cast < size_t > ( index ) ] );
			argument_depth--;

		}

	}

	return expanded [ static_cast < size_t > ( index ) ];

}

void typelib::preprocessor::substitute ( int32_t macro, base::list < base::list < token > >& args, base::list < token >& out, const token& site ) {

	base::list < base::list < token > > expanded;
	base::list < uint8_t > done;

	expanded.resize ( args.size ( ) );
	done.fill ( args.size ( ), 0 );
	substitute_range ( macro, 0, macros [ static_cast < size_t > ( macro ) ].body.count ( ), args, expanded, done, out );

	int32_t kept = 0;

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		token item = out [ static_cast < size_t > ( i ) ];

		if ( item.kind == token_kind::PLACEMARKER )
			continue;

		item.file = site.file;
		item.line = site.line;
		item.flags &= static_cast < uint8_t > ( ~AT_LINE_START );
		out [ static_cast < size_t > ( kept++ ) ] = item;

	}

	out.resize ( static_cast < size_t > ( kept ) );

	if ( !out.empty ( ) )
		out [ 0 ].flags = static_cast < uint8_t > ( ( out [ 0 ].flags & ~AFTER_SPACE ) | ( site.flags & AFTER_SPACE ) );

}

void typelib::preprocessor::substitute_range ( int32_t macro, int32_t from, int32_t to, base::list < base::list < token > >& args, base::list < base::list < token > >& expanded, base::list < uint8_t >& done, base::list < token >& out ) {

	bool function = macros [ static_cast < size_t > ( macro ) ].function;
	bool variadic = macros [ static_cast < size_t > ( macro ) ].variadic;
	int32_t params = macros [ static_cast < size_t > ( macro ) ].params.count ( );

	for ( int32_t i = from; i < to; i++ ) {

		const token item = macros [ static_cast < size_t > ( macro ) ].body [ static_cast < size_t > ( i ) ];
		const base::list < token >& body = macros [ static_cast < size_t > ( macro ) ].body;

		if ( function && is_punct ( item, mark::HASH ) && i + 1 < to && body [ static_cast < size_t > ( i + 1 ) ].arg && body [ static_cast < size_t > ( i + 1 ) ].arg <= args.count ( ) ) {

			token text;

			stringify ( args [ static_cast < size_t > ( body [ static_cast < size_t > ( i + 1 ) ].arg - 1 ) ], text );
			text.flags = item.flags & AFTER_SPACE;
			out.push ( text );
			i++;

			continue;

		}

		if ( variadic && item.kind == token_kind::NAME && item.text == id_va_opt && i + 1 < to && is_punct ( body [ static_cast < size_t > ( i + 1 ) ], mark::OPEN_PAREN ) ) {

			int32_t depth = 0;
			int32_t close = to;

			for ( int32_t k = i + 1; k < to; k++ ) {

				if ( is_punct ( body [ static_cast < size_t > ( k ) ], mark::OPEN_PAREN ) )
					depth++;
				else if ( is_punct ( body [ static_cast < size_t > ( k ) ], mark::CLOSE_PAREN ) && --depth == 0 ) {

					close = k;

					break;

				}

			}

			bool present = !args.empty ( ) && !args.back ( ).empty ( );

			if ( present && close > i + 2 )
				substitute_range ( macro, i + 2, close, args, expanded, done, out );
			else {

				token marker;

				marker.kind = token_kind::PLACEMARKER;
				out.push ( marker );

			}

			i = close;

			continue;

		}

		bool next_paste = i + 1 < to && is_punct ( body [ static_cast < size_t > ( i + 1 ) ], mark::HASH_HASH );

		if ( function && item.arg && item.arg <= args.count ( ) ) {

			int32_t index = item.arg - 1;
			const base::list < token >& source = next_paste ? args [ static_cast < size_t > ( index ) ] : expanded_argument ( index, args, expanded, done );

			if ( source.empty ( ) ) {

				if ( next_paste ) {

					token marker;

					marker.kind = token_kind::PLACEMARKER;
					out.push ( marker );

				}

				continue;

			}

			int32_t first = out.count ( );

			for ( const token& part : source )
				out.push ( part );

			out [ static_cast < size_t > ( first ) ].flags = static_cast < uint8_t > ( ( out [ static_cast < size_t > ( first ) ].flags & ~AFTER_SPACE ) | ( item.flags & AFTER_SPACE ) );

			continue;

		}

		if ( is_punct ( item, mark::HASH_HASH ) && i > from && i + 1 < to ) {

			const token right_token = body [ static_cast < size_t > ( i + 1 ) ];
			base::list < token > right;

			if ( function && right_token.arg && right_token.arg <= args.count ( ) )
				right = args [ static_cast < size_t > ( right_token.arg - 1 ) ];
			else
				right.push ( right_token );

			i++;

			if ( function && variadic && right_token.arg == params && !out.empty ( ) && is_punct ( out.back ( ), mark::COMMA ) ) {

				if ( right.empty ( ) )
					out.pop ( );
				else {

					for ( const token& part : right )
						out.push ( part );

				}

				continue;

			}

			if ( right.empty ( ) )
				continue;

			if ( out.empty ( ) ) {

				for ( const token& part : right )
					out.push ( part );

				continue;

			}

			token left = out.back ( );

			if ( left.kind == token_kind::PLACEMARKER ) {

				out.pop ( );

				for ( const token& part : right )
					out.push ( part );

				continue;

			}

			token joined;

			if ( paste ( left, right [ 0 ], joined ) ) {

				joined.flags = left.flags & AFTER_SPACE;
				out.back ( ) = joined;

			} else
				out.push ( right [ 0 ] );

			for ( int32_t k = 1; k < right.count ( ); k++ )
				out.push ( right [ static_cast < size_t > ( k ) ] );

			continue;

		}

		token copy = item;

		copy.arg = 0;
		out.push ( copy );

	}

}

void typelib::preprocessor::expand_list ( const base::list < token >& in, int32_t from, int32_t to, base::list < token >& out ) {

	base::list < token > copy;

	for ( int32_t i = from; i < to && i < in.count ( ); i++ )
		copy.push ( in [ static_cast < size_t > ( i ) ] );

	push_expansion ( copy, -1, true );

	int32_t mine = expansions.count ( );
	token item;

	while ( next_expanded ( item ) )
		out.push ( item );

	while ( expansions.count ( ) > mine )
		pop_expansion ( );

	if ( expansions.count ( ) == mine )
		pop_expansion ( );

}

void typelib::preprocessor::stringify ( const base::list < token >& in, token& out ) {

	base::list < char > text;

	text.push ( '"' );

	for ( int32_t i = 0; i < in.count ( ); i++ ) {

		const token& item = in [ static_cast < size_t > ( i ) ];

		if ( item.kind == token_kind::PLACEMARKER || item.kind == token_kind::PACK )
			continue;

		if ( text.count ( ) > 1 && ( item.flags & ( AFTER_SPACE | AT_LINE_START ) ) )
			text.push ( ' ' );

		bool quoted = item.kind == token_kind::STRING || item.kind == token_kind::CHARACTER;

		for ( const char* at = names.text ( item.text ); *at; at++ ) {

			if ( quoted && ( *at == '"' || *at == '\\' ) )
				text.push ( '\\' );

			text.push ( *at );

		}

	}

	text.push ( '"' );
	out = token ( );
	out.kind = token_kind::STRING;
	out.text = names.intern ( text.data ( ), text.count ( ) );

}

bool typelib::preprocessor::paste ( const token& left, const token& right, token& out ) {

	base::list < char > text;

	append_spelling ( names, left, text );
	append_spelling ( names, right, text );

	lexer scan;
	token first;
	token second;

	scan.start ( text.data ( ), text.count ( ), nullptr, 0, left.file, &names, mark_ids );
	scan.next ( first );
	scan.next ( second );

	if ( first.kind == token_kind::END || second.kind != token_kind::END || ( first.flags & AFTER_SPACE ) )
		return false;

	out = first;
	out.file = left.file;
	out.line = left.line;
	out.flags = 0;
	out.arg = 0;

	return true;

}
