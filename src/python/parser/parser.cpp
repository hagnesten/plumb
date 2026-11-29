#include "python/parser/parser.h"
#include "python/lexer/lexer.h"
#include "python/words/words.h"
#include "base/writer/writer.h"

python::op python::augmented_operator ( op mark ) {

	switch ( mark ) {

		case op::PLUS_ASSIGN:
			return op::PLUS;

		case op::MINUS_ASSIGN:
			return op::MINUS;

		case op::STAR_ASSIGN:
			return op::STAR;

		case op::SLASH_ASSIGN:
			return op::SLASH;

		case op::DOUBLE_SLASH_ASSIGN:
			return op::DOUBLE_SLASH;

		case op::PERCENT_ASSIGN:
			return op::PERCENT;

		case op::DOUBLE_STAR_ASSIGN:
			return op::DOUBLE_STAR;

		case op::SHIFT_LEFT_ASSIGN:
			return op::SHIFT_LEFT;

		case op::SHIFT_RIGHT_ASSIGN:
			return op::SHIFT_RIGHT;

		case op::AND_ASSIGN:
			return op::AMPERSAND;

		case op::OR_ASSIGN:
			return op::PIPE;

		case op::XOR_ASSIGN:
			return op::CARET;

		case op::AT_ASSIGN:
			return op::AT;

		default:
			return op::NONE;

	}

}

const python::token& python::parser::peek ( int32_t ahead ) const {

	int32_t at = position + ahead;

	if ( at >= tokens->count ( ) )
		at = tokens->count ( ) - 1;

	return ( *tokens ) [ static_cast < size_t > ( at ) ];

}

bool python::parser::is_op ( op mark ) const {

	const token& item = peek ( );

	return item.type == token_kind::OPERATOR && item.mark == mark;

}

bool python::parser::is_word ( int32_t name ) const {

	const token& item = peek ( );

	return item.type == token_kind::NAME && item.text == name;

}

bool python::parser::at_kind ( token_kind type ) const {

	return peek ( ).type == type;

}

bool python::parser::accept_op ( op mark ) {

	if ( !is_op ( mark ) )
		return false;

	position++;

	return true;

}

bool python::parser::accept_word ( int32_t name ) {

	if ( !is_word ( name ) )
		return false;

	position++;

	return true;

}

bool python::parser::fail ( const wchar_t* message ) {

	if ( error.set )
		return false;

	const token& at = peek ( );

	return set_problem ( error, at.line, at.column, message );

}

bool python::parser::expect_op ( op mark, const wchar_t* what ) {

	if ( accept_op ( mark ) )
		return true;

	base::writer message;

	message.add ( L"SyntaxError: expected " ).add ( what );

	return fail ( message.text ( ) );

}

bool python::parser::expect_word ( int32_t name, const wchar_t* what ) {

	if ( accept_word ( name ) )
		return true;

	base::writer message;

	message.add ( L"SyntaxError: expected " ).add ( what );

	return fail ( message.text ( ) );

}

int32_t python::parser::make_at ( node_kind type, int32_t line, int32_t column ) {

	node& item = code.nodes.emplace ( );

	item.type = type;
	item.line = line;
	item.column = column;

	return code.nodes.count ( ) - 1;

}

int32_t python::parser::make ( node_kind type ) {

	const token& at = peek ( );

	return make_at ( type, at.line, at.column );

}

int32_t python::parser::store_items ( const base::list < int32_t >& list ) {

	int32_t first = code.items.count ( );

	for ( int32_t item : list )
		code.items.push ( item );

	return first;

}

int32_t python::parser::new_scope ( scope_kind type, int32_t function ) {

	scope_def& made = code.scopes.emplace ( );

	made.type = type;
	made.function = function;

	return code.scopes.count ( ) - 1;

}

int32_t python::parser::name_target ( int32_t name, int32_t line, int32_t column ) {

	int32_t made = make_at ( node_kind::NAME, line, column );

	code.nodes [ static_cast < size_t > ( made ) ].name = name;
	code.nodes [ static_cast < size_t > ( made ) ].flags |= NODE_STORE;

	return made;

}

int32_t python::parser::constant_node ( const value& item, int32_t line, int32_t column ) {

	int32_t made = make_at ( node_kind::CONSTANT, line, column );

	code.nodes [ static_cast < size_t > ( made ) ].number = code.constant ( item );

	return made;

}

bool python::parser::mark_target ( int32_t index, bool deleting ) {

	node& item = code.nodes [ static_cast < size_t > ( index ) ];

	switch ( item.type ) {

		case node_kind::NAME:
			item.flags |= NODE_STORE;
			return true;

		case node_kind::ATTRIBUTE:
		case node_kind::SUBSCRIPT:
			return true;

		case node_kind::TUPLE:
		case node_kind::LIST: {

			int32_t stars = 0;
			int32_t first = item.first;
			int32_t count = item.count;

			for ( int32_t i = 0; i < count; i++ ) {

				int32_t part = code.items [ static_cast < size_t > ( first + i ) ];

				if ( code.nodes [ static_cast < size_t > ( part ) ].type == node_kind::STAR ) {

					if ( deleting || ++stars > 1 )
						return fail ( L"SyntaxError: multiple starred expressions in assignment" );

					if ( !mark_target ( code.nodes [ static_cast < size_t > ( part ) ].a, deleting ) )
						return false;

					continue;

				}

				if ( !mark_target ( part, deleting ) )
					return false;

			}

			return true;

		}

		default:
			return fail ( deleting ? L"SyntaxError: cannot delete expression" : L"SyntaxError: cannot assign to expression" );

	}

}

bool python::parser::run ( const base::list < token >& source ) {

	tokens = &source;
	position = 0;

	int32_t module_scope = new_scope ( scope_kind::MODULE, -1 );
	base::list < int32_t > body;

	scope_stack.push ( module_scope );
	function_stack.push ( -1 );

	int32_t root = make ( node_kind::MODULE );

	while ( !at_kind ( token_kind::END ) ) {

		if ( at_kind ( token_kind::NEWLINE ) ) {

			position++;

			continue;

		}

		if ( !statement ( body ) )
			return false;

	}

	code.nodes [ static_cast < size_t > ( root ) ].first = store_items ( body );
	code.nodes [ static_cast < size_t > ( root ) ].count = body.count ( );
	code.nodes [ static_cast < size_t > ( root ) ].number = module_scope;
	code.root = root;

	return true;

}

bool python::parser::statement ( base::list < int32_t >& out ) {

	int32_t made = -1;

	if ( is_op ( op::AT ) ) {

		base::list < int32_t > decorators;

		while ( accept_op ( op::AT ) ) {

			int32_t decorator = test ( );

			if ( decorator < 0 )
				return false;

			decorators.push ( decorator );

			if ( !at_kind ( token_kind::NEWLINE ) )
				return fail ( L"SyntaxError: expected a new line after the decorator" );

			position++;

		}

		if ( is_word ( W_DEF ) )
			made = def_statement ( decorators );
		else if ( is_word ( W_CLASS ) )
			made = class_statement ( decorators );
		else
			return fail ( L"SyntaxError: a decorator must be followed by def or class" );

	} else if ( is_word ( W_IF ) )
		made = if_statement ( );
	else if ( is_word ( W_WHILE ) )
		made = while_statement ( );
	else if ( is_word ( W_FOR ) )
		made = for_statement ( );
	else if ( is_word ( W_TRY ) )
		made = try_statement ( );
	else if ( is_word ( W_WITH ) )
		made = with_statement ( );
	else if ( is_word ( W_DEF ) ) {

		base::list < int32_t > none;

		made = def_statement ( none );

	} else if ( is_word ( W_CLASS ) ) {

		base::list < int32_t > none;

		made = class_statement ( none );

	} else
		return simple_statements ( out );

	if ( made < 0 )
		return false;

	out.push ( made );

	return true;

}

bool python::parser::simple_statements ( base::list < int32_t >& out ) {

	for ( ;; ) {

		int32_t made = small_statement ( );

		if ( made < 0 )
			return false;

		out.push ( made );

		if ( !accept_op ( op::SEMICOLON ) )
			break;

		if ( at_kind ( token_kind::NEWLINE ) || at_kind ( token_kind::END ) )
			break;

	}

	if ( at_kind ( token_kind::END ) )
		return true;

	if ( !at_kind ( token_kind::NEWLINE ) )
		return fail ( L"SyntaxError: invalid syntax" );

	position++;

	return true;

}

int32_t python::parser::small_statement ( ) {

	const token at = peek ( );

	if ( accept_word ( W_PASS ) )
		return make_at ( node_kind::PASS, at.line, at.column );

	if ( accept_word ( W_BREAK ) )
		return make_at ( node_kind::BREAK, at.line, at.column );

	if ( accept_word ( W_CONTINUE ) )
		return make_at ( node_kind::CONTINUE, at.line, at.column );

	if ( accept_word ( W_RETURN ) ) {

		if ( function_stack.back ( ) < 0 ) {

			fail ( L"SyntaxError: 'return' outside function" );

			return -1;

		}

		int32_t made = make_at ( node_kind::RETURN, at.line, at.column );

		if ( !at_kind ( token_kind::NEWLINE ) && !at_kind ( token_kind::END ) && !is_op ( op::SEMICOLON ) ) {

			int32_t result = testlist_star ( );

			if ( result < 0 )
				return -1;

			code.nodes [ static_cast < size_t > ( made ) ].a = result;

		}

		return made;

	}

	if ( accept_word ( W_RAISE ) ) {

		int32_t made = make_at ( node_kind::RAISE, at.line, at.column );

		if ( !at_kind ( token_kind::NEWLINE ) && !at_kind ( token_kind::END ) && !is_op ( op::SEMICOLON ) ) {

			int32_t thrown = test ( );

			if ( thrown < 0 )
				return -1;

			code.nodes [ static_cast < size_t > ( made ) ].a = thrown;

			if ( accept_word ( W_FROM ) ) {

				int32_t cause = test ( );

				if ( cause < 0 )
					return -1;

				code.nodes [ static_cast < size_t > ( made ) ].b = cause;

			}

		}

		return made;

	}

	if ( is_word ( W_GLOBAL ) )
		return scope_statement ( node_kind::GLOBAL );

	if ( is_word ( W_NONLOCAL ) )
		return scope_statement ( node_kind::NONLOCAL );

	if ( is_word ( W_IMPORT ) )
		return import_statement ( );

	if ( is_word ( W_FROM ) )
		return from_statement ( );

	if ( accept_word ( W_ASSERT ) ) {

		int32_t made = make_at ( node_kind::ASSERT, at.line, at.column );
		int32_t condition = test ( );

		if ( condition < 0 )
			return -1;

		code.nodes [ static_cast < size_t > ( made ) ].a = condition;

		if ( accept_op ( op::COMMA ) ) {

			int32_t message = test ( );

			if ( message < 0 )
				return -1;

			code.nodes [ static_cast < size_t > ( made ) ].b = message;

		}

		return made;

	}

	if ( accept_word ( W_DEL ) ) {

		int32_t made = make_at ( node_kind::DEL, at.line, at.column );
		base::list < int32_t > targets;

		for ( ;; ) {

			int32_t target = binary_level ( 0 );

			if ( target < 0 || !mark_target ( target, true ) )
				return -1;

			targets.push ( target );

			if ( !accept_op ( op::COMMA ) || at_kind ( token_kind::NEWLINE ) )
				break;

		}

		code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( targets );
		code.nodes [ static_cast < size_t > ( made ) ].count = targets.count ( );

		return made;

	}

	return expression_statement ( );

}

int32_t python::parser::scope_statement ( node_kind type ) {

	const token at = peek ( );
	base::list < int32_t > names;

	position++;

	for ( ;; ) {

		if ( !at_kind ( token_kind::NAME ) ) {

			fail ( L"SyntaxError: expected a name" );

			return -1;

		}

		int32_t name = peek ( ).text;
		scope_def& scope = code.scopes [ static_cast < size_t > ( scope_stack.back ( ) ) ];

		if ( type == node_kind::NONLOCAL && scope.type == scope_kind::MODULE ) {

			fail ( L"SyntaxError: nonlocal declaration not allowed at module level" );

			return -1;

		}

		if ( type == node_kind::GLOBAL )
			scope.declared_global.push ( name );
		else
			scope.declared_nonlocal.push ( name );

		names.push ( name );
		position++;

		if ( !accept_op ( op::COMMA ) )
			break;

	}

	int32_t made = make_at ( type, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( names );
	code.nodes [ static_cast < size_t > ( made ) ].count = names.count ( );

	return made;

}

int32_t python::parser::import_statement ( ) {

	const token at = peek ( );
	base::list < int32_t > aliases;

	position++;

	for ( ;; ) {

		const token name = peek ( );

		if ( name.type != token_kind::NAME ) {

			fail ( L"SyntaxError: expected a module name" );

			return -1;

		}

		position++;

		if ( is_op ( op::DOT ) ) {

			fail ( L"ImportError: only Plumb's built-in modules can be imported" );

			return -1;

		}

		int32_t bound = name.text;

		if ( accept_word ( W_AS ) ) {

			if ( !at_kind ( token_kind::NAME ) ) {

				fail ( L"SyntaxError: expected a name after 'as'" );

				return -1;

			}

			bound = peek ( ).text;
			position++;

		}

		int32_t alias = make_at ( node_kind::ALIAS, name.line, name.column );
		int32_t target = name_target ( bound, name.line, name.column );

		code.nodes [ static_cast < size_t > ( alias ) ].name = name.text;
		code.nodes [ static_cast < size_t > ( alias ) ].a = target;
		aliases.push ( alias );

		if ( !accept_op ( op::COMMA ) )
			break;

	}

	int32_t made = make_at ( node_kind::IMPORT, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( aliases );
	code.nodes [ static_cast < size_t > ( made ) ].count = aliases.count ( );

	return made;

}

int32_t python::parser::from_statement ( ) {

	const token at = peek ( );
	base::list < int32_t > aliases;

	position++;

	if ( !at_kind ( token_kind::NAME ) ) {

		fail ( L"SyntaxError: expected a module name" );

		return -1;

	}

	int32_t module = peek ( ).text;

	position++;

	if ( !expect_word ( W_IMPORT, L"'import'" ) )
		return -1;

	int32_t made = make_at ( node_kind::IMPORT_FROM, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].name = module;

	if ( accept_op ( op::STAR ) ) {

		code.nodes [ static_cast < size_t > ( made ) ].number = 1;

		return made;

	}

	bool parens = accept_op ( op::OPEN_PAREN );

	for ( ;; ) {

		const token name = peek ( );

		if ( name.type != token_kind::NAME ) {

			fail ( L"SyntaxError: expected a name to import" );

			return -1;

		}

		position++;

		int32_t bound = name.text;

		if ( accept_word ( W_AS ) ) {

			if ( !at_kind ( token_kind::NAME ) ) {

				fail ( L"SyntaxError: expected a name after 'as'" );

				return -1;

			}

			bound = peek ( ).text;
			position++;

		}

		int32_t alias = make_at ( node_kind::ALIAS, name.line, name.column );
		int32_t target = name_target ( bound, name.line, name.column );

		code.nodes [ static_cast < size_t > ( alias ) ].name = name.text;
		code.nodes [ static_cast < size_t > ( alias ) ].a = target;
		aliases.push ( alias );

		if ( !accept_op ( op::COMMA ) )
			break;

		if ( parens && is_op ( op::CLOSE_PAREN ) )
			break;

	}

	if ( parens && !expect_op ( op::CLOSE_PAREN, L"')'" ) )
		return -1;

	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( aliases );
	code.nodes [ static_cast < size_t > ( made ) ].count = aliases.count ( );

	return made;

}

int32_t python::parser::expression_statement ( ) {

	const token at = peek ( );
	int32_t first = is_word ( W_YIELD ) ? yield_expression ( ) : testlist_star ( );

	if ( first < 0 )
		return -1;

	if ( is_op ( op::ASSIGN ) ) {

		base::list < int32_t > targets;
		int32_t result = first;

		while ( accept_op ( op::ASSIGN ) ) {

			targets.push ( result );
			result = is_word ( W_YIELD ) ? yield_expression ( ) : testlist_star ( );

			if ( result < 0 )
				return -1;

		}

		for ( int32_t target : targets ) {

			if ( code.nodes [ static_cast < size_t > ( target ) ].type == node_kind::YIELD || !mark_target ( target, false ) ) {

				fail ( L"SyntaxError: cannot assign to expression" );

				return -1;

			}

		}

		node_kind result_type = code.nodes [ static_cast < size_t > ( result ) ].type;

		if ( result_type == node_kind::YIELD_FROM ) {

			fail ( L"SyntaxError: 'yield from' can only be used as a statement here" );

			return -1;

		}

		int32_t made = make_at ( result_type == node_kind::YIELD ? node_kind::YIELD_ASSIGN : node_kind::ASSIGN, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( targets );
		code.nodes [ static_cast < size_t > ( made ) ].count = targets.count ( );
		code.nodes [ static_cast < size_t > ( made ) ].a = result_type == node_kind::YIELD ? code.nodes [ static_cast < size_t > ( result ) ].a : result;

		return made;

	}

	const token& next = peek ( );

	if ( next.type == token_kind::OPERATOR && augmented_operator ( next.mark ) != op::NONE ) {

		op mark = augmented_operator ( next.mark );
		node_kind target_type = code.nodes [ static_cast < size_t > ( first ) ].type;

		if ( target_type != node_kind::NAME && target_type != node_kind::ATTRIBUTE && target_type != node_kind::SUBSCRIPT ) {

			fail ( L"SyntaxError: illegal expression for augmented assignment" );

			return -1;

		}

		position++;

		int32_t result = testlist ( );

		if ( result < 0 )
			return -1;

		code.nodes [ static_cast < size_t > ( first ) ].flags |= NODE_STORE;

		int32_t made = make_at ( node_kind::AUG_ASSIGN, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].mark = mark;
		code.nodes [ static_cast < size_t > ( made ) ].a = first;
		code.nodes [ static_cast < size_t > ( made ) ].b = result;

		return made;

	}

	if ( accept_op ( op::COLON ) ) {

		if ( test ( ) < 0 )
			return -1;

		if ( !accept_op ( op::ASSIGN ) )
			return make_at ( node_kind::PASS, at.line, at.column );

		int32_t result = testlist_star ( );

		if ( result < 0 || !mark_target ( first, false ) )
			return -1;

		base::list < int32_t > targets;

		targets.push ( first );

		int32_t made = make_at ( node_kind::ASSIGN, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( targets );
		code.nodes [ static_cast < size_t > ( made ) ].count = 1;
		code.nodes [ static_cast < size_t > ( made ) ].a = result;

		return made;

	}

	node_kind type = code.nodes [ static_cast < size_t > ( first ) ].type;

	if ( type == node_kind::YIELD || type == node_kind::YIELD_FROM ) {

		code.nodes [ static_cast < size_t > ( first ) ].type = type == node_kind::YIELD ? node_kind::YIELD_STMT : node_kind::YIELD_FROM_STMT;

		return first;

	}

	int32_t made = make_at ( node_kind::EXPR_STMT, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].a = first;

	return made;

}

int32_t python::parser::yield_expression ( ) {

	const token at = peek ( );

	position++;

	if ( function_stack.back ( ) < 0 ) {

		fail ( L"SyntaxError: 'yield' outside function" );

		return -1;

	}

	code.functions [ static_cast < size_t > ( function_stack.back ( ) ) ].generator = true;

	if ( accept_word ( W_FROM ) ) {

		int32_t source = test ( );

		if ( source < 0 )
			return -1;

		int32_t made = make_at ( node_kind::YIELD_FROM, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].a = source;

		return made;

	}

	int32_t made = make_at ( node_kind::YIELD, at.line, at.column );

	if ( !at_kind ( token_kind::NEWLINE ) && !at_kind ( token_kind::END ) && !is_op ( op::SEMICOLON ) && !is_op ( op::CLOSE_PAREN ) ) {

		int32_t result = testlist_star ( );

		if ( result < 0 )
			return -1;

		code.nodes [ static_cast < size_t > ( made ) ].a = result;

	}

	return made;

}

int32_t python::parser::block ( ) {

	const token at = peek ( );

	if ( !expect_op ( op::COLON, L"':'" ) )
		return -1;

	base::list < int32_t > body;

	if ( at_kind ( token_kind::NEWLINE ) ) {

		position++;

		if ( !at_kind ( token_kind::INDENT ) ) {

			fail ( L"IndentationError: expected an indented block" );

			return -1;

		}

		position++;

		while ( !at_kind ( token_kind::DEDENT ) && !at_kind ( token_kind::END ) ) {

			if ( at_kind ( token_kind::NEWLINE ) ) {

				position++;

				continue;

			}

			if ( !statement ( body ) )
				return -1;

		}

		if ( at_kind ( token_kind::DEDENT ) )
			position++;

	} else if ( !simple_statements ( body ) )
		return -1;

	int32_t made = make_at ( node_kind::BLOCK, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( body );
	code.nodes [ static_cast < size_t > ( made ) ].count = body.count ( );

	return made;

}

int32_t python::parser::if_statement ( ) {

	const token at = peek ( );

	position++;

	int32_t condition = test ( );

	if ( condition < 0 )
		return -1;

	int32_t body = block ( );

	if ( body < 0 )
		return -1;

	int32_t otherwise = -1;

	if ( is_word ( W_ELIF ) ) {

		otherwise = if_statement ( );

		if ( otherwise < 0 )
			return -1;

	} else if ( accept_word ( W_ELSE ) ) {

		otherwise = block ( );

		if ( otherwise < 0 )
			return -1;

	}

	int32_t made = make_at ( node_kind::IF, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].a = condition;
	code.nodes [ static_cast < size_t > ( made ) ].b = body;
	code.nodes [ static_cast < size_t > ( made ) ].c = otherwise;

	return made;

}

int32_t python::parser::while_statement ( ) {

	const token at = peek ( );

	position++;

	if ( function_stack.back ( ) >= 0 )
		code.functions [ static_cast < size_t > ( function_stack.back ( ) ) ].loops = true;

	int32_t condition = test ( );

	if ( condition < 0 )
		return -1;

	int32_t body = block ( );

	if ( body < 0 )
		return -1;

	int32_t otherwise = -1;

	if ( accept_word ( W_ELSE ) ) {

		otherwise = block ( );

		if ( otherwise < 0 )
			return -1;

	}

	int32_t made = make_at ( node_kind::WHILE, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].a = condition;
	code.nodes [ static_cast < size_t > ( made ) ].b = body;
	code.nodes [ static_cast < size_t > ( made ) ].c = otherwise;

	return made;

}

int32_t python::parser::for_statement ( ) {

	const token at = peek ( );

	position++;

	if ( function_stack.back ( ) >= 0 )
		code.functions [ static_cast < size_t > ( function_stack.back ( ) ) ].loops = true;

	int32_t target = target_list ( );

	if ( target < 0 || !mark_target ( target, false ) )
		return -1;

	if ( !expect_word ( W_IN, L"'in'" ) )
		return -1;

	int32_t source = testlist ( );

	if ( source < 0 )
		return -1;

	int32_t body = block ( );

	if ( body < 0 )
		return -1;

	int32_t otherwise = -1;

	if ( accept_word ( W_ELSE ) ) {

		otherwise = block ( );

		if ( otherwise < 0 )
			return -1;

	}

	int32_t made = make_at ( node_kind::FOR, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].a = target;
	code.nodes [ static_cast < size_t > ( made ) ].b = source;
	code.nodes [ static_cast < size_t > ( made ) ].c = body;
	code.nodes [ static_cast < size_t > ( made ) ].d = otherwise;

	return made;

}

int32_t python::parser::try_statement ( ) {

	const token at = peek ( );

	position++;

	int32_t body = block ( );

	if ( body < 0 )
		return -1;

	base::list < int32_t > handlers;

	while ( is_word ( W_EXCEPT ) ) {

		const token handler_at = peek ( );

		position++;

		int32_t handler = make_at ( node_kind::EXCEPT, handler_at.line, handler_at.column );

		if ( !is_op ( op::COLON ) ) {

			int32_t type = test ( );

			if ( type < 0 )
				return -1;

			code.nodes [ static_cast < size_t > ( handler ) ].a = type;

			if ( accept_word ( W_AS ) ) {

				if ( !at_kind ( token_kind::NAME ) ) {

					fail ( L"SyntaxError: expected a name after 'as'" );

					return -1;

				}

				const token name = peek ( );

				position++;

				int32_t target = name_target ( name.text, name.line, name.column );

				code.nodes [ static_cast < size_t > ( handler ) ].c = target;

			}

		}

		int32_t handler_body = block ( );

		if ( handler_body < 0 )
			return -1;

		code.nodes [ static_cast < size_t > ( handler ) ].b = handler_body;
		handlers.push ( handler );

	}

	int32_t otherwise = -1;
	int32_t finally = -1;

	if ( !handlers.empty ( ) && accept_word ( W_ELSE ) ) {

		otherwise = block ( );

		if ( otherwise < 0 )
			return -1;

	}

	if ( accept_word ( W_FINALLY ) ) {

		finally = block ( );

		if ( finally < 0 )
			return -1;

	}

	if ( handlers.empty ( ) && finally < 0 ) {

		fail ( L"SyntaxError: expected 'except' or 'finally' block" );

		return -1;

	}

	int32_t made = make_at ( node_kind::TRY, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].a = body;
	code.nodes [ static_cast < size_t > ( made ) ].b = otherwise;
	code.nodes [ static_cast < size_t > ( made ) ].c = finally;
	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( handlers );
	code.nodes [ static_cast < size_t > ( made ) ].count = handlers.count ( );

	return made;

}

int32_t python::parser::with_statement ( ) {

	const token at = peek ( );
	base::list < int32_t > items;

	position++;

	for ( ;; ) {

		const token item_at = peek ( );
		int32_t context = test ( );

		if ( context < 0 )
			return -1;

		int32_t item = make_at ( node_kind::WITH_ITEM, item_at.line, item_at.column );

		code.nodes [ static_cast < size_t > ( item ) ].a = context;

		if ( accept_word ( W_AS ) ) {

			int32_t target = target_list ( );

			if ( target < 0 || !mark_target ( target, false ) )
				return -1;

			code.nodes [ static_cast < size_t > ( item ) ].b = target;

		}

		items.push ( item );

		if ( !accept_op ( op::COMMA ) )
			break;

	}

	int32_t body = block ( );

	if ( body < 0 )
		return -1;

	int32_t made = make_at ( node_kind::WITH, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].a = body;
	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( items );
	code.nodes [ static_cast < size_t > ( made ) ].count = items.count ( );

	return made;

}

bool python::parser::parameters ( base::list < param >& out, op closing, bool lambda ) {

	bool star_seen = false;
	bool default_seen = false;

	while ( !is_op ( closing ) ) {

		param made;

		if ( accept_op ( op::STAR ) ) {

			if ( star_seen )
				return fail ( L"SyntaxError: only one '*' is allowed" );

			star_seen = true;

			if ( is_op ( op::COMMA ) || is_op ( closing ) ) {

				if ( !accept_op ( op::COMMA ) )
					break;

				continue;

			}

			made.type = param_kind::STAR;

		} else if ( accept_op ( op::DOUBLE_STAR ) )
			made.type = param_kind::DOUBLE_STAR;
		else if ( accept_op ( op::SLASH ) ) {

			if ( !accept_op ( op::COMMA ) )
				break;

			continue;

		} else
			made.type = star_seen ? param_kind::KEYWORD_ONLY : param_kind::NORMAL;

		if ( !at_kind ( token_kind::NAME ) )
			return fail ( L"SyntaxError: expected a parameter name" );

		made.name = peek ( ).text;
		position++;

		for ( const param& known : out ) {

			if ( known.name == made.name )
				return fail ( L"SyntaxError: duplicate argument in function definition" );

		}

		if ( !lambda && accept_op ( op::COLON ) && test ( ) < 0 )
			return false;

		if ( accept_op ( op::ASSIGN ) ) {

			if ( made.type == param_kind::STAR || made.type == param_kind::DOUBLE_STAR )
				return fail ( L"SyntaxError: a starred parameter can't have a default" );

			made.fallback = test ( );

			if ( made.fallback < 0 )
				return false;

			if ( made.type == param_kind::NORMAL )
				default_seen = true;

		} else if ( made.type == param_kind::NORMAL && default_seen )
			return fail ( L"SyntaxError: non-default argument follows default argument" );

		bool last = made.type == param_kind::DOUBLE_STAR;

		out.push ( made );

		if ( !accept_op ( op::COMMA ) )
			break;

		if ( last && !is_op ( closing ) )
			return fail ( L"SyntaxError: '**' parameter must be last" );

	}

	return true;

}

int32_t python::parser::function ( int32_t name, bool lambda, int32_t line ) {

	int32_t index = code.functions.count ( );

	code.functions.emplace ( );
	code.functions [ static_cast < size_t > ( index ) ].name = name;
	code.functions [ static_cast < size_t > ( index ) ].lambda = lambda;
	code.functions [ static_cast < size_t > ( index ) ].line = line;

	base::list < param > given;

	if ( !lambda && !expect_op ( op::OPEN_PAREN, L"'('" ) )
		return -1;

	if ( !parameters ( given, lambda ? op::COLON : op::CLOSE_PAREN, lambda ) )
		return -1;

	if ( !lambda ) {

		if ( !expect_op ( op::CLOSE_PAREN, L"')'" ) )
			return -1;

		if ( accept_op ( op::ARROW ) && test ( ) < 0 )
			return -1;

	}

	int32_t scope = new_scope ( scope_kind::FUNCTION, index );
	function_def& def = code.functions [ static_cast < size_t > ( index ) ];

	def.first_param = code.params.count ( );
	def.params = given.count ( );
	def.scope = scope;

	for ( int32_t i = 0; i < given.count ( ); i++ ) {

		const param& item = given [ static_cast < size_t > ( i ) ];

		if ( item.type == param_kind::NORMAL )
			def.positional++;
		else if ( item.type == param_kind::STAR )
			def.star = i;
		else if ( item.type == param_kind::DOUBLE_STAR )
			def.double_star = i;

		code.params.push ( item );

	}

	scope_stack.push ( scope );
	function_stack.push ( index );

	int32_t body = -1;

	if ( lambda ) {

		const token at = peek ( );

		if ( !expect_op ( op::COLON, L"':'" ) )
			return -1;

		int32_t result = test ( );

		if ( result >= 0 ) {

			int32_t returned = make_at ( node_kind::RETURN, at.line, at.column );
			base::list < int32_t > statements;

			code.nodes [ static_cast < size_t > ( returned ) ].a = result;
			statements.push ( returned );
			body = make_at ( node_kind::BLOCK, at.line, at.column );
			code.nodes [ static_cast < size_t > ( body ) ].first = store_items ( statements );
			code.nodes [ static_cast < size_t > ( body ) ].count = 1;

		}

	} else
		body = block ( );

	scope_stack.pop ( );
	function_stack.pop ( );

	if ( body < 0 )
		return -1;

	code.functions [ static_cast < size_t > ( index ) ].body = body;

	return index;

}

int32_t python::parser::def_statement ( const base::list < int32_t >& decorators ) {

	const token at = peek ( );

	position++;

	if ( !at_kind ( token_kind::NAME ) ) {

		fail ( L"SyntaxError: expected a function name" );

		return -1;

	}

	const token name = peek ( );

	position++;

	int32_t index = function ( name.text, false, at.line );

	if ( index < 0 )
		return -1;

	int32_t target = name_target ( name.text, name.line, name.column );
	int32_t made = make_at ( node_kind::DEF, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].number = index;
	code.nodes [ static_cast < size_t > ( made ) ].d = target;
	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( decorators );
	code.nodes [ static_cast < size_t > ( made ) ].count = decorators.count ( );

	return made;

}

int32_t python::parser::class_statement ( const base::list < int32_t >& decorators ) {

	const token at = peek ( );

	position++;

	if ( !at_kind ( token_kind::NAME ) ) {

		fail ( L"SyntaxError: expected a class name" );

		return -1;

	}

	const token name = peek ( );
	int32_t base_class = -1;

	position++;

	if ( accept_op ( op::OPEN_PAREN ) ) {

		if ( !is_op ( op::CLOSE_PAREN ) ) {

			base_class = test ( );

			if ( base_class < 0 )
				return -1;

			if ( is_op ( op::COMMA ) && !( peek ( 1 ).type == token_kind::OPERATOR && peek ( 1 ).mark == op::CLOSE_PAREN ) ) {

				fail ( L"TypeError: only single inheritance is supported" );

				return -1;

			}

			accept_op ( op::COMMA );

		}

		if ( !expect_op ( op::CLOSE_PAREN, L"')'" ) )
			return -1;

	}

	int32_t scope = new_scope ( scope_kind::CLASS, -1 );

	scope_stack.push ( scope );
	function_stack.push ( -1 );

	int32_t body = block ( );

	scope_stack.pop ( );
	function_stack.pop ( );

	if ( body < 0 )
		return -1;

	int32_t target = name_target ( name.text, name.line, name.column );
	int32_t made = make_at ( node_kind::CLASS, at.line, at.column );
	node& item = code.nodes [ static_cast < size_t > ( made ) ];

	item.name = name.text;
	item.a = base_class;
	item.b = body;
	item.d = target;
	item.number = scope;
	item.first = store_items ( decorators );
	item.count = decorators.count ( );

	return made;

}

int32_t python::parser::test ( ) {

	if ( is_word ( W_LAMBDA ) )
		return lambda_expression ( );

	const token at = peek ( );
	int32_t body = or_test ( );

	if ( body < 0 || !is_word ( W_IF ) )
		return body;

	position++;

	int32_t condition = or_test ( );

	if ( condition < 0 )
		return -1;

	if ( !expect_word ( W_ELSE, L"'else'" ) )
		return -1;

	int32_t otherwise = test ( );

	if ( otherwise < 0 )
		return -1;

	int32_t made = make_at ( node_kind::IF_EXP, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].a = condition;
	code.nodes [ static_cast < size_t > ( made ) ].b = body;
	code.nodes [ static_cast < size_t > ( made ) ].c = otherwise;

	return made;

}

int32_t python::parser::lambda_expression ( ) {

	const token at = peek ( );

	position++;

	int32_t index = function ( W_LAMBDA_NAME, true, at.line );

	if ( index < 0 )
		return -1;

	int32_t made = make_at ( node_kind::LAMBDA, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].number = index;

	return made;

}

int32_t python::parser::or_test ( ) {

	int32_t left = and_test ( );

	while ( left >= 0 && is_word ( W_OR ) ) {

		const token at = peek ( );

		position++;

		int32_t right = and_test ( );

		if ( right < 0 )
			return -1;

		int32_t made = make_at ( node_kind::OR, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].a = left;
		code.nodes [ static_cast < size_t > ( made ) ].b = right;
		left = made;

	}

	return left;

}

int32_t python::parser::and_test ( ) {

	int32_t left = not_test ( );

	while ( left >= 0 && is_word ( W_AND ) ) {

		const token at = peek ( );

		position++;

		int32_t right = not_test ( );

		if ( right < 0 )
			return -1;

		int32_t made = make_at ( node_kind::AND, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].a = left;
		code.nodes [ static_cast < size_t > ( made ) ].b = right;
		left = made;

	}

	return left;

}

int32_t python::parser::not_test ( ) {

	if ( is_word ( W_NOT ) ) {

		const token at = peek ( );

		position++;

		int32_t inner = not_test ( );

		if ( inner < 0 )
			return -1;

		int32_t made = make_at ( node_kind::NOT, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].a = inner;

		return made;

	}

	return comparison ( );

}

int32_t python::parser::comparison ( ) {

	const token at = peek ( );
	int32_t first = binary_level ( 0 );

	if ( first < 0 )
		return -1;

	base::list < int32_t > operands;
	int64_t packed = 0;
	int32_t count = 0;

	operands.push ( first );

	for ( ;; ) {

		const token& next = peek ( );
		op mark = op::NONE;

		if ( next.type == token_kind::OPERATOR && ( next.mark == op::LESS || next.mark == op::GREATER || next.mark == op::LESS_EQUAL || next.mark == op::GREATER_EQUAL || next.mark == op::EQUAL || next.mark == op::NOT_EQUAL ) ) {

			mark = next.mark;
			position++;

		} else if ( is_word ( W_IN ) ) {

			mark = op::IN_OP;
			position++;

		} else if ( is_word ( W_NOT ) && peek ( 1 ).type == token_kind::NAME && peek ( 1 ).text == W_IN ) {

			mark = op::NOT_IN;
			position += 2;

		} else if ( is_word ( W_IS ) ) {

			position++;
			mark = accept_word ( W_NOT ) ? op::IS_NOT : op::IS;

		} else
			break;

		if ( count >= 8 ) {

			fail ( L"SyntaxError: too many chained comparisons" );

			return -1;

		}

		int32_t right = binary_level ( 0 );

		if ( right < 0 )
			return -1;

		packed |= static_cast < int64_t > ( mark ) << ( count * 8 );
		count++;
		operands.push ( right );

	}

	if ( count == 0 )
		return first;

	int32_t made = make_at ( node_kind::COMPARE, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].number = packed;
	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( operands );
	code.nodes [ static_cast < size_t > ( made ) ].count = operands.count ( );

	return made;

}

int32_t python::parser::binary_level ( int32_t level ) {

	if ( level > 5 )
		return factor ( );

	int32_t left = binary_level ( level + 1 );

	while ( left >= 0 ) {

		const token& next = peek ( );

		if ( next.type != token_kind::OPERATOR )
			break;

		op mark = next.mark;
		bool match = false;

		switch ( level ) {

			case 0:
				match = mark == op::PIPE;
				break;

			case 1:
				match = mark == op::CARET;
				break;

			case 2:
				match = mark == op::AMPERSAND;
				break;

			case 3:
				match = mark == op::SHIFT_LEFT || mark == op::SHIFT_RIGHT;
				break;

			case 4:
				match = mark == op::PLUS || mark == op::MINUS;
				break;

			default:
				match = mark == op::STAR || mark == op::SLASH || mark == op::DOUBLE_SLASH || mark == op::PERCENT || mark == op::AT;
				break;

		}

		if ( !match )
			break;

		int32_t line = next.line;
		int32_t column = next.column;

		position++;

		int32_t right = binary_level ( level + 1 );

		if ( right < 0 )
			return -1;

		int32_t made = make_at ( node_kind::BINARY, line, column );

		code.nodes [ static_cast < size_t > ( made ) ].mark = mark;
		code.nodes [ static_cast < size_t > ( made ) ].a = left;
		code.nodes [ static_cast < size_t > ( made ) ].b = right;
		left = made;

	}

	return left;

}

int32_t python::parser::factor ( ) {

	const token& next = peek ( );

	if ( next.type == token_kind::OPERATOR && ( next.mark == op::MINUS || next.mark == op::PLUS || next.mark == op::TILDE ) ) {

		op mark = next.mark;
		int32_t line = next.line;
		int32_t column = next.column;

		position++;

		int32_t inner = factor ( );

		if ( inner < 0 )
			return -1;

		const node& operand = code.nodes [ static_cast < size_t > ( inner ) ];

		if ( mark == op::MINUS && operand.type == node_kind::CONSTANT ) {

			const value& known = code.constants [ static_cast < size_t > ( operand.number ) ];

			if ( known.tag == kind::INT && known.number != static_cast < int64_t > ( 0x8000000000000000ull ) ) {

				int32_t folded = constant_node ( value::integer ( -known.number ), line, column );

				return folded;

			}

			if ( known.tag == kind::FLOAT )
				return constant_node ( value::real ( -known.decimal ), line, column );

		}

		int32_t made = make_at ( node_kind::UNARY, line, column );

		code.nodes [ static_cast < size_t > ( made ) ].mark = mark;
		code.nodes [ static_cast < size_t > ( made ) ].a = inner;

		return made;

	}

	return power ( );

}

int32_t python::parser::power ( ) {

	int32_t left = postfix ( );

	if ( left < 0 || !is_op ( op::DOUBLE_STAR ) )
		return left;

	const token at = peek ( );

	position++;

	int32_t right = factor ( );

	if ( right < 0 )
		return -1;

	int32_t made = make_at ( node_kind::BINARY, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].mark = op::DOUBLE_STAR;
	code.nodes [ static_cast < size_t > ( made ) ].a = left;
	code.nodes [ static_cast < size_t > ( made ) ].b = right;

	return made;

}

int32_t python::parser::postfix ( ) {

	int32_t left = atom ( );

	while ( left >= 0 ) {

		const token at = peek ( );

		if ( accept_op ( op::OPEN_PAREN ) )
			left = call ( left );
		else if ( accept_op ( op::OPEN_BRACKET ) ) {

			int32_t index = subscript_list ( );

			if ( index < 0 || !expect_op ( op::CLOSE_BRACKET, L"']'" ) )
				return -1;

			int32_t made = make_at ( node_kind::SUBSCRIPT, at.line, at.column );

			code.nodes [ static_cast < size_t > ( made ) ].a = left;
			code.nodes [ static_cast < size_t > ( made ) ].b = index;
			left = made;

		} else if ( accept_op ( op::DOT ) ) {

			if ( !at_kind ( token_kind::NAME ) ) {

				fail ( L"SyntaxError: expected an attribute name" );

				return -1;

			}

			int32_t made = make_at ( node_kind::ATTRIBUTE, at.line, at.column );

			code.nodes [ static_cast < size_t > ( made ) ].a = left;
			code.nodes [ static_cast < size_t > ( made ) ].name = peek ( ).text;
			position++;
			left = made;

		} else
			break;

	}

	return left;

}

int32_t python::parser::call ( int32_t callee ) {

	const token at = peek ( );
	base::list < int32_t > args;
	bool keywords = false;

	while ( !is_op ( op::CLOSE_PAREN ) ) {

		const token arg_at = peek ( );

		if ( accept_op ( op::STAR ) ) {

			int32_t inner = test ( );

			if ( inner < 0 )
				return -1;

			int32_t made = make_at ( node_kind::STAR, arg_at.line, arg_at.column );

			code.nodes [ static_cast < size_t > ( made ) ].a = inner;
			args.push ( made );

		} else if ( accept_op ( op::DOUBLE_STAR ) ) {

			int32_t inner = test ( );

			if ( inner < 0 )
				return -1;

			int32_t made = make_at ( node_kind::DOUBLE_STAR, arg_at.line, arg_at.column );

			code.nodes [ static_cast < size_t > ( made ) ].a = inner;
			args.push ( made );
			keywords = true;

		} else if ( arg_at.type == token_kind::NAME && peek ( 1 ).type == token_kind::OPERATOR && peek ( 1 ).mark == op::ASSIGN ) {

			position += 2;

			int32_t inner = test ( );

			if ( inner < 0 )
				return -1;

			int32_t made = make_at ( node_kind::KEYWORD, arg_at.line, arg_at.column );

			code.nodes [ static_cast < size_t > ( made ) ].name = arg_at.text;
			code.nodes [ static_cast < size_t > ( made ) ].a = inner;
			args.push ( made );
			keywords = true;

		} else {

			if ( keywords ) {

				fail ( L"SyntaxError: positional argument follows keyword argument" );

				return -1;

			}

			int32_t inner = test ( );

			if ( inner < 0 )
				return -1;

			if ( is_word ( W_FOR ) ) {

				inner = generator_expression ( inner, arg_at.line, arg_at.column );

				if ( inner < 0 )
					return -1;

			}

			args.push ( inner );

		}

		if ( !accept_op ( op::COMMA ) )
			break;

	}

	if ( !expect_op ( op::CLOSE_PAREN, L"')'" ) )
		return -1;

	int32_t made = make_at ( node_kind::CALL, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].a = callee;
	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( args );
	code.nodes [ static_cast < size_t > ( made ) ].count = args.count ( );

	return made;

}

int32_t python::parser::subscript_item ( ) {

	const token at = peek ( );
	int32_t lower = -1;

	if ( !is_op ( op::COLON ) ) {

		lower = test ( );

		if ( lower < 0 || !is_op ( op::COLON ) )
			return lower;

	}

	position++;

	int32_t upper = -1;
	int32_t step = -1;

	if ( !is_op ( op::COLON ) && !is_op ( op::CLOSE_BRACKET ) && !is_op ( op::COMMA ) ) {

		upper = test ( );

		if ( upper < 0 )
			return -1;

	}

	if ( accept_op ( op::COLON ) && !is_op ( op::CLOSE_BRACKET ) && !is_op ( op::COMMA ) ) {

		step = test ( );

		if ( step < 0 )
			return -1;

	}

	int32_t made = make_at ( node_kind::SLICE, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].a = lower;
	code.nodes [ static_cast < size_t > ( made ) ].b = upper;
	code.nodes [ static_cast < size_t > ( made ) ].c = step;

	return made;

}

int32_t python::parser::subscript_list ( ) {

	const token at = peek ( );
	int32_t first = subscript_item ( );

	if ( first < 0 || !is_op ( op::COMMA ) )
		return first;

	base::list < int32_t > parts;

	parts.push ( first );

	while ( accept_op ( op::COMMA ) && !is_op ( op::CLOSE_BRACKET ) ) {

		int32_t part = subscript_item ( );

		if ( part < 0 )
			return -1;

		parts.push ( part );

	}

	int32_t made = make_at ( node_kind::TUPLE, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( parts );
	code.nodes [ static_cast < size_t > ( made ) ].count = parts.count ( );

	return made;

}

int32_t python::parser::star_or_test ( ) {

	const token at = peek ( );

	if ( accept_op ( op::STAR ) ) {

		int32_t inner = binary_level ( 0 );

		if ( inner < 0 )
			return -1;

		int32_t made = make_at ( node_kind::STAR, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].a = inner;

		return made;

	}

	return test ( );

}

int32_t python::parser::testlist_star ( ) {

	const token at = peek ( );
	int32_t first = star_or_test ( );

	if ( first < 0 || !is_op ( op::COMMA ) )
		return first;

	base::list < int32_t > parts;

	parts.push ( first );

	while ( accept_op ( op::COMMA ) ) {

		const token& next = peek ( );

		if ( next.type == token_kind::NEWLINE || next.type == token_kind::END || ( next.type == token_kind::OPERATOR && ( next.mark == op::ASSIGN || next.mark == op::CLOSE_PAREN || next.mark == op::CLOSE_BRACKET || next.mark == op::CLOSE_BRACE || next.mark == op::COLON || next.mark == op::SEMICOLON || augmented_operator ( next.mark ) != op::NONE ) ) )
			break;

		int32_t part = star_or_test ( );

		if ( part < 0 )
			return -1;

		parts.push ( part );

	}

	int32_t made = make_at ( node_kind::TUPLE, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( parts );
	code.nodes [ static_cast < size_t > ( made ) ].count = parts.count ( );

	return made;

}

int32_t python::parser::testlist ( ) {

	return testlist_star ( );

}

int32_t python::parser::target_list ( ) {

	const token at = peek ( );
	base::list < int32_t > parts;

	for ( ;; ) {

		const token part_at = peek ( );
		int32_t part = -1;

		if ( accept_op ( op::STAR ) ) {

			int32_t inner = binary_level ( 0 );

			if ( inner < 0 )
				return -1;

			part = make_at ( node_kind::STAR, part_at.line, part_at.column );
			code.nodes [ static_cast < size_t > ( part ) ].a = inner;

		} else {

			part = binary_level ( 0 );

			if ( part < 0 )
				return -1;

		}

		parts.push ( part );

		if ( !is_op ( op::COMMA ) )
			break;

		position++;

		if ( is_word ( W_IN ) || is_op ( op::ASSIGN ) || is_op ( op::COLON ) )
			break;

	}

	if ( parts.count ( ) == 1 && !( peek ( -1 ).type == token_kind::OPERATOR && peek ( -1 ).mark == op::COMMA ) )
		return parts [ 0 ];

	int32_t made = make_at ( node_kind::TUPLE, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( parts );
	code.nodes [ static_cast < size_t > ( made ) ].count = parts.count ( );

	return made;

}

bool python::parser::comprehension_clauses ( base::list < int32_t >& fors ) {

	while ( is_word ( W_FOR ) ) {

		const token at = peek ( );

		position++;

		int32_t target = target_list ( );

		if ( target < 0 || !mark_target ( target, false ) )
			return false;

		if ( !expect_word ( W_IN, L"'in'" ) )
			return false;

		int32_t source = or_test ( );

		if ( source < 0 )
			return false;

		base::list < int32_t > conditions;

		while ( accept_word ( W_IF ) ) {

			int32_t condition = or_test ( );

			if ( condition < 0 )
				return false;

			conditions.push ( condition );

		}

		int32_t made = make_at ( node_kind::COMP_FOR, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].a = target;
		code.nodes [ static_cast < size_t > ( made ) ].b = source;
		code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( conditions );
		code.nodes [ static_cast < size_t > ( made ) ].count = conditions.count ( );
		fors.push ( made );

	}

	return true;

}

int32_t python::parser::comprehension ( node_kind type, int32_t element, int32_t second, int32_t line, int32_t column ) {

	base::list < int32_t > fors;

	if ( !comprehension_clauses ( fors ) )
		return -1;

	int32_t scope = new_scope ( scope_kind::COMPREHENSION, -1 );
	int32_t made = make_at ( type, line, column );
	node& item = code.nodes [ static_cast < size_t > ( made ) ];

	item.a = element;
	item.b = second;
	item.number = scope;
	item.first = store_items ( fors );
	item.count = fors.count ( );

	return made;

}

int32_t python::parser::generator_expression ( int32_t element, int32_t line, int32_t column ) {

	base::list < int32_t > fors;

	if ( !comprehension_clauses ( fors ) )
		return -1;

	int32_t index = code.functions.count ( );

	code.functions.emplace ( );

	int32_t scope = new_scope ( scope_kind::FUNCTION, index );
	param source;

	source.name = W_DOT_ZERO;

	function_def& def = code.functions [ static_cast < size_t > ( index ) ];

	def.name = W_GENEXPR_NAME;
	def.first_param = code.params.count ( );
	def.params = 1;
	def.positional = 1;
	def.scope = scope;
	def.generator = true;
	def.line = line;
	code.params.push ( source );

	auto wrap_block = [ & ] ( int32_t inner ) {

		base::list < int32_t > statements;

		statements.push ( inner );

		int32_t made = make_at ( node_kind::BLOCK, line, column );

		code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( statements );
		code.nodes [ static_cast < size_t > ( made ) ].count = 1;

		return made;

	};

	int32_t inner = make_at ( node_kind::YIELD_STMT, line, column );

	code.nodes [ static_cast < size_t > ( inner ) ].a = element;

	for ( int32_t k = fors.count ( ) - 1; k >= 0; k-- ) {

		const node clause = code.nodes [ static_cast < size_t > ( fors [ static_cast < size_t > ( k ) ] ) ];

		for ( int32_t c = clause.count - 1; c >= 0; c-- ) {

			int32_t body = wrap_block ( inner );
			int32_t test_node = make_at ( node_kind::IF, line, column );

			code.nodes [ static_cast < size_t > ( test_node ) ].a = code.items [ static_cast < size_t > ( clause.first + c ) ];
			code.nodes [ static_cast < size_t > ( test_node ) ].b = body;
			inner = test_node;

		}

		int32_t source_node = clause.b;

		if ( k == 0 ) {

			source_node = make_at ( node_kind::NAME, line, column );
			code.nodes [ static_cast < size_t > ( source_node ) ].name = W_DOT_ZERO;

		}

		int32_t body = wrap_block ( inner );
		int32_t loop = make_at ( node_kind::FOR, line, column );

		code.nodes [ static_cast < size_t > ( loop ) ].a = clause.a;
		code.nodes [ static_cast < size_t > ( loop ) ].b = source_node;
		code.nodes [ static_cast < size_t > ( loop ) ].c = body;
		inner = loop;

	}

	code.functions [ static_cast < size_t > ( index ) ].body = wrap_block ( inner );

	int32_t made = make_at ( node_kind::GEN_EXP, line, column );

	code.nodes [ static_cast < size_t > ( made ) ].number = index;
	code.nodes [ static_cast < size_t > ( made ) ].a = code.nodes [ static_cast < size_t > ( fors [ 0 ] ) ].b;

	return made;

}

int32_t python::parser::atom ( ) {

	const token at = peek ( );

	switch ( at.type ) {

		case token_kind::NAME: {

			if ( at.text == W_NONE || at.text == W_TRUE || at.text == W_FALSE ) {

				position++;

				return constant_node ( at.text == W_NONE ? value::none ( ) : value::boolean ( at.text == W_TRUE ), at.line, at.column );

			}

			if ( is_keyword ( at.text ) ) {

				if ( at.text == W_YIELD )
					fail ( L"SyntaxError: 'yield' is only supported as a statement or the right side of an assignment" );
				else
					fail ( L"SyntaxError: invalid syntax" );

				return -1;

			}

			position++;

			int32_t made = make_at ( node_kind::NAME, at.line, at.column );

			code.nodes [ static_cast < size_t > ( made ) ].name = at.text;

			return made;

		}

		case token_kind::NUMBER: {

			position++;

			int32_t made = make_at ( node_kind::CONSTANT, at.line, at.column );

			code.nodes [ static_cast < size_t > ( made ) ].number = at.text;

			return made;

		}

		case token_kind::STRING:
			return strings ( );

		case token_kind::OPERATOR:
			break;

		default:
			fail ( L"SyntaxError: invalid syntax" );
			return -1;

	}

	if ( accept_op ( op::ELLIPSIS ) )
		return constant_node ( value::none ( ), at.line, at.column );

	if ( accept_op ( op::OPEN_PAREN ) ) {

		if ( accept_op ( op::CLOSE_PAREN ) )
			return make_at ( node_kind::TUPLE, at.line, at.column );

		int32_t first = star_or_test ( );

		if ( first < 0 )
			return -1;

		if ( is_word ( W_FOR ) ) {

			int32_t made = generator_expression ( first, at.line, at.column );

			if ( made < 0 || !expect_op ( op::CLOSE_PAREN, L"')'" ) )
				return -1;

			return made;

		}

		if ( !is_op ( op::COMMA ) ) {

			if ( !expect_op ( op::CLOSE_PAREN, L"')'" ) )
				return -1;

			code.nodes [ static_cast < size_t > ( first ) ].flags |= NODE_PARENS;

			return first;

		}

		base::list < int32_t > parts;

		parts.push ( first );

		while ( accept_op ( op::COMMA ) && !is_op ( op::CLOSE_PAREN ) ) {

			int32_t part = star_or_test ( );

			if ( part < 0 )
				return -1;

			parts.push ( part );

		}

		if ( !expect_op ( op::CLOSE_PAREN, L"')'" ) )
			return -1;

		int32_t made = make_at ( node_kind::TUPLE, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( parts );
		code.nodes [ static_cast < size_t > ( made ) ].count = parts.count ( );

		return made;

	}

	if ( accept_op ( op::OPEN_BRACKET ) ) {

		base::list < int32_t > parts;

		if ( !is_op ( op::CLOSE_BRACKET ) ) {

			int32_t first = star_or_test ( );

			if ( first < 0 )
				return -1;

			if ( is_word ( W_FOR ) ) {

				int32_t made = comprehension ( node_kind::LIST_COMP, first, -1, at.line, at.column );

				if ( made < 0 || !expect_op ( op::CLOSE_BRACKET, L"']'" ) )
					return -1;

				return made;

			}

			parts.push ( first );

			while ( accept_op ( op::COMMA ) && !is_op ( op::CLOSE_BRACKET ) ) {

				int32_t part = star_or_test ( );

				if ( part < 0 )
					return -1;

				parts.push ( part );

			}

		}

		if ( !expect_op ( op::CLOSE_BRACKET, L"']'" ) )
			return -1;

		int32_t made = make_at ( node_kind::LIST, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( parts );
		code.nodes [ static_cast < size_t > ( made ) ].count = parts.count ( );

		return made;

	}

	if ( accept_op ( op::OPEN_BRACE ) ) {

		base::list < int32_t > parts;

		if ( accept_op ( op::CLOSE_BRACE ) )
			return make_at ( node_kind::DICT, at.line, at.column );

		bool dict = false;
		bool first_entry = true;

		for ( ;; ) {

			if ( accept_op ( op::DOUBLE_STAR ) ) {

				int32_t inner = binary_level ( 0 );

				if ( inner < 0 )
					return -1;

				if ( !first_entry && !dict ) {

					fail ( L"SyntaxError: invalid syntax" );

					return -1;

				}

				dict = true;
				parts.push ( -1 );
				parts.push ( inner );

			} else {

				int32_t key = star_or_test ( );

				if ( key < 0 )
					return -1;

				if ( first_entry )
					dict = is_op ( op::COLON );

				if ( dict ) {

					if ( !expect_op ( op::COLON, L"':'" ) )
						return -1;

					int32_t item = test ( );

					if ( item < 0 )
						return -1;

					if ( first_entry && is_word ( W_FOR ) ) {

						int32_t made = comprehension ( node_kind::DICT_COMP, key, item, at.line, at.column );

						if ( made < 0 || !expect_op ( op::CLOSE_BRACE, L"'}'" ) )
							return -1;

						return made;

					}

					parts.push ( key );
					parts.push ( item );

				} else {

					if ( first_entry && is_word ( W_FOR ) ) {

						int32_t made = comprehension ( node_kind::SET_COMP, key, -1, at.line, at.column );

						if ( made < 0 || !expect_op ( op::CLOSE_BRACE, L"'}'" ) )
							return -1;

						return made;

					}

					parts.push ( key );

				}

			}

			first_entry = false;

			if ( !accept_op ( op::COMMA ) || is_op ( op::CLOSE_BRACE ) )
				break;

		}

		if ( !expect_op ( op::CLOSE_BRACE, L"'}'" ) )
			return -1;

		int32_t made = make_at ( dict ? node_kind::DICT : node_kind::SET, at.line, at.column );

		code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( parts );
		code.nodes [ static_cast < size_t > ( made ) ].count = parts.count ( );

		return made;

	}

	fail ( L"SyntaxError: invalid syntax" );

	return -1;

}

int32_t python::parser::strings ( ) {

	const token at = peek ( );
	bool formatted = false;
	bool bytes = ( at.flags & STRING_BYTES ) != 0;
	int32_t start = position;

	while ( at_kind ( token_kind::STRING ) ) {

		const token& part = peek ( );

		if ( ( ( part.flags & STRING_BYTES ) != 0 ) != bytes ) {

			fail ( L"SyntaxError: cannot mix bytes and nonbytes literals" );

			return -1;

		}

		formatted = formatted || ( part.flags & STRING_FORMAT );
		position++;

	}

	int32_t end = position;

	if ( bytes ) {

		bytes_object* made = new_bytes ( *code.memory );

		for ( int32_t i = start; i < end; i++ ) {

			const bytes_object* part = as_bytes ( code.constants [ static_cast < size_t > ( ( *tokens ) [ static_cast < size_t > ( i ) ].text ) ] );

			for ( uint8_t b : part->data )
				made->data.push ( b );

		}

		return constant_node ( value::adopt ( made ), at.line, at.column );

	}

	if ( !formatted ) {

		if ( end - start == 1 ) {

			int32_t made = make_at ( node_kind::CONSTANT, at.line, at.column );

			code.nodes [ static_cast < size_t > ( made ) ].number = at.text;

			return made;

		}

		base::list < wchar_t > joined;

		for ( int32_t i = start; i < end; i++ ) {

			const str_object* part = as_str ( code.constants [ static_cast < size_t > ( ( *tokens ) [ static_cast < size_t > ( i ) ].text ) ] );

			for ( int32_t k = 0; k < part->size ( ); k++ )
				joined.push ( part->chars [ static_cast < size_t > ( k ) ] );

		}

		return constant_node ( value::adopt ( new_str ( *code.memory, joined.data ( ), joined.count ( ) ) ), at.line, at.column );

	}

	base::list < int32_t > parts;

	for ( int32_t i = start; i < end; i++ ) {

		const token part = ( *tokens ) [ static_cast < size_t > ( i ) ];

		if ( !( part.flags & STRING_FORMAT ) ) {

			parts.push ( make_at ( node_kind::CONSTANT, part.line, part.column ) );
			code.nodes [ static_cast < size_t > ( parts.back ( ) ) ].number = part.text;

			continue;

		}

		value body = code.constants [ static_cast < size_t > ( part.text ) ];
		const str_object* text = as_str ( body );

		if ( !format_parts ( text->text ( ), text->size ( ), ( part.flags & STRING_RAW ) != 0, part.line, part.column, parts ) )
			return -1;

	}

	int32_t made = make_at ( node_kind::FSTRING, at.line, at.column );

	code.nodes [ static_cast < size_t > ( made ) ].first = store_items ( parts );
	code.nodes [ static_cast < size_t > ( made ) ].count = parts.count ( );

	return made;

}

bool python::parser::format_parts ( const wchar_t* text, int32_t length, bool raw, int32_t line, int32_t column, base::list < int32_t >& parts ) {

	base::list < wchar_t > literal;

	auto flush = [ & ] ( ) {

		if ( literal.empty ( ) )
			return true;

		base::list < wchar_t > clean;

		if ( raw )
			clean = literal;
		else if ( !unescape ( literal.data ( ), literal.count ( ), false, clean ) )
			return set_problem ( error, line, column, L"SyntaxError: invalid escape in f-string" );

		parts.push ( constant_node ( value::adopt ( new_str ( *code.memory, clean.data ( ), clean.count ( ) ) ), line, column ) );
		literal.clear ( );

		return true;

	};

	int32_t i = 0;

	while ( i < length ) {

		wchar_t c = text [ i ];

		if ( c == L'{' && i + 1 < length && text [ i + 1 ] == L'{' ) {

			literal.push ( L'{' );
			i += 2;

			continue;

		}

		if ( c == L'}' ) {

			if ( i + 1 < length && text [ i + 1 ] == L'}' ) {

				literal.push ( L'}' );
				i += 2;

				continue;

			}

			return set_problem ( error, line, column, L"SyntaxError: f-string: single '}' is not allowed" );

		}

		if ( c != L'{' ) {

			if ( c == L'\\' && i + 1 < length && !raw ) {

				literal.push ( c );
				literal.push ( text [ i + 1 ] );
				i += 2;

				continue;

			}

			literal.push ( c );
			i++;

			continue;

		}

		if ( !flush ( ) )
			return false;

		int32_t start = ++i;
		int32_t depth = 0;
		wchar_t quote = 0;

		while ( i < length ) {

			wchar_t d = text [ i ];

			if ( quote ) {

				if ( d == quote )
					quote = 0;

				i++;

				continue;

			}

			if ( d == L'\'' || d == L'"' )
				quote = d;
			else if ( d == L'(' || d == L'[' || d == L'{' )
				depth++;
			else if ( d == L')' || d == L']' || ( d == L'}' && depth > 0 ) )
				depth--;
			else if ( depth == 0 && ( d == L'}' || d == L':' || ( d == L'!' && i + 1 < length && text [ i + 1 ] != L'=' ) ) )
				break;

			i++;

		}

		if ( i >= length )
			return set_problem ( error, line, column, L"SyntaxError: f-string: expecting '}'" );

		int32_t expression = format_expression ( text + start, i - start, line, column );

		if ( expression < 0 )
			return false;

		int32_t made = make_at ( node_kind::FORMATTED, line, column );

		code.nodes [ static_cast < size_t > ( made ) ].a = expression;

		if ( text [ i ] == L'!' ) {

			if ( i + 1 >= length || ( text [ i + 1 ] != L'r' && text [ i + 1 ] != L's' && text [ i + 1 ] != L'a' ) )
				return set_problem ( error, line, column, L"SyntaxError: f-string: invalid conversion character" );

			code.nodes [ static_cast < size_t > ( made ) ].number = text [ i + 1 ];
			i += 2;

		}

		if ( i < length && text [ i ] == L':' ) {

			int32_t spec_start = ++i;
			int32_t nest = 0;

			while ( i < length && ( text [ i ] != L'}' || nest > 0 ) ) {

				if ( text [ i ] == L'{' )
					nest++;
				else if ( text [ i ] == L'}' )
					nest--;

				i++;

			}

			base::list < int32_t > spec_parts;

			if ( !format_parts ( text + spec_start, i - spec_start, raw, line, column, spec_parts ) )
				return false;

			int32_t spec = make_at ( node_kind::FSTRING, line, column );

			code.nodes [ static_cast < size_t > ( spec ) ].first = store_items ( spec_parts );
			code.nodes [ static_cast < size_t > ( spec ) ].count = spec_parts.count ( );
			code.nodes [ static_cast < size_t > ( made ) ].b = spec;

		}

		if ( i >= length || text [ i ] != L'}' )
			return set_problem ( error, line, column, L"SyntaxError: f-string: expecting '}'" );

		i++;
		parts.push ( made );

	}

	return flush ( );

}

int32_t python::parser::format_expression ( const wchar_t* text, int32_t length, int32_t line, int32_t column ) {

	base::list < wchar_t > wrapped;

	wrapped.push ( L'(' );

	for ( int32_t i = 0; i < length; i++ )
		wrapped.push ( text [ i ] );

	wrapped.push ( L')' );
	wrapped.push ( 0 );

	base::list < token > inner;
	lexer scan ( code, error );

	if ( !scan.run ( wrapped.data ( ), inner ) ) {

		error.line = line;

		return -1;

	}

	for ( token& item : inner ) {

		item.line = line;
		item.column = column;

	}

	const base::list < token >* saved = tokens;
	int32_t saved_position = position;

	tokens = &inner;
	position = 0;

	int32_t result = testlist_star ( );

	if ( result >= 0 && !at_kind ( token_kind::NEWLINE ) && !at_kind ( token_kind::END ) ) {

		fail ( L"SyntaxError: f-string: invalid expression" );
		result = -1;

	}

	tokens = saved;
	position = saved_position;

	return result;

}
