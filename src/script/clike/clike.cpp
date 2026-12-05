#include "script/clike/clike.h"
#include "script/parser/parser.h"
#include "base/strings/strings.h"

const script::c_type_word script::c_type_words [ c_type_word_count ] = {

	{ L"void", 1, false }, { L"char", 1, false }, { L"short", 2, false }, { L"int", 4, false },
	{ L"long", 8, false }, { L"float", 4, false }, { L"double", 8, false }, { L"signed", 4, false },
	{ L"unsigned", 4, true }, { L"bool", 1, true }, { L"_Bool", 1, true }, { L"const", 0, false },
	{ L"volatile", 0, false }, { L"register", 0, false }, { L"auto", 0, false }, { L"size_t", 8, true },
	{ L"ssize_t", 8, false }, { L"ptrdiff_t", 8, false }, { L"intptr_t", 8, false }, { L"uintptr_t", 8, true },
	{ L"int8_t", 1, false }, { L"uint8_t", 1, true }, { L"int16_t", 2, false }, { L"uint16_t", 2, true },
	{ L"int32_t", 4, false }, { L"uint32_t", 4, true }, { L"int64_t", 8, false }, { L"uint64_t", 8, true },
	{ L"BYTE", 1, true }, { L"WORD", 2, true }, { L"DWORD", 4, true }, { L"QWORD", 8, true },
	{ L"BOOL", 4, false }, { L"UINT", 4, true }, { L"ULONG", 4, true }, { L"LONG", 4, false },
	{ L"ULONGLONG", 8, true }, { L"LONGLONG", 8, false }, { L"ea_t", 8, true }, { L"wchar_t", 2, true },
	{ L"char16_t", 2, true }, { L"char32_t", 4, true }, { L"extern", 0, false }, { L"inline", 0, false },

};

const script::c_type_word* script::find_c_type_word ( const wchar_t* name ) {

	for ( const c_type_word& item : c_type_words ) {

		if ( base::same_text ( item.name, name ) )
			return &item;

	}

	return nullptr;

}

bool script::engine::c_type_at ( int32_t ahead ) const {

	const token& item = peek ( ahead );

	return item.type == token_kind::NAME && find_c_type_word ( texts [ static_cast < size_t > ( item.text ) ].data ( ) ) != nullptr;

}

int32_t script::engine::c_type_end ( int32_t ahead ) const {

	while ( c_type_at ( ahead ) )
		ahead++;

	while ( peek ( ahead ).type == token_kind::SYMBOL && peek ( ahead ).mark == symbol::STAR )
		ahead++;

	return ahead;

}

bool script::engine::c_declaration_ahead ( ) const {

	if ( !c_type_at ( 0 ) )
		return false;

	int32_t end = c_type_end ( 0 );
	const token& name = peek ( end );

	if ( name.type != token_kind::NAME || c_type_at ( end ) )
		return false;

	const token& after = peek ( end + 1 );

	return !( after.type == token_kind::SYMBOL && after.mark == symbol::OPEN_PAREN );

}

bool script::engine::c_function_ahead ( ) const {

	if ( !c_type_at ( 0 ) )
		return false;

	int32_t end = c_type_end ( 0 );
	const token& name = peek ( end );
	const token& after = peek ( end + 1 );

	return name.type == token_kind::NAME && !c_type_at ( end ) && after.type == token_kind::SYMBOL && after.mark == symbol::OPEN_PAREN;

}

bool script::engine::c_cast_ahead ( int32_t& length ) const {

	if ( !is ( symbol::OPEN_PAREN ) || !c_type_at ( 1 ) )
		return false;

	int32_t end = c_type_end ( 1 );
	const token& close = peek ( end );

	if ( close.type != token_kind::SYMBOL || close.mark != symbol::CLOSE_PAREN )
		return false;

	const token& next = peek ( end + 1 );
	bool operand = next.type == token_kind::NAME || next.type == token_kind::NUMBER || next.type == token_kind::TEXT || ( next.type == token_kind::SYMBOL && ( next.mark == symbol::OPEN_PAREN || next.mark == symbol::MINUS || next.mark == symbol::TILDE || next.mark == symbol::BANG || next.mark == symbol::OPEN_BRACKET ) );

	if ( !operand )
		return false;

	length = end + 1;

	return true;

}

int64_t script::engine::c_type_size ( int32_t start, int32_t end ) const {

	int64_t size = 0;
	bool shorter = false;
	bool smallest = false;

	for ( int32_t i = start; i < end; i++ ) {

		const token& item = peek ( i - position );

		if ( item.type == token_kind::SYMBOL && item.mark == symbol::STAR )
			return 8;

		if ( item.type != token_kind::NAME )
			continue;

		const c_type_word* word = find_c_type_word ( texts [ static_cast < size_t > ( item.text ) ].data ( ) );

		if ( !word )
			continue;

		shorter = shorter || base::same_text ( word->name, L"short" );
		smallest = smallest || base::same_text ( word->name, L"char" );

		if ( word->size > size )
			size = word->size;

	}

	if ( smallest )
		return 1;

	if ( shorter )
		return 2;

	return size ? size : 4;

}

int32_t script::engine::parse_c_initializer ( ) {

	if ( !is ( symbol::OPEN_BRACE ) )
		return parse_assignment ( );

	int32_t made = make ( node_kind::LIST );
	base::list < int32_t > children;

	position++;

	while ( !is ( symbol::CLOSE_BRACE ) ) {

		int32_t item = parse_c_initializer ( );

		if ( item < 0 )
			return -1;

		children.push ( item );

		if ( !accept ( symbol::COMMA ) )
			break;

	}

	if ( !expect ( symbol::CLOSE_BRACE, L"} after the initializer list" ) )
		return -1;

	nodes [ static_cast < size_t > ( made ) ].first = items.count ( );
	nodes [ static_cast < size_t > ( made ) ].count = children.count ( );

	for ( int32_t child : children )
		items.push ( child );

	return made;

}

int32_t script::engine::parse_c_declaration ( ) {

	int32_t group = make ( node_kind::VAR );
	base::list < int32_t > children;

	while ( c_type_at ( 0 ) )
		position++;

	do {

		while ( accept ( symbol::STAR ) ) {

		}

		if ( peek ( ).type != token_kind::NAME || reserved_word ( texts [ static_cast < size_t > ( peek ( ).text ) ].data ( ) ) || c_type_at ( 0 ) ) {

			parse_error ( L"Expected a variable name in the declaration." );

			return -1;

		}

		int32_t item = make ( node_kind::NAME );

		nodes [ static_cast < size_t > ( item ) ].text = peek ( ).text;
		position++;

		int32_t length = -1;

		if ( accept ( symbol::OPEN_BRACKET ) ) {

			if ( !is ( symbol::CLOSE_BRACKET ) ) {

				length = parse_expression ( );

				if ( length < 0 )
					return -1;

			}

			if ( !expect ( symbol::CLOSE_BRACKET, L"] after the array length" ) )
				return -1;

		}

		if ( accept ( symbol::ASSIGN ) ) {

			int32_t start = parse_c_initializer ( );

			if ( start < 0 )
				return -1;

			nodes [ static_cast < size_t > ( item ) ].a = start;

		} else if ( length >= 0 ) {

			int32_t call = make ( node_kind::CALL );

			nodes [ static_cast < size_t > ( call ) ].text = intern ( L"array", 5 );
			nodes [ static_cast < size_t > ( call ) ].first = items.count ( );
			nodes [ static_cast < size_t > ( call ) ].count = 1;
			items.push ( length );
			nodes [ static_cast < size_t > ( item ) ].a = call;

		}

		children.push ( item );

	} while ( accept ( symbol::COMMA ) );

	nodes [ static_cast < size_t > ( group ) ].first = items.count ( );
	nodes [ static_cast < size_t > ( group ) ].count = children.count ( );

	for ( int32_t child : children )
		items.push ( child );

	return group;

}

bool script::engine::parse_c_function ( ) {

	const token& first = peek ( );
	int32_t line = first.line;
	int32_t file = first.file;

	position = position + c_type_end ( 0 );

	int32_t name = peek ( ).text;

	for ( const function_def& known : functions ) {

		if ( known.name == name )
			return parse_error ( L"This function is already defined." );

	}

	position++;

	if ( !expect ( symbol::OPEN_PAREN, L"( after the function name" ) )
		return false;

	function_def made;

	made.name = name;
	made.first_param = params.count ( );
	made.line = line;
	made.file = file;

	bool lone_void = is_word ( L"void" ) && peek ( 1 ).type == token_kind::SYMBOL && peek ( 1 ).mark == symbol::CLOSE_PAREN;

	if ( lone_void )
		position++;
	else if ( !is ( symbol::CLOSE_PAREN ) ) {

		do {

			position = position + c_type_end ( 0 );

			if ( peek ( ).type != token_kind::NAME || reserved_word ( texts [ static_cast < size_t > ( peek ( ).text ) ].data ( ) ) )
				return parse_error ( L"Expected a parameter name." );

			for ( int32_t i = made.first_param; i < params.count ( ); i++ ) {

				if ( params [ static_cast < size_t > ( i ) ] == peek ( ).text )
					return parse_error ( L"Two parameters have the same name." );

			}

			params.push ( peek ( ).text );
			made.params++;
			position++;

			if ( accept ( symbol::OPEN_BRACKET ) && !expect ( symbol::CLOSE_BRACKET, L"] after the array parameter" ) )
				return false;

		} while ( accept ( symbol::COMMA ) );

	}

	if ( !expect ( symbol::CLOSE_PAREN, L") after the parameters" ) )
		return false;

	if ( accept ( symbol::SEMICOLON ) ) {

		params.resize ( static_cast < size_t > ( made.first_param ) );

		return true;

	}

	if ( !is ( symbol::OPEN_BRACE ) )
		return parse_error ( L"Expected { to start the function body." );

	made.body = parse_block ( );

	if ( made.body < 0 )
		return false;

	functions.push ( made );

	return true;

}

int32_t script::engine::parse_switch ( ) {

	int32_t made = make ( node_kind::SWITCH );

	position++;
	has_switch = true;

	if ( !expect ( symbol::OPEN_PAREN, L"( after switch" ) )
		return -1;

	int32_t test = parse_expression ( );

	if ( test < 0 || !expect ( symbol::CLOSE_PAREN, L") after the switch value" ) )
		return -1;

	int32_t block = make ( node_kind::BLOCK );
	base::list < int32_t > children;

	if ( !expect ( symbol::OPEN_BRACE, L"{ after switch ( ... )" ) )
		return -1;

	while ( !is ( symbol::CLOSE_BRACE ) ) {

		if ( peek ( ).type == token_kind::END ) {

			parse_error ( L"Expected } before the script ended." );

			return -1;

		}

		if ( is_word ( L"case" ) ) {

			int32_t label = make ( node_kind::CASE );

			position++;

			int32_t value_node = parse_ternary ( );

			if ( value_node < 0 || !expect ( symbol::COLON, L": after the case value" ) )
				return -1;

			nodes [ static_cast < size_t > ( label ) ].a = value_node;
			children.push ( label );

			continue;

		}

		if ( is_word ( L"default" ) ) {

			int32_t label = make ( node_kind::DEFAULT );

			position++;

			if ( !expect ( symbol::COLON, L": after default" ) )
				return -1;

			children.push ( label );

			continue;

		}

		if ( children.empty ( ) ) {

			parse_error ( L"A switch body starts with case or default." );

			return -1;

		}

		int32_t statement = parse_statement ( );

		if ( statement < 0 )
			return -1;

		children.push ( statement );

	}

	position++;
	nodes [ static_cast < size_t > ( block ) ].first = items.count ( );
	nodes [ static_cast < size_t > ( block ) ].count = children.count ( );

	for ( int32_t child : children )
		items.push ( child );

	nodes [ static_cast < size_t > ( made ) ].a = test;
	nodes [ static_cast < size_t > ( made ) ].b = block;

	return made;

}

int32_t script::engine::parse_sizeof ( ) {

	int32_t made = make ( node_kind::NUMBER );

	position++;

	if ( !expect ( symbol::OPEN_PAREN, L"( after sizeof" ) )
		return -1;

	if ( !c_type_at ( 0 ) ) {

		parse_error ( L"sizeof takes a C type name, like sizeof(DWORD)." );

		return -1;

	}

	int32_t end = c_type_end ( 0 );

	nodes [ static_cast < size_t > ( made ) ].number = c_type_size ( position, position + end );
	position += end;

	if ( !expect ( symbol::CLOSE_PAREN, L") after the sizeof type" ) )
		return -1;

	return made;

}

script::engine::flow script::engine::execute_switch ( const node& at ) {

	value test = evaluate ( at.a );

	if ( error.set )
		return flow::RETURN;

	const node& body = nodes [ static_cast < size_t > ( at.b ) ];
	int32_t start = -1;
	int32_t fallback = -1;

	for ( int32_t i = 0; i < body.count && start < 0; i++ ) {

		const node& child = nodes [ static_cast < size_t > ( items [ static_cast < size_t > ( body.first + i ) ] ) ];

		if ( child.type == node_kind::DEFAULT && fallback < 0 )
			fallback = i;

		if ( child.type != node_kind::CASE )
			continue;

		value label = evaluate ( child.a );

		if ( error.set )
			return flow::RETURN;

		if ( equal ( test, label ) )
			start = i;

	}

	if ( start < 0 )
		start = fallback;

	if ( start < 0 )
		return flow::NEXT;

	switches++;

	for ( int32_t i = start; i < body.count; i++ ) {

		int32_t child = items [ static_cast < size_t > ( body.first + i ) ];
		node_kind kind_of = nodes [ static_cast < size_t > ( child ) ].type;

		if ( kind_of == node_kind::CASE || kind_of == node_kind::DEFAULT )
			continue;

		flow result = execute ( child );

		if ( result == flow::BREAK ) {

			switches--;

			return flow::NEXT;

		}

		if ( result != flow::NEXT ) {

			switches--;

			return result;

		}

	}

	switches--;

	return flow::NEXT;

}

void script::engine::wrap_result ( ) {

	if ( top_level.empty ( ) )
		return;

	node& last = nodes [ static_cast < size_t > ( top_level [ static_cast < size_t > ( top_level.count ( ) - 1 ) ] ) ];

	if ( last.type != node_kind::EXPR || last.a < 0 )
		return;

	const node& expression = nodes [ static_cast < size_t > ( last.a ) ];

	if ( expression.type == node_kind::ASSIGN || expression.type == node_kind::PREFIX || expression.type == node_kind::POSTFIX )
		return;

	if ( expression.type == node_kind::CALL ) {

		const wchar_t* called = texts [ static_cast < size_t > ( expression.text ) ].data ( );
		const wchar_t* const quiet [ ] = { L"print", L"printf", L"puts", L"putchar", L"msg" };

		for ( const wchar_t* word : quiet ) {

			if ( base::same_text ( called, word ) )
				return;

		}

	}

	int32_t inner = last.a;
	int32_t call = make ( node_kind::CALL );

	nodes [ static_cast < size_t > ( call ) ].text = intern ( L"__result", 8 );
	nodes [ static_cast < size_t > ( call ) ].first = items.count ( );
	nodes [ static_cast < size_t > ( call ) ].count = 1;
	items.push ( inner );
	nodes [ static_cast < size_t > ( top_level [ static_cast < size_t > ( top_level.count ( ) - 1 ) ] ) ].a = call;

}

void script::engine::emit_output ( const wchar_t* chars, int32_t length ) {

	for ( int32_t i = 0; i < length; i++ ) {

		if ( chars [ i ] != L'\n' ) {

			partial.push ( chars [ i ] );

			continue;

		}

		partial.push ( 0 );

		if ( current )
			current->print ( partial.data ( ) );

		partial.clear ( );

	}

}

void script::engine::flush_output ( ) {

	if ( partial.empty ( ) )
		return;

	partial.push ( 0 );

	if ( current )
		current->print ( partial.data ( ) );

	partial.clear ( );

}
