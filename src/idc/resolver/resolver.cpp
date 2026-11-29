#include "idc/resolver/resolver.h"
#include "idc/convert/convert.h"
#include "base/strings/strings.h"

bool idc::engine::resolve_error ( const node& at, const wchar_t* message ) {

	error.set = true;
	error.line = at.line;
	error.column = at.column;
	base::copy_text ( message, error.message, 400 );

	if ( at.file >= 0 && at.file < files.count ( ) )
		base::copy_text ( files [ static_cast < size_t > ( at.file ) ].data ( ), error.file, 260 );

	return false;

}

int32_t idc::engine::declare ( int32_t name ) {

	int32_t known = find_local ( name );

	if ( known >= 0 )
		return known;

	scope_name& made = scope.emplace ( );

	made.name = name;
	made.slot = scope.count ( ) - 1;

	return made.slot;

}

int32_t idc::engine::find_local ( int32_t name ) const {

	for ( const scope_name& item : scope ) {

		if ( item.name == name )
			return item.slot;

	}

	return -1;

}

int32_t idc::engine::find_global ( int32_t name ) const {

	for ( int32_t i = 0; i < global_names.count ( ); i++ ) {

		if ( global_names [ static_cast < size_t > ( i ) ] == name )
			return i;

	}

	return -1;

}

int32_t idc::engine::find_function ( int32_t name ) const {

	for ( int32_t i = 0; i < functions.count ( ); i++ ) {

		if ( functions [ static_cast < size_t > ( i ) ].owner < 0 && functions [ static_cast < size_t > ( i ) ].name == name )
			return i;

	}

	return -1;

}

int32_t idc::engine::find_class ( int32_t name ) const {

	for ( int32_t i = 0; i < classes.count ( ); i++ ) {

		if ( classes [ static_cast < size_t > ( i ) ].name == name )
			return i;

	}

	return -1;

}

int32_t idc::engine::find_method ( int32_t owner, int32_t name ) const {

	for ( int32_t guard = 0; owner >= 0 && guard < 64; guard++ ) {

		const class_def& item = classes [ static_cast < size_t > ( owner ) ];

		for ( int32_t method : item.methods ) {

			if ( functions [ static_cast < size_t > ( method ) ].name == name )
				return method;

		}

		owner = item.base;

	}

	return -1;

}

int32_t idc::engine::constructor_of ( int32_t owner ) const {

	for ( int32_t guard = 0; owner >= 0 && guard < 64; guard++ ) {

		if ( classes [ static_cast < size_t > ( owner ) ].constructor >= 0 )
			return classes [ static_cast < size_t > ( owner ) ].constructor;

		owner = classes [ static_cast < size_t > ( owner ) ].base;

	}

	return -1;

}

bool idc::engine::check_arity ( const node& at, int32_t function, int32_t count ) {

	const function_def& item = functions [ static_cast < size_t > ( function ) ];
	int32_t required = 0;

	for ( int32_t i = 0; i < item.param_count; i++ ) {

		if ( items [ static_cast < size_t > ( item.defaults + i ) ] < 0 )
			required = i + 1;

	}

	if ( count >= required && count <= item.param_count )
		return true;

	base::list < wchar_t > message;

	append ( message, L"Bad number of arguments for function '" );
	function_label ( function, message );
	append ( message, L"'" );
	message.push ( 0 );

	return resolve_error ( at, message.data ( ) );

}

bool idc::engine::resolve ( ) {

	for ( class_def& item : classes ) {

		if ( item.base_name < 0 )
			continue;

		item.base = find_class ( item.base_name );

		if ( item.base < 0 ) {

			node at;

			at.line = item.line;
			at.column = item.column;
			at.file = item.file;

			base::writer message;

			message.add ( L"The base class '" ).add ( name_of ( item.base_name ) ).add ( L"' isn't defined." );

			return resolve_error ( at, message.text ( ) );

		}

	}

	for ( int32_t i = 0; i < classes.count ( ); i++ ) {

		int32_t walk = classes [ static_cast < size_t > ( i ) ].base;

		for ( int32_t guard = 0; walk >= 0; guard++ ) {

			if ( walk == i || guard > 64 ) {

				node at;

				at.line = classes [ static_cast < size_t > ( i ) ].line;
				at.column = classes [ static_cast < size_t > ( i ) ].column;
				at.file = classes [ static_cast < size_t > ( i ) ].file;

				return resolve_error ( at, L"This class inherits from itself." );

			}

			walk = classes [ static_cast < size_t > ( walk ) ].base;

		}

	}

	for ( int32_t i = 0; i < functions.count ( ); i++ ) {

		if ( !resolve_function ( i ) )
			return false;

	}

	function_now = -1;

	return true;

}

void idc::engine::collect ( int32_t index ) {

	if ( index < 0 )
		return;

	node& item = nodes [ static_cast < size_t > ( index ) ];

	switch ( item.type ) {

		case node_kind::DECLARE:
			item.number = declare ( item.text );
			break;

		case node_kind::BLOCK:

			for ( int32_t i = 0; i < item.count; i++ )
				collect ( items [ static_cast < size_t > ( item.first + i ) ] );

			break;

		case node_kind::IF_STATEMENT:
			collect ( item.b );
			collect ( nodes [ static_cast < size_t > ( index ) ].c );
			break;

		case node_kind::WHILE_LOOP:
			collect ( item.b );
			break;

		case node_kind::DO_LOOP:
			collect ( item.a );
			break;

		case node_kind::FOR_LOOP:
			collect ( item.a );
			collect ( nodes [ static_cast < size_t > ( index ) ].d );
			break;

		case node_kind::TRY_STATEMENT:
			item.number = declare ( item.text );
			collect ( item.a );
			collect ( nodes [ static_cast < size_t > ( index ) ].c );
			break;

		default:
			break;

	}

}

bool idc::engine::resolve_function ( int32_t index ) {

	const function_def& item = functions [ static_cast < size_t > ( index ) ];
	node at;

	at.line = item.line;
	at.column = item.column;
	at.file = item.file;
	scope.clear ( );
	function_now = index;

	if ( item.method )
		declare ( this_name );

	for ( int32_t i = 0; i < item.param_count; i++ ) {

		int32_t name = items [ static_cast < size_t > ( item.first_param + i ) ];

		if ( find_local ( name ) >= 0 ) {

			base::writer message;

			message.add ( L"The parameter '" ).add ( name_of ( name ) ).add ( L"' is declared twice." );

			return resolve_error ( at, message.text ( ) );

		}

		declare ( name );

	}

	collect ( item.body );

	for ( int32_t i = 0; i < item.param_count; i++ ) {

		int32_t fallback = items [ static_cast < size_t > ( item.defaults + i ) ];

		if ( fallback >= 0 && !resolve_node ( fallback, false ) )
			return false;

	}

	if ( item.base_call >= 0 ) {

		const node& call = nodes [ static_cast < size_t > ( item.base_call ) ];
		const class_def& holder = classes [ static_cast < size_t > ( item.owner ) ];

		if ( holder.constructor != index || holder.base < 0 || classes [ static_cast < size_t > ( holder.base ) ].name != call.text )
			return resolve_error ( call, L"Only a constructor can call its direct base class constructor this way." );

		for ( int32_t i = 0; i < call.count; i++ ) {

			if ( !resolve_node ( items [ static_cast < size_t > ( call.first + i ) ], false ) )
				return false;

		}

		int32_t base_constructor = constructor_of ( holder.base );

		if ( base_constructor >= 0 && !check_arity ( call, base_constructor, call.count ) )
			return false;

	} else if ( item.owner >= 0 && classes [ static_cast < size_t > ( item.owner ) ].constructor == index && classes [ static_cast < size_t > ( item.owner ) ].base >= 0 ) {

		int32_t base_constructor = constructor_of ( classes [ static_cast < size_t > ( item.owner ) ].base );

		if ( base_constructor >= 0 && !check_arity ( at, base_constructor, 0 ) )
			return false;

	}

	if ( !resolve_node ( item.body, false ) )
		return false;

	functions [ static_cast < size_t > ( index ) ].slots = scope.count ( );

	return true;

}

bool idc::engine::resolve_name ( int32_t index, bool callee ) {

	node& item = nodes [ static_cast < size_t > ( index ) ];
	int32_t name = item.text;
	int32_t found = find_local ( name );

	if ( found >= 0 ) {

		item.type = node_kind::LOCAL;
		item.number = found;

		return true;

	}

	if ( ( found = find_global ( name ) ) >= 0 ) {

		item.type = node_kind::GLOBAL;
		item.number = found;

		return true;

	}

	if ( ( found = find_function ( name ) ) >= 0 ) {

		item.type = node_kind::FUNCTION_NAME;
		item.number = found;

		return true;

	}

	if ( ( found = find_class ( name ) ) >= 0 ) {

		item.type = node_kind::CLASS_NAME;
		item.number = found;

		return true;

	}

	if ( ( found = find_builtin ( name_of ( name ), name_length ( name ) ) ) >= 0 ) {

		item.type = node_kind::BUILTIN_NAME;
		item.number = found;

		return true;

	}

	if ( ( found = find_constant ( name_of ( name ), name_length ( name ) ) ) >= 0 ) {

		item.type = node_kind::NUMBER;
		item.number = constant_table [ found ].number;

		return true;

	}

	if ( callee )
		return true;

	if ( current && current->ready ( ) ) {

		for ( int32_t attempt = 0; attempt < 2; attempt++ ) {

			const wchar_t* text = name_of ( name );

			if ( attempt == 1 ) {

				if ( text [ 0 ] != L'_' || !text [ 1 ] )
					break;

				text++;

			}

			value args [ 1 ] = { make_text ( text ) };
			value result;
			base::writer ignored;

			if ( current->invoke ( L"locate", args, 1, result, ignored ) && result.is_long ( ) ) {

				node& target = nodes [ static_cast < size_t > ( index ) ];

				target.type = node_kind::NUMBER;
				target.number = result.number;

				return true;

			}

		}

	}

	base::writer message;

	message.add ( L"Variable '" ).add ( name_of ( name ) ).add ( L"' is undefined." );

	return resolve_error ( nodes [ static_cast < size_t > ( index ) ], message.text ( ) );

}

bool idc::engine::resolve_node ( int32_t index, bool callee ) {

	if ( index < 0 )
		return true;

	node_kind type = nodes [ static_cast < size_t > ( index ) ].type;

	if ( type == node_kind::NAME )
		return resolve_name ( index, callee );

	if ( type == node_kind::SELF ) {

		if ( function_now < 0 || !functions [ static_cast < size_t > ( function_now ) ].method )
			return resolve_error ( nodes [ static_cast < size_t > ( index ) ], L"'this' is only available inside class methods." );

		return true;

	}

	if ( type == node_kind::SCOPED_CALL ) {

		node& item = nodes [ static_cast < size_t > ( index ) ];
		int32_t owner = find_class ( item.text );

		if ( owner < 0 ) {

			base::writer message;

			message.add ( L"The class '" ).add ( name_of ( item.text ) ).add ( L"' isn't defined." );

			return resolve_error ( item, message.text ( ) );

		}

		int32_t method = find_method ( owner, item.extra );

		if ( method < 0 ) {

			base::writer message;

			message.add ( L"The class '" ).add ( name_of ( item.text ) ).add ( L"' has no method '" ).add ( name_of ( item.extra ) ).add ( L"'." );

			return resolve_error ( item, message.text ( ) );

		}

		item.number = method;

		if ( item.count < 1 )
			return resolve_error ( item, L"Calling a method by its full name needs 'this' as the first argument." );

		if ( !check_arity ( item, method, item.count - 1 ) )
			return false;

	}

	const node snapshot = nodes [ static_cast < size_t > ( index ) ];

	if ( type == node_kind::CALL ) {

		if ( !resolve_node ( snapshot.a, true ) )
			return false;

	} else {

		if ( !resolve_node ( snapshot.a, false ) )
			return false;

	}

	if ( !resolve_node ( snapshot.b, false ) || !resolve_node ( snapshot.c, false ) || !resolve_node ( snapshot.d, false ) )
		return false;

	for ( int32_t i = 0; i < snapshot.count; i++ ) {

		if ( !resolve_node ( items [ static_cast < size_t > ( snapshot.first + i ) ], false ) )
			return false;

	}

	const node& item = nodes [ static_cast < size_t > ( index ) ];

	if ( type == node_kind::CALL && item.a >= 0 ) {

		const node& callee_node = nodes [ static_cast < size_t > ( item.a ) ];

		if ( callee_node.type == node_kind::FUNCTION_NAME )
			return check_arity ( item, static_cast < int32_t > ( callee_node.number ), item.count );

		if ( callee_node.type == node_kind::CLASS_NAME ) {

			int32_t constructor = constructor_of ( static_cast < int32_t > ( callee_node.number ) );

			if ( constructor >= 0 )
				return check_arity ( item, constructor, item.count );

			if ( item.count )
				return resolve_error ( item, L"This class has no constructor that takes arguments." );

		}

	}

	if ( type == node_kind::ADDRESS_OF ) {

		node_kind inner = nodes [ static_cast < size_t > ( item.a ) ].type;

		if ( inner != node_kind::LOCAL && inner != node_kind::GLOBAL )
			return resolve_error ( item, L"& takes a reference to a variable." );

	}

	if ( type == node_kind::ASSIGNMENT || type == node_kind::PREFIX || type == node_kind::POSTFIX ) {

		const node& target = nodes [ static_cast < size_t > ( item.a ) ];

		if ( target.type != node_kind::LOCAL && target.type != node_kind::GLOBAL && target.type != node_kind::MEMBER && target.type != node_kind::INDEX && target.type != node_kind::SLICE )
			return resolve_error ( item, L"Only variables, attributes and slices can be assigned." );

	}

	return true;

}
