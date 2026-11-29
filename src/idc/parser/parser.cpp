#include "idc/parser/parser.h"
#include "idc/convert/convert.h"
#include "base/strings/strings.h"

bool idc::assignable ( node_kind type ) {

	return type == node_kind::NAME || type == node_kind::MEMBER || type == node_kind::INDEX || type == node_kind::SLICE;

}

int32_t idc::binary_level ( symbol mark ) {

	switch ( mark ) {

		case symbol::OR_OR: return 0;
		case symbol::AND_AND: return 1;
		case symbol::PIPE: return 2;
		case symbol::CARET: return 3;
		case symbol::AMP: return 4;
		case symbol::EQUAL: case symbol::NOT_EQUAL: return 5;
		case symbol::LESS: case symbol::GREATER: case symbol::LESS_EQUAL: case symbol::GREATER_EQUAL: return 6;
		case symbol::SHIFT_LEFT: case symbol::SHIFT_RIGHT: return 7;
		case symbol::PLUS: case symbol::MINUS: return 8;
		case symbol::STAR: case symbol::SLASH: case symbol::PERCENT: return 9;
		default: return -1;

	}

}

const idc::token& idc::engine::peek ( int32_t ahead ) const {

	int32_t at = position + ahead;

	if ( at >= tokens.count ( ) )
		at = tokens.count ( ) - 1;

	return tokens [ static_cast < size_t > ( at ) ];

}

bool idc::engine::is ( symbol mark ) const {

	return peek ( ).type == mark;

}

bool idc::engine::is_word ( const wchar_t* word ) const {

	return peek ( ).type == symbol::NAME && same_name ( peek ( ).text, word );

}

bool idc::engine::accept ( symbol mark ) {

	if ( !is ( mark ) )
		return false;

	position++;

	return true;

}

bool idc::engine::accept_word ( const wchar_t* word ) {

	if ( !is_word ( word ) )
		return false;

	position++;

	return true;

}

bool idc::engine::expect ( symbol mark, const wchar_t* what ) {

	if ( accept ( mark ) )
		return true;

	base::writer message;

	message.add ( L"Expected " ).add ( what ).add ( L"." );

	return parse_error ( message.text ( ) );

}

bool idc::engine::parse_error ( const wchar_t* message ) {

	const token& at = peek ( );
	base::list < wchar_t > text;

	append ( text, message );

	if ( at.type == symbol::NAME ) {

		append ( text, L" Near '" );
		append ( text, name_of ( at.text ) );
		append ( text, L"'." );

	}

	text.push ( 0 );
	error.set = true;
	error.line = at.line;
	error.column = at.column;
	base::copy_text ( text.data ( ), error.message, 400 );

	if ( at.file >= 0 && at.file < files.count ( ) )
		base::copy_text ( files [ static_cast < size_t > ( at.file ) ].data ( ), error.file, 260 );

	return false;

}

int32_t idc::engine::make ( node_kind type ) {

	const token& at = peek ( );
	node& made = nodes.emplace ( );

	made.type = type;
	made.line = at.line;
	made.column = at.column;
	made.file = at.file;

	return nodes.count ( ) - 1;

}

void idc::engine::attach ( int32_t index, const base::list < int32_t >& children ) {

	node& target = nodes [ static_cast < size_t > ( index ) ];

	target.first = items.count ( );
	target.count = children.count ( );

	for ( int32_t child : children )
		items.push ( child );

}

bool idc::engine::keyword ( int32_t name ) const {

	const wchar_t* words [ ] = { L"auto", L"break", L"case", L"catch", L"class", L"const", L"continue", L"default", L"do", L"else", L"enum", L"extern", L"for", L"goto", L"if", L"new", L"return", L"sizeof", L"static", L"struct", L"switch", L"this", L"throw", L"try", L"typedef", L"union", L"void", L"while" };

	for ( const wchar_t* word : words ) {

		if ( same_name ( name, word ) )
			return true;

	}

	return false;

}

bool idc::engine::parse_program ( ) {

	while ( !is ( symbol::END ) ) {

		if ( accept ( symbol::SEMICOLON ) )
			continue;

		if ( accept_word ( L"static" ) ) {

			if ( !parse_function ( -1, false ) )
				return false;

			continue;

		}

		if ( accept_word ( L"extern" ) ) {

			if ( !parse_extern ( ) )
				return false;

			continue;

		}

		if ( accept_word ( L"class" ) ) {

			if ( !parse_class ( ) )
				return false;

			continue;

		}

		return parse_error ( L"Expected a static function, a class or an extern declaration." );

	}

	return true;

}

bool idc::engine::parse_extern ( ) {

	for ( ;; ) {

		const token& name = peek ( );

		if ( name.type != symbol::NAME || keyword ( name.text ) )
			return parse_error ( L"Expected a variable name after extern." );

		position++;

		if ( find_global ( name.text ) < 0 ) {

			global_names.push ( name.text );
			globals.emplace ( );

		}

		if ( accept ( symbol::COMMA ) )
			continue;

		return expect ( symbol::SEMICOLON, L"';' after the extern declaration" );

	}

}

bool idc::engine::parse_function ( int32_t owner, bool method ) {

	bool destructor = method && accept ( symbol::TILDE );
	const token& name = peek ( );

	if ( name.type != symbol::NAME || keyword ( name.text ) )
		return parse_error ( method ? L"Expected a method name." : L"Expected a function name after static." );

	function_def made;

	made.name = name.text;
	made.owner = owner;
	made.method = method;
	made.line = name.line;
	made.column = name.column;
	made.file = name.file;

	if ( destructor ) {

		base::list < wchar_t > text;

		text.push ( L'~' );
		append ( text, name_of ( name.text ) );
		made.name = intern ( text.data ( ), text.count ( ) );

	}

	position++;

	if ( !expect ( symbol::LPAREN, L"'(' after the function name" ) )
		return false;

	base::list < int32_t > names;
	base::list < int32_t > defaults;

	if ( !accept ( symbol::RPAREN ) ) {

		for ( ;; ) {

			accept ( symbol::AMP );

			if ( peek ( ).type != symbol::NAME || keyword ( peek ( ).text ) )
				return parse_error ( L"Expected a parameter name." );

			if ( peek ( 1 ).type == symbol::NAME )
				position++;

			names.push ( peek ( ).text );
			position++;

			if ( accept ( symbol::ASSIGN ) ) {

				int32_t fallback = parse_assignment ( );

				if ( fallback < 0 )
					return false;

				defaults.push ( fallback );

			} else
				defaults.push ( -1 );

			if ( accept ( symbol::COMMA ) )
				continue;

			if ( !expect ( symbol::RPAREN, L"')' after the parameters" ) )
				return false;

			break;

		}

	}

	made.first_param = items.count ( );
	made.param_count = names.count ( );

	for ( int32_t item : names )
		items.push ( item );

	made.defaults = items.count ( );

	for ( int32_t item : defaults )
		items.push ( item );

	if ( method && accept ( symbol::COLON ) ) {

		const token& base_name = peek ( );

		if ( base_name.type != symbol::NAME )
			return parse_error ( L"Expected the base class name." );

		int32_t call = make ( node_kind::CALL );
		base::list < int32_t > args;

		position++;

		if ( !is ( symbol::LPAREN ) )
			return parse_error ( L"Expected '(' after the base class name." );

		if ( !parse_arguments ( args ) )
			return false;

		nodes [ static_cast < size_t > ( call ) ].text = base_name.text;
		attach ( call, args );
		made.base_call = call;

	}

	if ( accept ( symbol::SEMICOLON ) )
		return true;

	for ( const function_def& known : functions ) {

		if ( known.owner == owner && known.name == made.name ) {

			base::writer message;

			message.add ( L"The function '" ).add ( name_of ( made.name ) ).add ( L"' is already defined." );

			return parse_error ( message.text ( ) );

		}

	}

	int32_t saved_loops = loops;

	loops = 0;
	made.body = parse_block ( );
	loops = saved_loops;

	if ( made.body < 0 )
		return false;

	functions.push ( made );

	if ( owner >= 0 ) {

		class_def& holder = classes [ static_cast < size_t > ( owner ) ];

		holder.methods.push ( functions.count ( ) - 1 );

		if ( made.name == holder.name )
			holder.constructor = functions.count ( ) - 1;

	}

	return true;

}

bool idc::engine::parse_class ( ) {

	const token& name = peek ( );

	if ( name.type != symbol::NAME || keyword ( name.text ) )
		return parse_error ( L"Expected a class name." );

	if ( find_class ( name.text ) >= 0 ) {

		base::writer message;

		message.add ( L"The class '" ).add ( name_of ( name.text ) ).add ( L"' is already defined." );

		return parse_error ( message.text ( ) );

	}

	class_def made;

	made.name = name.text;
	made.line = name.line;
	made.column = name.column;
	made.file = name.file;
	position++;

	if ( accept ( symbol::COLON ) ) {

		if ( peek ( ).type != symbol::NAME )
			return parse_error ( L"Expected the base class name." );

		made.base_name = peek ( ).text;
		position++;

	}

	if ( !expect ( symbol::LBRACE, L"'{' to open the class" ) )
		return false;

	classes.push ( made );

	int32_t index = classes.count ( ) - 1;

	while ( !accept ( symbol::RBRACE ) ) {

		if ( is ( symbol::END ) )
			return parse_error ( L"This class is never closed." );

		if ( accept ( symbol::SEMICOLON ) )
			continue;

		accept_word ( L"static" );

		if ( !parse_function ( index, true ) )
			return false;

	}

	accept ( symbol::SEMICOLON );

	return true;

}

int32_t idc::engine::parse_block ( ) {

	int32_t made = make ( node_kind::BLOCK );
	base::list < int32_t > children;

	if ( !expect ( symbol::LBRACE, L"'{'" ) )
		return -1;

	while ( !accept ( symbol::RBRACE ) ) {

		if ( is ( symbol::END ) ) {

			parse_error ( L"This block is never closed with '}'." );

			return -1;

		}

		int32_t child = parse_statement ( );

		if ( child < 0 )
			return -1;

		children.push ( child );

	}

	attach ( made, children );

	return made;

}

int32_t idc::engine::parse_declaration ( ) {

	int32_t made = make ( node_kind::BLOCK );
	base::list < int32_t > children;

	for ( ;; ) {

		const token& name = peek ( );

		if ( name.type != symbol::NAME || keyword ( name.text ) ) {

			parse_error ( L"Expected a variable name after auto." );

			return -1;

		}

		int32_t declared = make ( node_kind::DECLARE );

		nodes [ static_cast < size_t > ( declared ) ].text = name.text;
		position++;

		if ( accept ( symbol::ASSIGN ) ) {

			int32_t value_node = parse_assignment ( );

			if ( value_node < 0 )
				return -1;

			nodes [ static_cast < size_t > ( declared ) ].a = value_node;

		}

		children.push ( declared );

		if ( !accept ( symbol::COMMA ) )
			break;

	}

	attach ( made, children );

	return made;

}

int32_t idc::engine::parse_statement ( ) {

	if ( is ( symbol::LBRACE ) )
		return parse_block ( );

	if ( is ( symbol::SEMICOLON ) ) {

		int32_t made = make ( node_kind::NOTHING );

		position++;

		return made;

	}

	if ( accept_word ( L"auto" ) ) {

		int32_t made = parse_declaration ( );

		if ( made < 0 || !expect ( symbol::SEMICOLON, L"';' after the declaration" ) )
			return -1;

		return made;

	}

	if ( accept_word ( L"extern" ) ) {

		int32_t made = make ( node_kind::NOTHING );

		return parse_extern ( ) ? made : -1;

	}

	if ( is_word ( L"if" ) ) {

		int32_t made = make ( node_kind::IF_STATEMENT );

		position++;

		if ( !expect ( symbol::LPAREN, L"'(' after if" ) )
			return -1;

		int32_t test = parse_expression ( );

		if ( test < 0 || !expect ( symbol::RPAREN, L"')' after the condition" ) )
			return -1;

		int32_t then = parse_statement ( );

		if ( then < 0 )
			return -1;

		int32_t otherwise = -1;

		if ( accept_word ( L"else" ) ) {

			otherwise = parse_statement ( );

			if ( otherwise < 0 )
				return -1;

		}

		node& target = nodes [ static_cast < size_t > ( made ) ];

		target.a = test;
		target.b = then;
		target.c = otherwise;

		return made;

	}

	if ( is_word ( L"while" ) ) {

		int32_t made = make ( node_kind::WHILE_LOOP );

		position++;

		if ( !expect ( symbol::LPAREN, L"'(' after while" ) )
			return -1;

		int32_t test = parse_expression ( );

		if ( test < 0 || !expect ( symbol::RPAREN, L"')' after the condition" ) )
			return -1;

		loops++;

		int32_t body = parse_statement ( );

		loops--;

		if ( body < 0 )
			return -1;

		nodes [ static_cast < size_t > ( made ) ].a = test;
		nodes [ static_cast < size_t > ( made ) ].b = body;

		return made;

	}

	if ( is_word ( L"do" ) ) {

		int32_t made = make ( node_kind::DO_LOOP );

		position++;
		loops++;

		int32_t body = parse_statement ( );

		loops--;

		if ( body < 0 )
			return -1;

		if ( !accept_word ( L"while" ) ) {

			parse_error ( L"Expected while after the do body." );

			return -1;

		}

		if ( !expect ( symbol::LPAREN, L"'(' after while" ) )
			return -1;

		int32_t test = parse_expression ( );

		if ( test < 0 || !expect ( symbol::RPAREN, L"')' after the condition" ) || !expect ( symbol::SEMICOLON, L"';' after do/while" ) )
			return -1;

		nodes [ static_cast < size_t > ( made ) ].a = body;
		nodes [ static_cast < size_t > ( made ) ].b = test;

		return made;

	}

	if ( is_word ( L"for" ) ) {

		int32_t made = make ( node_kind::FOR_LOOP );
		int32_t start = -1;
		int32_t test = -1;
		int32_t next = -1;

		position++;

		if ( !expect ( symbol::LPAREN, L"'(' after for" ) )
			return -1;

		if ( accept_word ( L"auto" ) ) {

			start = parse_declaration ( );

			if ( start < 0 )
				return -1;

		} else if ( !is ( symbol::SEMICOLON ) && ( start = parse_expression ( ) ) < 0 )
			return -1;

		if ( !expect ( symbol::SEMICOLON, L"';' in the for loop" ) )
			return -1;

		if ( !is ( symbol::SEMICOLON ) && ( test = parse_expression ( ) ) < 0 )
			return -1;

		if ( !expect ( symbol::SEMICOLON, L"';' in the for loop" ) )
			return -1;

		if ( !is ( symbol::RPAREN ) && ( next = parse_expression ( ) ) < 0 )
			return -1;

		if ( !expect ( symbol::RPAREN, L"')' to close the for loop" ) )
			return -1;

		loops++;

		int32_t body = parse_statement ( );

		loops--;

		if ( body < 0 )
			return -1;

		node& target = nodes [ static_cast < size_t > ( made ) ];

		target.a = start;
		target.b = test;
		target.c = next;
		target.d = body;

		return made;

	}

	if ( is_word ( L"break" ) || is_word ( L"continue" ) ) {

		bool stop = is_word ( L"break" );

		if ( !loops ) {

			parse_error ( stop ? L"break is only allowed inside a loop." : L"continue is only allowed inside a loop." );

			return -1;

		}

		int32_t made = make ( stop ? node_kind::BREAK_STATEMENT : node_kind::CONTINUE_STATEMENT );

		position++;

		return expect ( symbol::SEMICOLON, stop ? L"';' after break" : L"';' after continue" ) ? made : -1;

	}

	if ( is_word ( L"return" ) ) {

		int32_t made = make ( node_kind::RETURN_STATEMENT );

		position++;

		if ( !is ( symbol::SEMICOLON ) ) {

			int32_t result = parse_expression ( );

			if ( result < 0 )
				return -1;

			nodes [ static_cast < size_t > ( made ) ].a = result;

		}

		return expect ( symbol::SEMICOLON, L"';' after return" ) ? made : -1;

	}

	if ( is_word ( L"try" ) ) {

		int32_t made = make ( node_kind::TRY_STATEMENT );

		position++;

		int32_t body = parse_statement ( );

		if ( body < 0 )
			return -1;

		if ( !accept_word ( L"catch" ) ) {

			parse_error ( L"Expected catch after the try block." );

			return -1;

		}

		if ( !expect ( symbol::LPAREN, L"'(' after catch" ) )
			return -1;

		if ( peek ( ).type != symbol::NAME || keyword ( peek ( ).text ) ) {

			parse_error ( L"Expected the name of the exception variable." );

			return -1;

		}

		int32_t caught = peek ( ).text;

		position++;

		if ( !expect ( symbol::RPAREN, L"')' after the exception variable" ) )
			return -1;

		int32_t handler = parse_statement ( );

		if ( handler < 0 )
			return -1;

		node& target = nodes [ static_cast < size_t > ( made ) ];

		target.a = body;
		target.text = caught;
		target.c = handler;

		return made;

	}

	if ( is_word ( L"throw" ) ) {

		int32_t made = make ( node_kind::THROW_STATEMENT );

		position++;

		int32_t thrown_node = parse_expression ( );

		if ( thrown_node < 0 || !expect ( symbol::SEMICOLON, L"';' after throw" ) )
			return -1;

		nodes [ static_cast < size_t > ( made ) ].a = thrown_node;

		return made;

	}

	if ( is_word ( L"switch" ) ) {

		parse_error ( L"IDC has no switch statement. Use if/else instead." );

		return -1;

	}

	if ( is_word ( L"static" ) || is_word ( L"class" ) ) {

		parse_error ( L"Functions and classes can't be declared inside a function." );

		return -1;

	}

	int32_t made = make ( node_kind::EXPRESSION );
	int32_t inner = parse_expression ( );

	if ( inner < 0 || !expect ( symbol::SEMICOLON, L"';'" ) )
		return -1;

	nodes [ static_cast < size_t > ( made ) ].a = inner;

	return made;

}

int32_t idc::engine::parse_expression ( ) {

	int32_t left = parse_assignment ( );

	while ( left >= 0 && is ( symbol::COMMA ) ) {

		int32_t made = make ( node_kind::SEQUENCE );

		position++;

		int32_t right = parse_assignment ( );

		if ( right < 0 )
			return -1;

		nodes [ static_cast < size_t > ( made ) ].a = left;
		nodes [ static_cast < size_t > ( made ) ].b = right;
		left = made;

	}

	return left;

}

int32_t idc::engine::parse_assignment ( ) {

	int32_t left = parse_ternary ( );

	if ( left < 0 )
		return -1;

	symbol mark = peek ( ).type;

	if ( mark != symbol::ASSIGN && compound_base ( mark ) == symbol::END )
		return left;

	if ( !assignable ( nodes [ static_cast < size_t > ( left ) ].type ) ) {

		parse_error ( L"The left side of this assignment isn't a variable, attribute or slice." );

		return -1;

	}

	int32_t made = make ( node_kind::ASSIGNMENT );

	position++;

	int32_t right = parse_assignment ( );

	if ( right < 0 )
		return -1;

	node& target = nodes [ static_cast < size_t > ( made ) ];

	target.op = mark;
	target.a = left;
	target.b = right;

	return made;

}

int32_t idc::engine::parse_ternary ( ) {

	int32_t test = parse_binary ( 0 );

	if ( test < 0 || !is ( symbol::QUESTION ) )
		return test;

	int32_t made = make ( node_kind::TERNARY );

	position++;

	int32_t then = parse_expression ( );

	if ( then < 0 || !expect ( symbol::COLON, L"':' in the ?: expression" ) )
		return -1;

	int32_t otherwise = parse_ternary ( );

	if ( otherwise < 0 )
		return -1;

	node& target = nodes [ static_cast < size_t > ( made ) ];

	target.a = test;
	target.b = then;
	target.c = otherwise;

	return made;

}

int32_t idc::engine::parse_binary ( int32_t level ) {

	int32_t left = level >= 9 ? parse_unary ( ) : parse_binary ( level + 1 );

	while ( left >= 0 && binary_level ( peek ( ).type ) == level ) {

		int32_t made = make ( node_kind::BINARY );
		symbol mark = peek ( ).type;

		position++;

		int32_t right = level >= 9 ? parse_unary ( ) : parse_binary ( level + 1 );

		if ( right < 0 )
			return -1;

		node& target = nodes [ static_cast < size_t > ( made ) ];

		target.op = mark;
		target.a = left;
		target.b = right;
		left = made;

	}

	return left;

}

int32_t idc::engine::parse_unary ( ) {

	symbol mark = peek ( ).type;

	if ( mark == symbol::MINUS || mark == symbol::PLUS || mark == symbol::BANG || mark == symbol::TILDE ) {

		int32_t made = make ( node_kind::UNARY );

		position++;

		int32_t inner = parse_unary ( );

		if ( inner < 0 )
			return -1;

		nodes [ static_cast < size_t > ( made ) ].op = mark;
		nodes [ static_cast < size_t > ( made ) ].a = inner;

		return made;

	}

	if ( mark == symbol::PLUS_PLUS || mark == symbol::MINUS_MINUS ) {

		int32_t made = make ( node_kind::PREFIX );

		position++;

		int32_t inner = parse_unary ( );

		if ( inner < 0 )
			return -1;

		if ( !assignable ( nodes [ static_cast < size_t > ( inner ) ].type ) ) {

			parse_error ( L"++ and -- need a variable or attribute." );

			return -1;

		}

		nodes [ static_cast < size_t > ( made ) ].op = mark;
		nodes [ static_cast < size_t > ( made ) ].a = inner;

		return made;

	}

	if ( mark == symbol::AMP ) {

		int32_t made = make ( node_kind::ADDRESS_OF );

		position++;

		int32_t inner = parse_unary ( );

		if ( inner < 0 )
			return -1;

		if ( nodes [ static_cast < size_t > ( inner ) ].type != node_kind::NAME ) {

			parse_error ( L"& takes a reference to a variable." );

			return -1;

		}

		nodes [ static_cast < size_t > ( made ) ].a = inner;

		return made;

	}

	if ( is_word ( L"new" ) ) {

		position++;

		if ( peek ( ).type != symbol::NAME || peek ( 1 ).type != symbol::LPAREN ) {

			parse_error ( L"Expected a class name and arguments after new." );

			return -1;

		}

	}

	return parse_postfix ( );

}

bool idc::engine::parse_arguments ( base::list < int32_t >& out ) {

	if ( !expect ( symbol::LPAREN, L"'('" ) )
		return false;

	if ( accept ( symbol::RPAREN ) )
		return true;

	for ( ;; ) {

		int32_t item = parse_assignment ( );

		if ( item < 0 )
			return false;

		out.push ( item );

		if ( accept ( symbol::COMMA ) )
			continue;

		return expect ( symbol::RPAREN, L"')' after the arguments" );

	}

}

int32_t idc::engine::parse_postfix ( ) {

	int32_t left = parse_primary ( );

	while ( left >= 0 ) {

		if ( is ( symbol::LPAREN ) ) {

			int32_t made = make ( node_kind::CALL );
			base::list < int32_t > args;

			if ( !parse_arguments ( args ) )
				return -1;

			nodes [ static_cast < size_t > ( made ) ].a = left;
			attach ( made, args );
			left = made;

			continue;

		}

		if ( is ( symbol::DOT ) ) {

			position++;

			const token& name = peek ( );

			if ( name.type != symbol::NAME ) {

				parse_error ( L"Expected an attribute name after '.'." );

				return -1;

			}

			bool calls = peek ( 1 ).type == symbol::LPAREN;
			int32_t made = make ( calls ? node_kind::METHOD_CALL : node_kind::MEMBER );

			nodes [ static_cast < size_t > ( made ) ].a = left;
			nodes [ static_cast < size_t > ( made ) ].text = name.text;
			position++;

			if ( calls ) {

				base::list < int32_t > args;

				if ( !parse_arguments ( args ) )
					return -1;

				attach ( made, args );

			}

			left = made;

			continue;

		}

		if ( is ( symbol::LBRACKET ) ) {

			int32_t made = make ( node_kind::INDEX );
			int32_t from = -1;
			int32_t to = -1;
			bool sliced = false;

			position++;

			if ( !is ( symbol::COLON ) ) {

				from = parse_expression ( );

				if ( from < 0 )
					return -1;

			}

			if ( accept ( symbol::COLON ) ) {

				sliced = true;

				if ( !is ( symbol::RBRACKET ) ) {

					to = parse_expression ( );

					if ( to < 0 )
						return -1;

				}

			}

			if ( !expect ( symbol::RBRACKET, L"']'" ) )
				return -1;

			node& target = nodes [ static_cast < size_t > ( made ) ];

			target.type = sliced ? node_kind::SLICE : node_kind::INDEX;
			target.a = left;
			target.b = from;
			target.c = to;
			left = made;

			continue;

		}

		if ( is ( symbol::PLUS_PLUS ) || is ( symbol::MINUS_MINUS ) ) {

			if ( !assignable ( nodes [ static_cast < size_t > ( left ) ].type ) ) {

				parse_error ( L"++ and -- need a variable or attribute." );

				return -1;

			}

			int32_t made = make ( node_kind::POSTFIX );

			nodes [ static_cast < size_t > ( made ) ].op = peek ( ).type;
			nodes [ static_cast < size_t > ( made ) ].a = left;
			position++;
			left = made;

			continue;

		}

		break;

	}

	return left;

}

int32_t idc::engine::parse_literal ( ) {

	bool array = is ( symbol::LBRACKET );
	int32_t made = make ( array ? node_kind::ARRAY_LITERAL : node_kind::OBJECT_LITERAL );
	base::list < int32_t > children;
	symbol close = array ? symbol::RBRACKET : symbol::RBRACE;

	position++;

	while ( !accept ( close ) ) {

		if ( !array ) {

			const token& key = peek ( );
			int32_t key_node = -1;

			if ( key.type == symbol::NAME || key.type == symbol::STRING ) {

				key_node = make ( node_kind::STRING );
				nodes [ static_cast < size_t > ( key_node ) ].text = key.type == symbol::STRING ? key.text : store_text ( name_of ( key.text ), name_length ( key.text ) );

			} else if ( key.type == symbol::NUMBER ) {

				key_node = make ( node_kind::NUMBER );
				nodes [ static_cast < size_t > ( key_node ) ].number = key.number;

			} else {

				parse_error ( L"Expected an attribute name in the object literal." );

				return -1;

			}

			position++;

			if ( !accept ( symbol::COLON ) && !expect ( symbol::ASSIGN, L"':' after the attribute name" ) )
				return -1;

			children.push ( key_node );

		}

		int32_t item = parse_assignment ( );

		if ( item < 0 )
			return -1;

		children.push ( item );

		if ( accept ( symbol::COMMA ) )
			continue;

		if ( !accept ( close ) ) {

			parse_error ( array ? L"Expected ',' or ']' in the list." : L"Expected ',' or '}' in the object literal." );

			return -1;

		}

		break;

	}

	attach ( made, children );

	return made;

}

int32_t idc::engine::parse_primary ( ) {

	const token& at = peek ( );

	if ( at.type == symbol::NUMBER ) {

		int32_t made = make ( node_kind::NUMBER );

		nodes [ static_cast < size_t > ( made ) ].number = at.number;
		position++;

		return made;

	}

	if ( at.type == symbol::REAL ) {

		int32_t made = make ( node_kind::DECIMAL );

		nodes [ static_cast < size_t > ( made ) ].real = at.real;
		position++;

		return made;

	}

	if ( at.type == symbol::STRING ) {

		int32_t made = make ( node_kind::STRING );
		int32_t text = at.text;

		position++;

		if ( is ( symbol::STRING ) ) {

			base::list < wchar_t > joined;

			append ( joined, name_of ( text ), name_length ( text ) );

			while ( is ( symbol::STRING ) ) {

				append ( joined, name_of ( peek ( ).text ), name_length ( peek ( ).text ) );
				position++;

			}

			text = store_text ( joined.data ( ), joined.count ( ) );

		}

		nodes [ static_cast < size_t > ( made ) ].text = text;

		return made;

	}

	if ( at.type == symbol::LPAREN ) {

		position++;

		int32_t inner = parse_expression ( );

		if ( inner < 0 || !expect ( symbol::RPAREN, L"')'" ) )
			return -1;

		return inner;

	}

	if ( at.type == symbol::LBRACE || at.type == symbol::LBRACKET )
		return parse_literal ( );

	if ( at.type == symbol::NAME ) {

		if ( same_name ( at.text, L"this" ) ) {

			int32_t made = make ( node_kind::SELF );

			position++;

			return made;

		}

		if ( peek ( 1 ).type == symbol::SCOPE ) {

			int32_t made = make ( node_kind::SCOPED_CALL );
			int32_t owner = at.text;

			position += 2;

			if ( peek ( ).type != symbol::NAME ) {

				parse_error ( L"Expected a method name after '::'." );

				return -1;

			}

			int32_t method = peek ( ).text;

			position++;

			base::list < int32_t > args;

			if ( !is ( symbol::LPAREN ) ) {

				parse_error ( L"Expected '(' after the method name." );

				return -1;

			}

			if ( !parse_arguments ( args ) )
				return -1;

			nodes [ static_cast < size_t > ( made ) ].text = owner;
			nodes [ static_cast < size_t > ( made ) ].extra = method;
			attach ( made, args );

			return made;

		}

		if ( keyword ( at.text ) ) {

			parse_error ( L"Syntax error." );

			return -1;

		}

		int32_t made = make ( node_kind::NAME );

		nodes [ static_cast < size_t > ( made ) ].text = at.text;
		position++;

		return made;

	}

	parse_error ( at.type == symbol::END ? L"The script ends in the middle of an expression." : L"Syntax error." );

	return -1;

}
