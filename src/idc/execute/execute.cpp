#include "idc/execute/execute.h"
#include "idc/convert/convert.h"

idc::flow idc::engine::execute ( int32_t index ) {

	if ( index < 0 )
		return flow::NEXT;

	const node& at = nodes [ static_cast < size_t > ( index ) ];

	switch ( at.type ) {

		case node_kind::NOTHING:
			return flow::NEXT;

		case node_kind::EXPRESSION:
			evaluate ( at.a );
			return raising ? flow::RAISE : flow::NEXT;

		case node_kind::BLOCK:

			for ( int32_t i = 0; i < at.count; i++ ) {

				flow next = execute ( items [ static_cast < size_t > ( at.first + i ) ] );

				if ( next != flow::NEXT )
					return next;

			}

			return flow::NEXT;

		case node_kind::DECLARE: {

			if ( at.a < 0 )
				return flow::NEXT;

			value made = evaluate ( at.a );

			if ( raising )
				return flow::RAISE;

			stack [ static_cast < size_t > ( frame + at.number ) ] = made;

			return flow::NEXT;

		}

		case node_kind::IF_STATEMENT: {

			value test = evaluate ( at.a );

			if ( raising )
				return flow::RAISE;

			if ( test.is_real ( ) ) {

				fail ( at, L"IDC type conversion error" );

				return flow::RAISE;

			}

			return truthy ( test ) ? execute ( at.b ) : execute ( at.c );

		}

		case node_kind::WHILE_LOOP:
		case node_kind::DO_LOOP:
		case node_kind::FOR_LOOP:
			return execute_loop ( at );

		case node_kind::BREAK_STATEMENT:
			return flow::BREAK;

		case node_kind::CONTINUE_STATEMENT:
			return flow::CONTINUE;

		case node_kind::RETURN_STATEMENT: {

			value result = at.a >= 0 ? evaluate ( at.a ) : make_long ( 0 );

			if ( raising )
				return flow::RAISE;

			returned = result;

			return flow::RETURN;

		}

		case node_kind::TRY_STATEMENT: {

			int32_t saved_depth = depth;
			int32_t saved_frame = frame;
			flow next = execute ( at.a );

			if ( next != flow::RAISE || stopped )
				return next;

			value caught = thrown;

			raising = false;
			thrown = value ( );
			depth = saved_depth;
			frame = saved_frame;
			stack [ static_cast < size_t > ( frame + at.number ) ] = caught;

			return execute ( at.c );

		}

		case node_kind::THROW_STATEMENT: {

			value item = evaluate ( at.a );

			if ( !raising )
				raise_value ( at, item );

			return flow::RAISE;

		}

		default:
			evaluate ( index );
			return raising ? flow::RAISE : flow::NEXT;

	}

}

idc::flow idc::engine::execute_loop ( const node& at ) {

	if ( at.type == node_kind::FOR_LOOP && at.a >= 0 ) {

		if ( nodes [ static_cast < size_t > ( at.a ) ].type == node_kind::BLOCK )
			execute ( at.a );
		else
			evaluate ( at.a );

		if ( raising )
			return flow::RAISE;

	}

	for ( ;; ) {

		if ( !tick ( at ) )
			return flow::RAISE;

		if ( at.type != node_kind::DO_LOOP ) {

			int32_t test_node = at.type == node_kind::WHILE_LOOP ? at.a : at.b;

			if ( test_node >= 0 ) {

				value test = evaluate ( test_node );

				if ( raising )
					return flow::RAISE;

				if ( test.is_real ( ) ) {

					fail ( at, L"IDC type conversion error" );

					return flow::RAISE;

				}

				if ( !truthy ( test ) )
					return flow::NEXT;

			}

		}

		flow next = execute ( at.type == node_kind::WHILE_LOOP ? at.b : ( at.type == node_kind::DO_LOOP ? at.a : at.d ) );

		if ( next == flow::BREAK )
			return flow::NEXT;

		if ( next == flow::RETURN || next == flow::RAISE )
			return next;

		if ( at.type == node_kind::DO_LOOP ) {

			value test = evaluate ( at.b );

			if ( raising )
				return flow::RAISE;

			if ( test.is_real ( ) ) {

				fail ( at, L"IDC type conversion error" );

				return flow::RAISE;

			}

			if ( !truthy ( test ) )
				return flow::NEXT;

		}

		if ( at.type == node_kind::FOR_LOOP && at.c >= 0 ) {

			evaluate ( at.c );

			if ( raising )
				return flow::RAISE;

		}

	}

}

bool idc::engine::evaluate_arguments ( const node& at, base::list < value >& out ) {

	out.reserve ( static_cast < size_t > ( at.count ) );

	for ( int32_t i = 0; i < at.count; i++ ) {

		const node& arg = nodes [ static_cast < size_t > ( items [ static_cast < size_t > ( at.first + i ) ] ) ];

		if ( arg.type == node_kind::ADDRESS_OF )
			out.push ( address_of ( nodes [ static_cast < size_t > ( arg.a ) ] ) );
		else
			out.push ( evaluate ( items [ static_cast < size_t > ( at.first + i ) ] ) );

		if ( raising )
			return false;

	}

	return true;

}

idc::value idc::engine::evaluate_call ( const node& at ) {

	const node& callee = nodes [ static_cast < size_t > ( at.a ) ];

	if ( callee.type == node_kind::NAME ) {

		base::writer message;

		message.add ( L"The IDC function '" ).add ( name_of ( callee.text ) ).add ( L"' is not supported in Plumb." );
		fail ( at, message.text ( ) );

		return value ( );

	}

	base::list < value > args;

	if ( !evaluate_arguments ( at, args ) )
		return value ( );

	if ( callee.type == node_kind::FUNCTION_NAME )
		return call_user ( at, static_cast < int32_t > ( callee.number ), args.data ( ), args.count ( ), nullptr );

	if ( callee.type == node_kind::BUILTIN_NAME ) {

		value result;

		call_builtin ( at, static_cast < int32_t > ( callee.number ), args.data ( ), args.count ( ), result );

		return raising ? value ( ) : result;

	}

	if ( callee.type == node_kind::CLASS_NAME )
		return construct ( at, static_cast < int32_t > ( callee.number ), args.data ( ), args.count ( ) );

	value target = evaluate ( at.a );

	if ( raising )
		return value ( );

	return call_value ( at, target, args.data ( ), args.count ( ) );

}

idc::value idc::engine::call_value ( const node& at, const value& callee, value* args, int32_t count ) {

	if ( callee.type != kind::FUNCTION ) {

		fail ( at, L"This value isn't a function, so it can't be called." );

		return value ( );

	}

	if ( callee.number < 0 ) {

		value result;

		call_builtin ( at, static_cast < int32_t > ( -callee.number - 1 ), args, count, result );

		return raising ? value ( ) : result;

	}

	int32_t function = static_cast < int32_t > ( callee.number );

	if ( function >= functions.count ( ) ) {

		fail ( at, L"This function reference is broken." );

		return value ( );

	}

	if ( functions [ static_cast < size_t > ( function ) ].method ) {

		fail ( at, L"A method needs an object: call it as object.method()." );

		return value ( );

	}

	error = problem ( );

	if ( !check_arity ( at, function, count ) ) {

		base::list < wchar_t > message;

		append ( message, error.message );
		error = problem ( );
		fail_text ( at, message );

		return value ( );

	}

	return call_user ( at, function, args, count, nullptr );

}

idc::value idc::engine::call_user ( const node& at, int32_t function, value* args, int32_t count, const value* self ) {

	const function_def& item = functions [ static_cast < size_t > ( function ) ];

	if ( depth >= max_depth ) {

		base::writer message;

		message.add ( L"Too many nested calls: the limit is " ).number ( max_depth ).add ( L"." );
		fail ( at, message.text ( ) );

		return value ( );

	}

	if ( !tick ( at ) )
		return value ( );

	int32_t saved_frame = frame;
	int32_t saved_function = function_now;
	int32_t start = stack.count ( );
	int32_t offset = item.method ? 1 : 0;

	stack.resize ( static_cast < size_t > ( start + item.slots ) );

	if ( item.method && self )
		stack [ static_cast < size_t > ( start ) ] = *self;

	for ( int32_t i = 0; i < item.param_count && i < count; i++ )
		stack [ static_cast < size_t > ( start + offset + i ) ] = args [ i ];

	frame = start;
	function_now = function;
	depth++;

	for ( int32_t i = count; i < item.param_count && !raising; i++ ) {

		int32_t fallback = items [ static_cast < size_t > ( item.defaults + i ) ];

		if ( fallback >= 0 ) {

			value made = evaluate ( fallback );

			stack [ static_cast < size_t > ( start + offset + i ) ] = made;

		}

	}

	if ( !raising && item.owner >= 0 && classes [ static_cast < size_t > ( item.owner ) ].constructor == function && classes [ static_cast < size_t > ( item.owner ) ].base >= 0 ) {

		value object = stack [ static_cast < size_t > ( start ) ];
		int32_t parent = classes [ static_cast < size_t > ( item.owner ) ].base;

		if ( item.base_call >= 0 ) {

			base::list < value > base_args;

			if ( evaluate_arguments ( nodes [ static_cast < size_t > ( item.base_call ) ], base_args ) )
				run_constructor ( nodes [ static_cast < size_t > ( item.base_call ) ], parent, object, base_args.data ( ), base_args.count ( ) );

		} else
			run_constructor ( at, parent, object, nullptr, 0 );

	}

	native_entry native = function < natives.count ( ) ? natives [ static_cast < size_t > ( function ) ] : nullptr;
	flow next = raising ? flow::RAISE : ( native ? static_cast < flow > ( native ( this ) ) : execute ( item.body ) );
	value result = next == flow::RETURN ? returned : make_long ( 0 );

	returned = value ( );
	depth--;
	stack.resize ( static_cast < size_t > ( start ) );
	frame = saved_frame;
	function_now = saved_function;

	return raising ? value ( ) : result;

}

idc::value idc::engine::construct ( const node& at, int32_t owner, value* args, int32_t count ) {

	value made = make_object ( owner );

	if ( !run_constructor ( at, owner, made, args, count ) )
		return value ( );

	return made;

}

bool idc::engine::run_constructor ( const node& at, int32_t owner, const value& self, value* args, int32_t count ) {

	const class_def& item = classes [ static_cast < size_t > ( owner ) ];

	if ( item.constructor >= 0 ) {

		const function_def& constructor = functions [ static_cast < size_t > ( item.constructor ) ];
		int32_t required = 0;

		for ( int32_t i = 0; i < constructor.param_count; i++ ) {

			if ( items [ static_cast < size_t > ( constructor.defaults + i ) ] < 0 )
				required = i + 1;

		}

		if ( count < required || count > constructor.param_count ) {

			base::list < wchar_t > message;

			append ( message, L"Bad number of arguments for function '" );
			function_label ( item.constructor, message );
			append ( message, L"'" );
			fail_text ( at, message );

			return false;

		}

		call_user ( at, item.constructor, args, count, &self );

		return !raising;

	}

	if ( item.base >= 0 )
		return run_constructor ( at, item.base, self, args, count );

	if ( count ) {

		base::writer message;

		message.add ( L"The class '" ).add ( name_of ( item.name ) ).add ( L"' has no constructor that takes arguments." );
		fail ( at, message.text ( ) );

		return false;

	}

	return true;

}