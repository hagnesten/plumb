#include "demangle/swift/printer/printer.h"

demangle::swift::printer::printer ( const parser& source, bool short_form ) : tree ( source ), brief ( short_form ) {

}

demangle::swift::kind demangle::swift::printer::type_of ( int32_t index ) const {

	return index >= 0 ? tree.nodes [ static_cast < size_t > ( index ) ].type : kind::none;

}

int32_t demangle::swift::printer::kid ( int32_t index, int32_t which ) const {

	if ( index < 0 || which < 0 || which >= count ( index ) )
		return -1;

	return tree.nodes [ static_cast < size_t > ( index ) ].kids [ static_cast < size_t > ( which ) ];

}

int32_t demangle::swift::printer::count ( int32_t index ) const {

	return index >= 0 ? tree.nodes [ static_cast < size_t > ( index ) ].kids.count ( ) : 0;

}

int32_t demangle::swift::printer::find ( int32_t index, kind wanted ) const {

	for ( int32_t i = 0; i < count ( index ); i++ ) {

		if ( type_of ( kid ( index, i ) ) == wanted )
			return kid ( index, i );

	}

	return -1;

}

bool demangle::swift::printer::named ( int32_t index, const char* module, const char* name ) const {

	if ( type_of ( index ) == kind::type )
		index = kid ( index, 0 );

	int32_t owner = kid ( index, 0 );
	int32_t label = kid ( index, 1 );

	if ( type_of ( owner ) != kind::module || label < 0 )
		return false;

	const node& first = tree.nodes [ static_cast < size_t > ( owner ) ];
	const node& second = tree.nodes [ static_cast < size_t > ( label ) ];
	int32_t m = 0;
	int32_t n = 0;

	while ( module [ m ] )
		m++;

	while ( name [ n ] )
		n++;

	if ( first.length != m || second.length != n )
		return false;

	for ( int32_t i = 0; i < m; i++ ) {

		if ( tree.text_of ( owner ) [ i ] != module [ i ] )
			return false;

	}

	for ( int32_t i = 0; i < n; i++ ) {

		if ( tree.text_of ( label ) [ i ] != name [ i ] )
			return false;

	}

	return true;

}

void demangle::swift::printer::text ( int32_t index ) {

	if ( index >= 0 )
		out.add ( tree.text_of ( index ), tree.nodes [ static_cast < size_t > ( index ) ].length );

}

void demangle::swift::printer::param_name ( uint64_t depth, uint64_t position ) {

	char letters [ 16 ];
	int32_t n = 0;

	do {

		letters [ n++ ] = static_cast < char > ( 'A' + position % 26 );
		position /= 26;

	} while ( position && n < 15 );

	out.add ( letters, n );

	if ( depth )
		out.number ( depth );

}

void demangle::swift::printer::signature ( int32_t index ) {

	out.add ( '<' );

	bool first = true;
	int32_t depth = 0;

	for ( int32_t i = 0; i < count ( index ); i++ ) {

		int32_t item = kid ( index, i );

		if ( type_of ( item ) != kind::param_count )
			continue;

		for ( uint64_t k = 0; k < tree.nodes [ static_cast < size_t > ( item ) ].value; k++ ) {

			out.add ( first ? "" : ", " );
			param_name ( static_cast < uint64_t > ( depth ), k );
			first = false;

		}

		depth++;

	}

	bool where = false;

	for ( int32_t i = 0; i < count ( index ); i++ ) {

		int32_t item = kid ( index, i );

		if ( type_of ( item ) != kind::requirement )
			continue;

		out.add ( where ? ", " : " where " );
		where = true;
		type ( kid ( item, 0 ) );

		uint64_t constraint = tree.nodes [ static_cast < size_t > ( item ) ].value;

		out.add ( constraint == 's' ? " == " : ": " );
		type ( kid ( item, 1 ) );

	}

	out.add ( '>' );

}

void demangle::swift::printer::parameters ( int32_t function, int32_t labels ) {

	int32_t arguments = find ( function, kind::arguments );
	int32_t params = kid ( kid ( arguments, 0 ), 0 );
	bool labelled = count ( labels ) > 0;

	out.add ( '(' );

	if ( type_of ( params ) == kind::tuple ) {

		for ( int32_t i = 0; i < count ( params ); i++ ) {

			int32_t element = kid ( params, i );
			int32_t name = find ( element, kind::element_name );
			int32_t label = labelled ? kid ( labels, i ) : -1;

			out.add ( i ? ", " : "" );

			if ( labelled ) {

				if ( type_of ( label ) == kind::identifier )
					text ( label );
				else
					out.add ( '_' );

				out.add ( ": " );

			} else if ( name >= 0 ) {

				text ( name );
				out.add ( ": " );

			}

			type ( find ( element, kind::type ) );

			if ( tree.nodes [ static_cast < size_t > ( element ) ].value )
				out.add ( "..." );

		}

	} else if ( params >= 0 ) {

		if ( labelled ) {

			if ( type_of ( kid ( labels, 0 ) ) == kind::identifier )
				text ( kid ( labels, 0 ) );
			else
				out.add ( '_' );

			out.add ( ": " );

		}

		type ( params );

	}

	out.add ( ')' );

}

void demangle::swift::printer::function_signature ( int32_t value, int32_t labels, bool result ) {

	int32_t function = value;

	if ( type_of ( function ) == kind::type )
		function = kid ( function, 0 );

	if ( type_of ( function ) == kind::generic_type ) {

		signature ( kid ( function, 0 ) );
		function = kid ( kid ( function, 1 ), 0 );

	}

	if ( type_of ( function ) != kind::function_type ) {

		type ( function );

		return;

	}

	parameters ( function, labels );

	if ( find ( function, kind::async ) >= 0 )
		out.add ( " async" );

	if ( find ( function, kind::throws ) >= 0 )
		out.add ( " throws" );

	if ( result ) {

		out.add ( " -> " );
		type ( kid ( find ( function, kind::result ), 0 ) );

	}

}

void demangle::swift::printer::type ( int32_t index ) {

	if ( depth >= 256 )
		return;

	depth++;
	type_body ( index );
	depth--;

}

void demangle::swift::printer::type_body ( int32_t index ) {

	switch ( type_of ( index ) ) {

		case kind::type:
			type ( kid ( index, 0 ) );
			break;

		case kind::module:
		case kind::identifier:
		case kind::builtin:
			text ( index );
			break;

		case kind::klass:
		case kind::structure:
		case kind::enumeration:
		case kind::protocol:
		case kind::type_alias:
			context ( kid ( index, 0 ) );
			out.add ( '.' );
			text ( kid ( index, 1 ) );
			break;

		case kind::extension:
			out.add ( "(extension in " );
			text ( kid ( index, 0 ) );
			out.add ( "):" );
			type ( kid ( index, 1 ) );
			break;

		case kind::bound_generic: {

			int32_t nominal = kid ( index, 0 );
			int32_t arguments = count ( index ) - 1;

			if ( arguments == 1 && named ( nominal, "Swift", "Optional" ) ) {

				bool wrap = type_of ( kid ( kid ( index, 1 ), 0 ) ) == kind::function_type;

				out.add ( wrap ? "(" : "" );
				type ( kid ( index, 1 ) );
				out.add ( wrap ? ")?" : "?" );

			} else if ( arguments == 1 && named ( nominal, "Swift", "Array" ) ) {

				out.add ( '[' );
				type ( kid ( index, 1 ) );
				out.add ( ']' );

			} else if ( arguments == 2 && named ( nominal, "Swift", "Dictionary" ) ) {

				out.add ( '[' );
				type ( kid ( index, 1 ) );
				out.add ( " : " );
				type ( kid ( index, 2 ) );
				out.add ( ']' );

			} else {

				type ( nominal );
				out.add ( '<' );

				for ( int32_t i = 1; i < count ( index ); i++ ) {

					out.add ( i > 1 ? ", " : "" );
					type ( kid ( index, i ) );

				}

				out.add ( '>' );

			}

			break;

		}

		case kind::tuple:
			out.add ( '(' );

			for ( int32_t i = 0; i < count ( index ); i++ ) {

				int32_t element = kid ( index, i );
				int32_t name = find ( element, kind::element_name );

				out.add ( i ? ", " : "" );

				if ( name >= 0 ) {

					text ( name );
					out.add ( ": " );

				}

				type ( find ( element, kind::type ) );

				if ( tree.nodes [ static_cast < size_t > ( element ) ].value )
					out.add ( "..." );

			}

			out.add ( ')' );
			break;

		case kind::function_type:
			function_signature ( index, -1, true );
			break;

		case kind::generic_type:
			function_signature ( index, -1, true );
			break;

		case kind::metatype:
			type ( kid ( index, 0 ) );
			out.add ( ".Type" );
			break;

		case kind::protocol_list:
			if ( !count ( index ) )
				out.add ( tree.nodes [ static_cast < size_t > ( index ) ].value ? "AnyObject" : "Any" );

			for ( int32_t i = 0; i < count ( index ); i++ ) {

				out.add ( i ? " & " : "" );
				type ( kid ( index, i ) );

			}

			break;

		case kind::inout:
		case kind::shared:
		case kind::owned:
		case kind::weak:
		case kind::unowned: {

			kind which = type_of ( index );

			out.add ( which == kind::inout ? "inout " : ( which == kind::shared ? "__shared " : ( which == kind::owned ? "__owned " : ( which == kind::weak ? "weak " : "unowned " ) ) ) );
			type ( kid ( index, 0 ) );
			break;

		}

		case kind::generic_param:
			param_name ( tree.nodes [ static_cast < size_t > ( index ) ].value, tree.nodes [ static_cast < size_t > ( index ) ].extra );
			break;

		case kind::prefix:
			text ( index );
			type ( kid ( index, 0 ) );
			break;

		case kind::function:
		case kind::variable:
		case kind::subscript:
		case kind::accessor:
		case kind::constructor:
		case kind::allocator:
		case kind::destructor:
		case kind::deallocator:
		case kind::ivar_destroyer:
		case kind::ivar_initializer:
		case kind::initializer:
		case kind::default_argument:
		case kind::closure:
		case kind::implicit_closure:
		case kind::statics:
		case kind::witness:
		case kind::conformance:
			entity ( index, false );
			break;

		default:
			break;

	}

}

void demangle::swift::printer::context ( int32_t index ) {

	switch ( type_of ( index ) ) {

		case kind::module:
		case kind::klass:
		case kind::structure:
		case kind::enumeration:
		case kind::protocol:
		case kind::type_alias:
		case kind::extension:
		case kind::type:
			type ( index );
			break;

		default:
			entity ( index, false );
			break;

	}

}

void demangle::swift::printer::entity ( int32_t index, bool top ) {

	if ( depth >= 256 )
		return;

	depth++;
	entity_body ( index, top );
	depth--;

}

void demangle::swift::printer::entity_body ( int32_t index, bool top ) {

	bool short_form = top && brief;
	kind which = type_of ( index );
	int32_t labels = find ( index, kind::label_list );
	int32_t value = find ( index, kind::type );

	switch ( which ) {

		case kind::function: {

			context ( kid ( index, 0 ) );
			out.add ( '.' );

			int32_t name = kid ( index, 1 );

			text ( name );

			if ( type_of ( name ) == kind::operator_name ) {

				uint64_t fixity = tree.nodes [ static_cast < size_t > ( name ) ].value;

				out.add ( fixity == 'i' ? " infix" : ( fixity == 'p' ? " prefix" : " postfix" ) );

			}

			function_signature ( value, labels, !short_form );
			break;

		}

		case kind::variable:
			context ( kid ( index, 0 ) );
			out.add ( '.' );
			text ( kid ( index, 1 ) );

			if ( !short_form ) {

				out.add ( " : " );
				type ( value );

			}

			break;

		case kind::subscript:
			context ( kid ( index, 0 ) );
			out.add ( ".subscript" );

			if ( !short_form ) {

				out.add ( " : " );
				function_signature ( value, labels, true );

			}

			break;

		case kind::accessor: {

			int32_t inner = kid ( index, 0 );
			int32_t inner_type = find ( inner, kind::type );
			char c = static_cast < char > ( tree.nodes [ static_cast < size_t > ( index ) ].value );
			const char* label = c == 'g' || c == 'G' ? "getter" : ( c == 's' ? "setter" : ( c == 'M' ? "modify" : ( c == 'r' ? "read" : ( c == 'w' ? "willset" : ( c == 'W' ? "didset" : ( c == 'm' ? "materializeForSet" : "addressor" ) ) ) ) ) );

			context ( kid ( inner, 0 ) );
			out.add ( '.' );

			if ( type_of ( inner ) == kind::subscript )
				out.add ( "subscript" );
			else
				text ( kid ( inner, 1 ) );

			out.add ( '.' );
			out.add ( label );

			if ( !short_form ) {

				out.add ( " : " );

				if ( type_of ( inner ) == kind::subscript )
					function_signature ( inner_type, find ( inner, kind::label_list ), true );
				else
					type ( inner_type );

			}

			break;

		}

		case kind::constructor:
		case kind::allocator:
			context ( kid ( index, 0 ) );
			out.add ( which == kind::allocator && type_of ( kid ( index, 0 ) ) == kind::klass ? ".__allocating_init" : ".init" );
			function_signature ( value, labels, !short_form );
			break;

		case kind::destructor:
		case kind::deallocator:
		case kind::ivar_destroyer:
		case kind::ivar_initializer:
			context ( kid ( index, 0 ) );
			out.add ( which == kind::destructor ? ".deinit" : ( which == kind::deallocator ? ".__deallocating_deinit" : ( which == kind::ivar_destroyer ? ".__ivar_destroyer" : ".__ivar_initializer" ) ) );
			break;

		case kind::initializer:
			out.add ( "variable initialization expression of " );
			context ( kid ( index, 0 ) );
			break;

		case kind::default_argument:
			out.add ( "default argument " );
			out.number ( tree.nodes [ static_cast < size_t > ( index ) ].value );
			out.add ( " of " );
			context ( kid ( index, 0 ) );
			break;

		case kind::closure:
		case kind::implicit_closure:
			out.add ( which == kind::closure ? "closure #" : "implicit closure #" );
			out.number ( tree.nodes [ static_cast < size_t > ( index ) ].value + 1 );
			out.add ( " in " );
			context ( kid ( index, 0 ) );
			break;

		case kind::statics:
			out.add ( "static " );
			entity ( kid ( index, 0 ), top );
			break;

		case kind::prefix:
			text ( index );

			if ( count ( index ) ) {

				int32_t inner = kid ( index, 0 );

				if ( type_of ( inner ) == kind::type )
					type ( inner );
				else
					entity ( inner, top && type_of ( inner ) != kind::conformance );

			}

			break;

		case kind::witness:
			out.add ( "protocol witness for " );
			entity ( kid ( index, 1 ), false );
			out.add ( " in conformance " );
			entity ( kid ( index, 0 ), false );
			break;

		case kind::conformance:
			type ( kid ( index, 0 ) );
			out.add ( " : " );
			type ( kid ( index, 1 ) );
			out.add ( " in " );
			text ( kid ( index, 2 ) );
			break;

		case kind::global:
			for ( int32_t pass = 0; pass < 2; pass++ ) {

				for ( int32_t i = 0; i < count ( index ); i++ ) {

					int32_t item = kid ( index, i );
					bool attribute = type_of ( item ) == kind::prefix && !count ( item );

					if ( attribute == ( pass == 0 ) )
						entity ( item, top );

				}

			}

			break;

		default:
			type ( index );
			break;

	}

}

void demangle::swift::printer::run ( ) {

	entity ( tree.root, true );

}