#include "idc/engine/engine.h"
#include "idc/convert/convert.h"
#include "base/strings/strings.h"

bool idc::engine::load ( const wchar_t* source, const wchar_t* path, host& with ) {

	current = &with;
	error = problem ( );
	this_name = intern ( L"this", 4 );

	base::list < wchar_t >& label = files.emplace ( );

	append ( label, path ? path : L"" );
	label.push ( 0 );

	token body;

	body.type = symbol::NUMBER;
	body.number = 1;

#if defined ( _WIN32 )

	define_macro ( L"_NT_", &body, 1 );

#else

	define_macro ( L"_LINUX_", &body, 1 );
	define_macro ( L"_UNIX_", &body, 1 );

#endif

	define_macro ( L"__EA64__", &body, 1 );
	define_macro ( L"_EA64_", &body, 1 );
	define_macro ( L"__PLUMB__", &body, 1 );
	body.number = 830;
	define_macro ( L"_IDAVER_", &body, 1 );
	body.type = symbol::STRING;
	body.text = store_text ( L"8.3", 3 );
	define_macro ( L"_IDA_VERSION_", &body, 1 );

	if ( !lex ( source, 0, 0 ) )
		return false;

	if ( !conditions.empty ( ) ) {

		lex_cursor end;

		end.source = source;
		end.line = tokens.empty ( ) ? 1 : tokens.back ( ).line;

		return lex_error ( end, L"#if without a matching #endif." );

	}

	token finish;

	finish.type = symbol::END;
	finish.line = tokens.empty ( ) ? 1 : tokens.back ( ).line;
	finish.column = tokens.empty ( ) ? 1 : tokens.back ( ).column + 1;
	finish.file = tokens.empty ( ) ? 0 : tokens.back ( ).file;
	tokens.push ( finish );
	position = 0;

	return parse_program ( ) && resolve ( );

}

idc::engine::~engine ( ) {

	release_native ( );

}

bool idc::engine::run ( host& with ) {

	current = &with;

	int32_t main_index = -1;

	for ( int32_t i = 0; i < functions.count ( ); i++ ) {

		if ( functions [ static_cast < size_t > ( i ) ].owner < 0 && same_name ( functions [ static_cast < size_t > ( i ) ].name, L"main" ) )
			main_index = i;

	}

	if ( main_index < 0 )
		return true;

	const function_def& entry = functions [ static_cast < size_t > ( main_index ) ];
	node start;
	base::list < value > args;

	start.line = entry.line;
	start.column = entry.column;
	start.file = entry.file;
	args.resize ( static_cast < size_t > ( entry.param_count ) );
	stack.clear ( );
	frame = 0;

	if ( jit_enabled )
		compile_native ( );
	else
		release_native ( );

	call_user ( start, main_index, args.data ( ), args.count ( ), nullptr );

	if ( !raising || ( stopped && !fatal ) ) {

		raising = false;

		return true;

	}

	base::list < wchar_t > message;
	value* described = thrown.is_object ( ) ? get_attribute ( thrown.object, key_of ( L"description" ) ) : nullptr;

	if ( described && described->is_text ( ) )
		append ( message, described->chars ( ), described->length ( ) );
	else {

		append ( message, L"Unhandled exception: " );

		if ( thrown.is_text ( ) )
			append ( message, thrown.chars ( ), thrown.length ( ) );
		else if ( thrown.is_object ( ) )
			append ( message, L"object" );
		else
			describe ( message, thrown, 0, 0 );

	}

	message.push ( 0 );
	error.set = true;
	error.line = raised_line;
	error.column = raised_column;
	base::copy_text ( message.data ( ), error.message, 400 );

	if ( raised_file >= 0 && raised_file < files.count ( ) )
		base::copy_text ( files [ static_cast < size_t > ( raised_file ) ].data ( ), error.file, 260 );

	return false;

}

int32_t idc::engine::intern ( const wchar_t* chars, int32_t length ) {

	if ( hash_slots.empty ( ) )
		hash_slots.fill ( 1024, 0 );

	if ( hashed * 2 >= hash_slots.count ( ) ) {

		base::list < int32_t > fresh;

		fresh.fill ( static_cast < size_t > ( hash_slots.count ( ) * 2 ), 0 );

		for ( int32_t entry : hash_slots ) {

			if ( !entry )
				continue;

			const base::list < wchar_t >& known = strings [ static_cast < size_t > ( entry - 1 ) ];
			uint32_t hash = 2166136261u;

			for ( int32_t i = 0; i < known.count ( ) - 1; i++ )
				hash = ( hash ^ known [ static_cast < size_t > ( i ) ] ) * 16777619u;

			uint32_t mask = static_cast < uint32_t > ( fresh.count ( ) - 1 );
			uint32_t at = hash & mask;

			while ( fresh [ at ] )
				at = ( at + 1 ) & mask;

			fresh [ at ] = entry;

		}

		hash_slots = static_cast < base::list < int32_t >&& > ( fresh );

	}

	uint32_t hash = 2166136261u;

	for ( int32_t i = 0; i < length; i++ )
		hash = ( hash ^ chars [ i ] ) * 16777619u;

	uint32_t mask = static_cast < uint32_t > ( hash_slots.count ( ) - 1 );
	uint32_t at = hash & mask;

	while ( hash_slots [ at ] ) {

		const base::list < wchar_t >& known = strings [ static_cast < size_t > ( hash_slots [ at ] - 1 ) ];

		if ( known.count ( ) - 1 == length ) {

			bool same = true;

			for ( int32_t i = 0; i < length && same; i++ )
				same = known [ static_cast < size_t > ( i ) ] == chars [ i ];

			if ( same )
				return hash_slots [ at ] - 1;

		}

		at = ( at + 1 ) & mask;

	}

	int32_t made = store_text ( chars, length );

	hash_slots [ at ] = made + 1;
	hashed++;

	return made;

}

int32_t idc::engine::store_text ( const wchar_t* chars, int32_t length ) {

	base::list < wchar_t >& made = strings.emplace ( );

	made.reserve ( static_cast < size_t > ( length + 1 ) );

	for ( int32_t i = 0; i < length; i++ )
		made.push ( chars [ i ] );

	made.push ( 0 );

	return strings.count ( ) - 1;

}

const wchar_t* idc::engine::name_of ( int32_t index ) const {

	return index >= 0 && index < strings.count ( ) ? strings [ static_cast < size_t > ( index ) ].data ( ) : L"";

}

int32_t idc::engine::name_length ( int32_t index ) const {

	return index >= 0 && index < strings.count ( ) ? strings [ static_cast < size_t > ( index ) ].count ( ) - 1 : 0;

}

bool idc::engine::same_name ( int32_t index, const wchar_t* word ) const {

	return index >= 0 && base::same_text ( name_of ( index ), word );

}

void idc::engine::define_macro ( const wchar_t* name, const token* body, int32_t count ) {

	int32_t length = 0;

	while ( name [ length ] )
		length++;

	macro_def& made = macros.emplace ( );

	made.name = intern ( name, length );

	for ( int32_t i = 0; i < count; i++ )
		made.body.push ( body [ i ] );

}

void idc::engine::function_label ( int32_t function, base::list < wchar_t >& out ) const {

	const function_def& item = functions [ static_cast < size_t > ( function ) ];

	if ( item.owner >= 0 ) {

		append ( out, name_of ( classes [ static_cast < size_t > ( item.owner ) ].name ) );
		out.push ( L'.' );

	}

	append ( out, name_of ( item.name ) );

}

void idc::engine::class_name ( const value& object, base::list < wchar_t >& out ) const {

	int32_t owner = object.is_object ( ) ? object.object->owner : -1;

	if ( owner >= 0 && owner < classes.count ( ) )
		append ( out, name_of ( classes [ static_cast < size_t > ( owner ) ].name ) );
	else
		append ( out, owner == -2 ? L"exception" : L"object" );

}

bool idc::engine::fail ( const node& at, const wchar_t* message ) {

	value made = make_object ( -2 );
	base::list < wchar_t > where;

	set_attribute ( made.object, key_of ( L"description" ), make_text ( message ) );

	if ( at.file >= 0 && at.file < files.count ( ) ) {

		const wchar_t* path = files [ static_cast < size_t > ( at.file ) ].data ( );
		const wchar_t* shown = path;

		for ( const wchar_t* c = path; *c; c++ ) {

			if ( *c == L'\\' || *c == L'/' )
				shown = c + 1;

		}

		set_attribute ( made.object, key_of ( L"file" ), make_text ( shown ) );

	}

	if ( function_now >= 0 )
		function_label ( function_now, where );

	set_attribute ( made.object, key_of ( L"func" ), make_text ( where.data ( ), where.count ( ) ) );
	set_attribute ( made.object, key_of ( L"line" ), make_long ( at.line ) );
	set_attribute ( made.object, key_of ( L"column" ), make_long ( at.column ) );
	set_attribute ( made.object, key_of ( L"pc" ), make_long ( 0 ) );
	set_attribute ( made.object, key_of ( L"qerrno" ), make_long ( 1 ) );

	return raise_value ( at, made );

}

bool idc::engine::fail_text ( const node& at, const base::list < wchar_t >& message ) {

	base::list < wchar_t > copy = message;

	copy.push ( 0 );

	return fail ( at, copy.data ( ) );

}

bool idc::engine::raise_value ( const node& at, const value& item ) {

	thrown = item;
	raising = true;
	raised_line = at.line;
	raised_column = at.column;
	raised_file = at.file;

	return false;

}

bool idc::engine::tick ( const node& at ) {

	if ( ++steps <= step_limit )
		return true;

	fail ( at, L"The script ran past its step limit." );
	fatal = true;
	stopped = true;

	return false;

}

const wchar_t* idc::operator_text ( symbol mark ) {

	switch ( mark ) {

		case symbol::PLUS: return L"+";
		case symbol::MINUS: return L"-";
		case symbol::STAR: return L"*";
		case symbol::SLASH: return L"/";
		case symbol::PERCENT: return L"%";
		case symbol::AMP: return L"&";
		case symbol::PIPE: return L"|";
		case symbol::CARET: return L"^";
		case symbol::SHIFT_LEFT: return L"<<";
		case symbol::SHIFT_RIGHT: return L">>";
		default: return L"?";

	}

}

idc::symbol idc::compound_base ( symbol mark ) {

	switch ( mark ) {

		case symbol::PLUS_ASSIGN: return symbol::PLUS;
		case symbol::MINUS_ASSIGN: return symbol::MINUS;
		case symbol::STAR_ASSIGN: return symbol::STAR;
		case symbol::SLASH_ASSIGN: return symbol::SLASH;
		case symbol::PERCENT_ASSIGN: return symbol::PERCENT;
		case symbol::AMP_ASSIGN: return symbol::AMP;
		case symbol::PIPE_ASSIGN: return symbol::PIPE;
		case symbol::CARET_ASSIGN: return symbol::CARET;
		case symbol::SHIFT_LEFT_ASSIGN: return symbol::SHIFT_LEFT;
		case symbol::SHIFT_RIGHT_ASSIGN: return symbol::SHIFT_RIGHT;
		default: return symbol::END;

	}

}