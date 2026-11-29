#include "python/interpreter/interpreter.h"
#include "python/lexer/lexer.h"
#include "python/parser/parser.h"
#include "python/resolver/resolver.h"
#include "python/jit/compiler/compiler.h"
#include "base/strings/strings.h"

python::interpreter::interpreter ( ) {

	code.memory = &memory;
	code.seed ( );
	install_builtins ( );

}

python::interpreter::~interpreter ( ) {

	if ( compiler ) {

		compiler->release ( *this );

		if ( owns_compiler )
			destroy_jit_backend ( compiler );

		compiler = nullptr;

	}

	raised.clear ( );
	handling.clear ( );
	globals.clear ( );
	builtins.clear ( );
	natives.clear ( );
	modules.clear ( );
	module_frame.scope.clear ( );
	module_frame.function.clear ( );
	module_frame.returned.clear ( );
	code.reset ( );
	release_all ( memory );

}

python::value python::interpreter::make_class ( int32_t name, const value& base, int32_t native, bool exception ) {

	class_object* made = create < class_object > ( memory, shape::CLASS );

	made->name = code.names [ static_cast < size_t > ( name ) ];
	made->base = base;
	made->native = native;
	made->exception = exception;

	return value::adopt ( made );

}

void python::interpreter::install_builtins ( ) {

	if ( installed )
		return;

	installed = true;
	natives.resize ( W_COUNT_OF_WORDS );
	builtins.resize ( W_COUNT_OF_WORDS );

	value root = make_class ( W_OBJECT, value ( ), W_OBJECT, false );

	natives [ W_OBJECT ] = root;

	for ( int32_t name = W_INT; name <= W_SLICE; name++ )
		natives [ static_cast < size_t > ( name ) ] = make_class ( name, name == W_BOOL ? natives [ W_INT ] : root, name, false );

	const int32_t extra [ ] = { W_RANGE, W_SUPER, W_PROPERTY, W_STATICMETHOD, W_CLASSMETHOD };

	for ( int32_t name : extra )
		natives [ static_cast < size_t > ( name ) ] = make_class ( name, root, name, false );

	const exception_lineage tree [ ] = {
		{ W_BASE_EXCEPTION, W_OBJECT }, { W_EXCEPTION, W_BASE_EXCEPTION }, { W_ARITHMETIC_ERROR, W_EXCEPTION },
		{ W_ZERO_DIVISION_ERROR, W_ARITHMETIC_ERROR }, { W_OVERFLOW_ERROR, W_ARITHMETIC_ERROR }, { W_LOOKUP_ERROR, W_EXCEPTION },
		{ W_KEY_ERROR, W_LOOKUP_ERROR }, { W_INDEX_ERROR, W_LOOKUP_ERROR }, { W_VALUE_ERROR, W_EXCEPTION }, { W_TYPE_ERROR, W_EXCEPTION },
		{ W_ATTRIBUTE_ERROR, W_EXCEPTION }, { W_NAME_ERROR, W_EXCEPTION }, { W_UNBOUND_LOCAL_ERROR, W_NAME_ERROR },
		{ W_RUNTIME_ERROR, W_EXCEPTION }, { W_NOT_IMPLEMENTED_ERROR, W_RUNTIME_ERROR }, { W_RECURSION_ERROR, W_RUNTIME_ERROR },
		{ W_STOP_ITERATION, W_EXCEPTION }, { W_ASSERTION_ERROR, W_EXCEPTION }, { W_IMPORT_ERROR, W_EXCEPTION }
	};

	for ( const exception_lineage& item : tree )
		natives [ static_cast < size_t > ( item.name ) ] = make_class ( item.name, natives [ static_cast < size_t > ( item.parent ) ], item.name, true );

	for ( int32_t name = W_PRINT; name < W_FUNCTIONS_END; name++ ) {

		builtin_object* made = create < builtin_object > ( memory, shape::BUILTIN );

		made->name = name;
		builtins [ static_cast < size_t > ( name ) ] = value::adopt ( made );

	}

	for ( int32_t name = W_OBJECT; name <= W_TYPE; name++ )
		builtins [ static_cast < size_t > ( name ) ] = natives [ static_cast < size_t > ( name ) ];

	for ( int32_t name = W_BASE_EXCEPTION; name < W_CLASSES_END; name++ )
		builtins [ static_cast < size_t > ( name ) ] = natives [ static_cast < size_t > ( name ) ];

}

python::value python::interpreter::builtin_value ( int32_t name ) {

	if ( name < 0 || name >= builtins.count ( ) )
		return value ( );

	return builtins [ static_cast < size_t > ( name ) ];

}

python::value python::interpreter::make_str ( const wchar_t* chars, int32_t length ) {

	return value::adopt ( new_str ( memory, chars, length ) );

}

python::value python::interpreter::make_list ( ) {

	return value::adopt ( new_sequence ( memory, shape::LIST ) );

}

python::value python::interpreter::make_tuple ( ) {

	return value::adopt ( new_sequence ( memory, shape::TUPLE ) );

}

python::value python::interpreter::make_dict ( ) {

	return value::adopt ( new_dict ( memory, shape::DICT ) );

}

python::value python::interpreter::make_bytes ( const uint8_t* data, int32_t size ) {

	bytes_object* made = new_bytes ( memory );

	for ( int32_t i = 0; i < size; i++ )
		made->data.push ( data [ i ] );

	return value::adopt ( made );

}

python::value python::interpreter::make_int ( int64_t number ) {

	return value::integer ( number );

}

python::value python::interpreter::make_unsigned ( uint64_t number ) {

	if ( number <= 0x7FFFFFFFFFFFFFFFull )
		return value::integer ( static_cast < int64_t > ( number ) );

	big made;

	big_from_unsigned ( made, number );

	return big_value ( made );

}

void python::interpreter::push_item ( const value& sequence, const value& item ) {

	if ( sequence.is ( shape::LIST ) || sequence.is ( shape::TUPLE ) )
		as_sequence ( sequence )->items.push ( item );

}

bool python::interpreter::put_item ( const value& dict, const value& key, const value& item ) {

	if ( !dict.is ( shape::DICT ) )
		return false;

	return table_set ( as_dict ( dict )->map, key, item );

}

bool python::interpreter::text_of ( const value& item, const wchar_t*& chars, int32_t& length ) const {

	if ( !item.is ( shape::STR ) )
		return false;

	chars = as_str ( item )->text ( );
	length = as_str ( item )->size ( );

	return true;

}

bool python::interpreter::integer_of ( const value& item, int64_t& out ) const {

	if ( item.tag == kind::INT || item.tag == kind::BOOL ) {

		out = item.number;

		return true;

	}

	return false;

}

python::value python::interpreter::text_value ( const base::list < wchar_t >& chars ) {

	return make_str ( chars.data ( ), chars.count ( ) );

}

python::value python::interpreter::new_exception ( int32_t exception, const value& message ) {

	instance_object* made = create < instance_object > ( memory, shape::INSTANCE );
	sequence_object* args = new_sequence ( memory, shape::TUPLE );
	value held = value::adopt ( made );

	made->owner = natives [ static_cast < size_t > ( exception ) ];

	if ( !message.empty ( ) )
		args->items.push ( message );

	value args_value = value::adopt ( args );

	table_set ( made->attributes, code.names [ W_ARGS ], args_value );

	return held;

}

bool python::interpreter::raise_value ( const value& thrown ) {

	raised = thrown;

	if ( raised_line == 0 )
		raised_line = line;

	return false;

}

bool python::interpreter::raise_text ( int32_t exception, const wchar_t* first, const wchar_t* second, const wchar_t* third ) {

	base::list < wchar_t > text;
	const wchar_t* parts [ 3 ] = { first, second, third };

	for ( const wchar_t* part : parts ) {

		for ( int32_t i = 0; part && part [ i ]; i++ )
			text.push ( part [ i ] );

	}

	value message = text_value ( text );

	raised_line = 0;

	return raise_value ( new_exception ( exception, message ) );

}

bool python::interpreter::type_error ( const wchar_t* first, const wchar_t* second, const wchar_t* third ) {

	return raise_text ( W_TYPE_ERROR, first, second, third );

}

bool python::interpreter::raise_error ( int32_t exception, const wchar_t* message ) {

	if ( !is_exception_word ( exception ) )
		exception = W_RUNTIME_ERROR;

	return raise_text ( exception, message );

}

bool python::interpreter::fail ( const wchar_t* message ) {

	return raise_text ( W_RUNTIME_ERROR, message );

}

bool python::interpreter::raised_is ( int32_t exception ) const {

	if ( !raised.is ( shape::INSTANCE ) )
		return false;

	return is_subclass ( as_instance ( raised )->owner, natives [ static_cast < size_t > ( exception ) ] );

}

void python::interpreter::report ( ) {

	base::list < wchar_t > text;
	value thrown = raised;

	raised.clear ( );

	if ( thrown.is ( shape::INSTANCE ) ) {

		class_object* owner = as_class ( as_instance ( thrown )->owner );
		const str_object* name = as_str ( owner->name );

		for ( int32_t i = 0; i < name->size ( ); i++ )
			text.push ( name->chars [ static_cast < size_t > ( i ) ] );

		base::list < wchar_t > message;

		if ( stringify ( thrown, message, false ) && !message.empty ( ) ) {

			text.push ( L':' );
			text.push ( L' ' );

			for ( wchar_t c : message )
				text.push ( c );

		}

	} else {

		for ( const wchar_t* at = L"Error"; *at; at++ )
			text.push ( *at );

	}

	raised.clear ( );
	text.push ( 0 );
	error.set = true;
	error.line = raised_line;
	error.column = 0;
	base::copy_text ( text.data ( ), error.message, 400 );

}

void python::interpreter::maybe_collect ( ) {

	if ( memory.allocated < collect_threshold )
		return;

	collect_cycles ( memory );
	collect_threshold = memory.count > 20000 ? memory.count : 20000;

}

bool python::interpreter::load ( const wchar_t* source ) {

	error = problem ( );

	if ( loaded )
		return set_problem ( error, 0, 0, L"A program is already loaded into this interpreter." );

	base::list < token > tokens;
	lexer scan ( code, error );

	if ( !scan.run ( source, tokens ) )
		return false;

	parser parse ( code, error );

	if ( !parse.run ( tokens ) )
		return false;

	resolver bind ( code, error );

	if ( !bind.run ( ) )
		return false;

	loaded = true;

	return true;

}

void python::interpreter::select_mode ( mode wanted ) {

	chosen = wanted;

	if ( wanted != mode::INTERPRET && !compiler ) {

		compiler = create_jit_backend ( );
		owns_compiler = compiler != nullptr;

	}

}

bool python::interpreter::run ( host& with ) {

	if ( !loaded )
		return set_problem ( error, 0, 0, L"No program is loaded." );

	current = &with;
	steps = 0;
	depth = 0;
	raised_line = 0;
	line = 0;
	globals.resize ( static_cast < size_t > ( code.names.count ( ) ) );
	globals [ W_D_NAME ] = code.names [ W_D_MAIN ];
	module_frame.caller = nullptr;
	top = &module_frame;

	if ( chosen == mode::AOT && compiler ) {

		for ( int32_t i = 0; i < code.functions.count ( ); i++ )
			compiler->compile ( *this, i );

	}

	flow result = run_block ( code.root );

	top = nullptr;
	handling.clear ( );
	collect_cycles ( memory );

	if ( result == flow::RAISE ) {

		report ( );
		collect_cycles ( memory );

		return false;

	}

	return true;

}

bool python::interpreter::execute_text ( const wchar_t* source, host& with ) {

	return load ( source ) && run ( with );

}
