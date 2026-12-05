#include "demangle/swift/parser/parser.h"

demangle::swift::parser::parser ( const char* value, int32_t count ) : text ( value ), length ( count ) {

}

char demangle::swift::parser::peek ( ) const {

	return at < length ? text [ at ] : 0;

}

char demangle::swift::parser::next ( ) {

	return at < length ? text [ at++ ] : 0;

}

bool demangle::swift::parser::eat ( char value ) {

	if ( peek ( ) != value || !value )
		return false;

	at++;

	return true;

}

int32_t demangle::swift::parser::make ( kind type ) {

	if ( nodes.count ( ) >= node_limit ) {

		failed = true;

		return -1;

	}

	node& made = nodes.emplace ( );

	made.type = type;

	return nodes.count ( ) - 1;

}

int32_t demangle::swift::parser::make_text ( kind type, const char* value, int32_t count ) {

	int32_t made = make ( type );

	if ( made < 0 )
		return -1;

	nodes [ static_cast < size_t > ( made ) ].text = chars.count ( );
	nodes [ static_cast < size_t > ( made ) ].length = count;

	for ( int32_t i = 0; i < count; i++ )
		chars.push ( value [ i ] );

	return made;

}

int32_t demangle::swift::parser::make_type ( int32_t child ) {

	if ( child < 0 )
		return -1;

	int32_t made = make ( kind::type );

	add ( made, child );

	return made;

}

void demangle::swift::parser::add ( int32_t parent, int32_t child ) {

	if ( parent >= 0 && child >= 0 )
		nodes [ static_cast < size_t > ( parent ) ].kids.push ( child );

}

demangle::swift::kind demangle::swift::parser::type_of ( int32_t index ) const {

	return index >= 0 ? nodes [ static_cast < size_t > ( index ) ].type : kind::none;

}

int32_t demangle::swift::parser::kid ( int32_t index, int32_t which ) const {

	if ( index < 0 || which < 0 || which >= nodes [ static_cast < size_t > ( index ) ].kids.count ( ) )
		return -1;

	return nodes [ static_cast < size_t > ( index ) ].kids [ static_cast < size_t > ( which ) ];

}

const char* demangle::swift::parser::text_of ( int32_t index ) const {

	return chars.data ( ) + nodes [ static_cast < size_t > ( index ) ].text;

}

void demangle::swift::parser::push ( int32_t index ) {

	if ( index >= 0 )
		stack.push ( index );

}

int32_t demangle::swift::parser::pop ( ) {

	if ( stack.empty ( ) )
		return -1;

	int32_t value = stack.back ( );

	stack.pop ( );

	return value;

}

int32_t demangle::swift::parser::top_kind ( ) const {

	return stack.empty ( ) ? -1 : static_cast < int32_t > ( nodes [ static_cast < size_t > ( stack.back ( ) ) ].type );

}

int32_t demangle::swift::parser::pop_kind ( kind wanted ) {

	if ( top_kind ( ) != static_cast < int32_t > ( wanted ) )
		return -1;

	return pop ( );

}

bool demangle::swift::parser::is_context ( kind value ) {

	switch ( value ) {

		case kind::module:
		case kind::klass:
		case kind::structure:
		case kind::enumeration:
		case kind::protocol:
		case kind::type_alias:
		case kind::extension:
		case kind::function:
		case kind::variable:
		case kind::subscript:
		case kind::accessor:
		case kind::constructor:
		case kind::allocator:
		case kind::destructor:
		case kind::deallocator:
		case kind::closure:
		case kind::implicit_closure:
		case kind::initializer:
		case kind::default_argument:
		case kind::statics:
			return true;

		default:
			return false;

	}

}

bool demangle::swift::parser::is_decl_name ( kind value ) {

	return value == kind::identifier || value == kind::operator_name;

}

int32_t demangle::swift::parser::pop_module ( ) {

	if ( top_kind ( ) == static_cast < int32_t > ( kind::identifier ) ) {

		int32_t source = pop ( );
		int32_t made = make ( kind::module );

		if ( made < 0 )
			return -1;

		nodes [ static_cast < size_t > ( made ) ].text = nodes [ static_cast < size_t > ( source ) ].text;
		nodes [ static_cast < size_t > ( made ) ].length = nodes [ static_cast < size_t > ( source ) ].length;

		return made;

	}

	return pop_kind ( kind::module );

}

int32_t demangle::swift::parser::pop_context ( ) {

	int32_t module = pop_module ( );

	if ( module >= 0 )
		return module;

	if ( top_kind ( ) == static_cast < int32_t > ( kind::type ) ) {

		int32_t type = pop ( );
		int32_t child = kid ( type, 0 );

		if ( nodes [ static_cast < size_t > ( type ) ].kids.count ( ) != 1 || !is_context ( type_of ( child ) ) )
			return -1;

		return child;

	}

	if ( top_kind ( ) >= 0 && is_context ( static_cast < kind > ( top_kind ( ) ) ) )
		return pop ( );

	return -1;

}

int32_t demangle::swift::parser::pop_decl_name ( ) {

	if ( top_kind ( ) >= 0 && is_decl_name ( static_cast < kind > ( top_kind ( ) ) ) )
		return pop ( );

	return -1;

}

int32_t demangle::swift::parser::pop_entity ( ) {

	if ( top_kind ( ) >= 0 && ( top_kind ( ) == static_cast < int32_t > ( kind::type ) || is_context ( static_cast < kind > ( top_kind ( ) ) ) ) )
		return pop ( );

	return -1;

}

int32_t demangle::swift::parser::pop_protocol ( ) {

	if ( top_kind ( ) != static_cast < int32_t > ( kind::type ) )
		return -1;

	int32_t type = stack.back ( );

	if ( type_of ( kid ( type, 0 ) ) != kind::protocol && type_of ( kid ( type, 0 ) ) != kind::protocol_list )
		return -1;

	return pop ( );

}

int32_t demangle::swift::parser::pop_type_child ( ) {

	int32_t type = pop_kind ( kind::type );

	return kid ( type, 0 );

}

int32_t demangle::swift::parser::pop_params ( kind which ) {

	int32_t type = -1;

	if ( pop_kind ( kind::empty_list ) >= 0 )
		type = make_type ( make ( kind::tuple ) );
	else
		type = pop_kind ( kind::type );

	if ( type < 0 )
		return -1;

	int32_t made = make ( which );

	add ( made, type );

	return made;

}

int32_t demangle::swift::parser::pop_function_type ( kind which ) {

	int32_t made = make ( which );

	add ( made, pop_kind ( kind::throws ) );
	add ( made, pop_kind ( kind::sendable ) );
	add ( made, pop_kind ( kind::async ) );

	int32_t arguments = pop_params ( kind::arguments );
	int32_t result = pop_params ( kind::result );

	if ( arguments < 0 || result < 0 )
		return -1;

	add ( made, arguments );
	add ( made, result );

	return make_type ( made );

}

int32_t demangle::swift::parser::pop_labels ( int32_t type ) {

	if ( pop_kind ( kind::empty_list ) >= 0 )
		return make ( kind::label_list );

	int32_t function = kid ( type, 0 );

	if ( type_of ( function ) == kind::generic_type )
		function = kid ( kid ( function, 1 ), 0 );

	if ( type_of ( function ) != kind::function_type )
		return -1;

	int32_t arguments = -1;

	for ( int32_t i = 0; i < nodes [ static_cast < size_t > ( function ) ].kids.count ( ); i++ ) {

		if ( type_of ( kid ( function, i ) ) == kind::arguments )
			arguments = kid ( function, i );

	}

	int32_t params = kid ( kid ( arguments, 0 ), 0 );

	if ( params < 0 )
		return -1;

	int32_t count = type_of ( params ) == kind::tuple ? nodes [ static_cast < size_t > ( params ) ].kids.count ( ) : 1;

	if ( !count )
		return -1;

	int32_t list = make ( kind::label_list );
	bool labelled = false;
	base::list < int32_t > labels;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t label = top_kind ( ) == static_cast < int32_t > ( kind::identifier ) || top_kind ( ) == static_cast < int32_t > ( kind::first_marker ) ? pop ( ) : -1;

		if ( label < 0 )
			return -1;

		labelled = labelled || type_of ( label ) == kind::identifier;
		labels.push ( label );

	}

	if ( !labelled )
		return list;

	for ( int32_t i = labels.count ( ) - 1; i >= 0; i-- )
		add ( list, labels [ static_cast < size_t > ( i ) ] );

	return list;

}

int32_t demangle::swift::parser::pop_conformance ( ) {

	pop_kind ( kind::generic_signature );

	int32_t module = pop_module ( );
	int32_t protocol = pop_protocol ( );
	int32_t type = pop_kind ( kind::type );

	if ( module < 0 || protocol < 0 || type < 0 )
		return -1;

	int32_t made = make ( kind::conformance );

	add ( made, type );
	add ( made, protocol );
	add ( made, module );

	return made;

}

int64_t demangle::swift::parser::natural ( ) {

	if ( peek ( ) < '0' || peek ( ) > '9' )
		return -1;

	int64_t value = 0;

	while ( peek ( ) >= '0' && peek ( ) <= '9' ) {

		value = value * 10 + ( next ( ) - '0' );

		if ( value > 0x7FFFFFFF )
			return -1;

	}

	return value;

}

bool demangle::swift::parser::index ( uint64_t& value ) {

	if ( eat ( '_' ) ) {

		value = 0;

		return true;

	}

	int64_t number = natural ( );

	if ( number < 0 || !eat ( '_' ) )
		return false;

	value = static_cast < uint64_t > ( number ) + 1;

	return true;

}

int32_t demangle::swift::parser::identifier ( ) {

	bool words_used = false;
	bool punycode = false;

	if ( peek ( ) < '0' || peek ( ) > '9' )
		return -1;

	if ( peek ( ) == '0' ) {

		next ( );

		if ( eat ( '0' ) )
			punycode = true;
		else
			words_used = true;

	}

	if ( punycode )
		return -1;

	base::list < char > value;

	do {

		while ( words_used && ( ( peek ( ) >= 'a' && peek ( ) <= 'z' ) || ( peek ( ) >= 'A' && peek ( ) <= 'Z' ) ) ) {

			char c = next ( );
			int32_t word = 0;

			if ( c >= 'a' && c <= 'z' )
				word = c - 'a';
			else {

				word = c - 'A';
				words_used = false;

			}

			if ( word >= words )
				return -1;

			for ( int32_t k = 0; k < word_length [ word ]; k++ )
				value.push ( chars [ static_cast < size_t > ( word_at [ word ] + k ) ] );

		}

		if ( eat ( '0' ) )
			break;

		int64_t count = natural ( );

		if ( count <= 0 || at + count > length )
			return -1;

		int32_t slice = chars.count ( );

		for ( int64_t k = 0; k < count; k++ ) {

			chars.push ( text [ at + k ] );
			value.push ( text [ at + k ] );

		}

		int32_t start = -1;

		for ( int32_t k = 0; k <= count; k++ ) {

			char c = k < count ? text [ at + k ] : 0;

			if ( start >= 0 ) {

				char previous = text [ at + k - 1 ];
				bool end = c == '_' || !c || ( !( previous >= 'A' && previous <= 'Z' ) && c >= 'A' && c <= 'Z' );

				if ( end ) {

					if ( k - start >= 2 && words < 26 ) {

						word_at [ words ] = slice + start;
						word_length [ words ] = k - start;
						words++;

					}

					start = -1;

				}

			}

			if ( start < 0 && c && c != '_' && !( c >= '0' && c <= '9' ) )
				start = k;

		}

		at += static_cast < int32_t > ( count );

	} while ( words_used );

	if ( value.empty ( ) )
		return -1;

	int32_t made = make_text ( kind::identifier, value.data ( ), value.count ( ) );

	substitutions.push ( made );

	return made;

}

int32_t demangle::swift::parser::operator_identifier ( ) {

	int32_t source = pop_kind ( kind::identifier );

	if ( source < 0 )
		return -1;

	base::list < char > value;
	const node& item = nodes [ static_cast < size_t > ( source ) ];

	for ( int32_t i = 0; i < item.length; i++ ) {

		const char* mapped = operator_character ( chars [ static_cast < size_t > ( item.text + i ) ] );

		if ( !mapped )
			return -1;

		value.push ( mapped [ 0 ] );

	}

	char fixity = next ( );

	if ( fixity != 'i' && fixity != 'p' && fixity != 'P' )
		return -1;

	int32_t made = make_text ( kind::operator_name, value.data ( ), value.count ( ) );

	if ( made >= 0 )
		nodes [ static_cast < size_t > ( made ) ].value = static_cast < uint64_t > ( fixity );

	return made;

}

int32_t demangle::swift::parser::local_name ( ) {

	if ( eat ( 'L' ) ) {

		int32_t discriminator = pop_kind ( kind::identifier );
		int32_t name = pop_decl_name ( );

		if ( discriminator < 0 || name < 0 )
			return -1;

		base::list < char > value;

		value.push ( '(' );

		for ( int32_t i = 0; i < nodes [ static_cast < size_t > ( name ) ].length; i++ )
			value.push ( chars [ static_cast < size_t > ( nodes [ static_cast < size_t > ( name ) ].text + i ) ] );

		const char* in = " in ";

		for ( int32_t i = 0; in [ i ]; i++ )
			value.push ( in [ i ] );

		for ( int32_t i = 0; i < nodes [ static_cast < size_t > ( discriminator ) ].length; i++ )
			value.push ( chars [ static_cast < size_t > ( nodes [ static_cast < size_t > ( discriminator ) ].text + i ) ] );

		value.push ( ')' );

		return make_text ( kind::identifier, value.data ( ), value.count ( ) );

	}

	uint64_t position = 0;

	if ( !index ( position ) )
		return -1;

	int32_t name = pop_decl_name ( );

	if ( name < 0 )
		return -1;

	base::list < char > value;

	for ( int32_t i = 0; i < nodes [ static_cast < size_t > ( name ) ].length; i++ )
		value.push ( chars [ static_cast < size_t > ( nodes [ static_cast < size_t > ( name ) ].text + i ) ] );

	char digits [ 24 ];
	int32_t n = 0;
	uint64_t shown = position + 1;

	do {

		digits [ n++ ] = static_cast < char > ( '0' + shown % 10 );
		shown /= 10;

	} while ( shown );

	value.push ( ' ' );
	value.push ( '#' );

	while ( n )
		value.push ( digits [ --n ] );

	return make_text ( kind::identifier, value.data ( ), value.count ( ) );

}

int32_t demangle::swift::parser::any_generic ( kind which ) {

	int32_t name = pop_decl_name ( );
	int32_t context = pop_context ( );

	if ( name < 0 || context < 0 )
		return -1;

	int32_t made = make ( which );

	add ( made, context );
	add ( made, name );

	int32_t type = make_type ( made );

	substitutions.push ( type );

	return type;

}

int32_t demangle::swift::parser::standard ( ) {

	char c = next ( );

	if ( c == 'o' )
		return make_text ( kind::module, "__C", 3 );

	if ( c == 'C' )
		return make_text ( kind::module, "__C_Synthesized", 15 );

	if ( c == 'g' ) {

		int32_t wrapped = pop_kind ( kind::type );

		if ( wrapped < 0 )
			return -1;

		int32_t swift_module = make_text ( kind::module, "Swift", 5 );
		int32_t optional = make ( kind::enumeration );

		add ( optional, swift_module );
		add ( optional, make_text ( kind::identifier, "Optional", 8 ) );

		int32_t bound = make ( kind::bound_generic );

		add ( bound, make_type ( optional ) );
		add ( bound, wrapped );

		int32_t type = make_type ( bound );

		substitutions.push ( type );

		return type;

	}

	at--;

	int64_t repeat = natural ( );
	kind which = kind::none;
	const char* name = standard_type ( next ( ), which );

	if ( !name || repeat > 64 )
		return -1;

	int32_t length_of = 0;

	while ( name [ length_of ] )
		length_of++;

	int32_t nominal = make ( which );

	add ( nominal, make_text ( kind::module, "Swift", 5 ) );
	add ( nominal, make_text ( kind::identifier, name, length_of ) );

	int32_t type = make_type ( nominal );

	for ( int64_t i = 1; i < repeat; i++ )
		push ( type );

	return type;

}

int32_t demangle::swift::parser::multi_substitution ( ) {

	int64_t repeat = -1;

	for ( ;; ) {

		char c = next ( );

		if ( !c )
			return -1;

		if ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) ) {

			int32_t which = c >= 'a' ? c - 'a' : c - 'A';

			if ( which >= substitutions.count ( ) || repeat > 2048 )
				return -1;

			int32_t found = substitutions [ static_cast < size_t > ( which ) ];

			for ( int64_t i = 1; i < repeat; i++ )
				push ( found );

			if ( c >= 'A' && c <= 'Z' )
				return found;

			push ( found );
			repeat = -1;

			continue;

		}

		if ( c == '_' ) {

			int64_t which = repeat + 27;

			if ( which < 0 || which >= substitutions.count ( ) )
				return -1;

			return substitutions [ static_cast < size_t > ( which ) ];

		}

		at--;
		repeat = natural ( );

		if ( repeat < 0 )
			return -1;

	}

}

int32_t demangle::swift::parser::bound_generic ( ) {

	base::list < int32_t > first;
	bool started = false;

	for ( ;; ) {

		base::list < int32_t > types;
		int32_t type = -1;

		while ( ( type = pop_kind ( kind::type ) ) >= 0 )
			types.push ( type );

		if ( !started ) {

			for ( int32_t i = types.count ( ) - 1; i >= 0; i-- )
				first.push ( types [ static_cast < size_t > ( i ) ] );

			started = true;

		}

		if ( pop_kind ( kind::empty_list ) >= 0 )
			break;

		if ( pop_kind ( kind::first_marker ) < 0 )
			return -1;

	}

	int32_t nominal = pop_kind ( kind::type );

	if ( nominal < 0 )
		return -1;

	int32_t bound = make ( kind::bound_generic );

	add ( bound, nominal );

	for ( int32_t item : first )
		add ( bound, item );

	int32_t type = make_type ( bound );

	substitutions.push ( type );

	return type;

}

int32_t demangle::swift::parser::tuple ( ) {

	int32_t root = make ( kind::tuple );

	if ( pop_kind ( kind::empty_list ) < 0 ) {

		base::list < int32_t > elements;
		bool first = false;

		do {

			first = pop_kind ( kind::first_marker ) >= 0;

			int32_t element = make ( kind::tuple_element );

			if ( pop_kind ( kind::variadic ) >= 0 )
				nodes [ static_cast < size_t > ( element ) ].value = 1;

			int32_t name = pop_kind ( kind::identifier );

			if ( name >= 0 ) {

				int32_t label = make ( kind::element_name );

				nodes [ static_cast < size_t > ( label ) ].text = nodes [ static_cast < size_t > ( name ) ].text;
				nodes [ static_cast < size_t > ( label ) ].length = nodes [ static_cast < size_t > ( name ) ].length;
				add ( element, label );

			}

			int32_t type = pop_kind ( kind::type );

			if ( type < 0 )
				return -1;

			add ( element, type );
			elements.push ( element );

		} while ( !first );

		for ( int32_t i = elements.count ( ) - 1; i >= 0; i-- )
			add ( root, elements [ static_cast < size_t > ( i ) ] );

	}

	return make_type ( root );

}

int32_t demangle::swift::parser::plain_function ( ) {

	int32_t signature = pop_kind ( kind::generic_signature );
	int32_t type = pop_function_type ( kind::function_type );

	if ( type < 0 )
		return -1;

	int32_t labels = pop_labels ( type );

	if ( signature >= 0 ) {

		int32_t generic = make ( kind::generic_type );

		add ( generic, signature );
		add ( generic, type );
		type = make_type ( generic );

	}

	int32_t name = pop_decl_name ( );
	int32_t context = pop_context ( );

	if ( name < 0 || context < 0 )
		return -1;

	int32_t made = make ( kind::function );

	add ( made, context );
	add ( made, name );
	add ( made, labels );
	add ( made, type );

	return made;

}

int32_t demangle::swift::parser::entity ( kind which ) {

	int32_t type = pop_kind ( kind::type );
	int32_t labels = pop_labels ( type );
	int32_t name = pop_decl_name ( );
	int32_t context = pop_context ( );

	if ( type < 0 || name < 0 || context < 0 )
		return -1;

	int32_t made = make ( which );

	add ( made, context );
	add ( made, name );
	add ( made, labels );
	add ( made, type );
	substitutions.push ( made );

	return made;

}

int32_t demangle::swift::parser::accessor ( int32_t child ) {

	if ( child < 0 )
		return -1;

	char c = next ( );

	if ( c == 'p' )
		return child;

	if ( c != 'g' && c != 's' && c != 'M' && c != 'r' && c != 'w' && c != 'W' && c != 'm' && c != 'G' && c != 'a' && c != 'l' )
		return -1;

	if ( c == 'a' || c == 'l' ) {

		char kind_of = next ( );

		if ( kind_of != 'O' && kind_of != 'o' && kind_of != 'p' && kind_of != 'u' )
			return -1;

	}

	int32_t made = make ( kind::accessor );

	nodes [ static_cast < size_t > ( made ) ].value = static_cast < uint64_t > ( c );
	add ( made, child );

	return made;

}

int32_t demangle::swift::parser::subscript ( ) {

	int32_t type = pop_kind ( kind::type );
	int32_t labels = pop_labels ( type );
	int32_t context = pop_context ( );

	if ( type < 0 || context < 0 )
		return -1;

	int32_t made = make ( kind::subscript );

	add ( made, context );
	add ( made, labels );
	add ( made, type );

	return accessor ( made );

}

int32_t demangle::swift::parser::function_entity ( ) {

	char c = next ( );
	kind which = kind::none;
	int32_t arguments = 0;

	switch ( c ) {

		case 'D': which = kind::deallocator; break;
		case 'd': which = kind::destructor; break;
		case 'E': which = kind::ivar_destroyer; break;
		case 'e': which = kind::ivar_initializer; break;
		case 'i': which = kind::initializer; break;
		case 'C': which = kind::allocator; arguments = 1; break;
		case 'c': which = kind::constructor; arguments = 1; break;
		case 'U': which = kind::closure; arguments = 2; break;
		case 'u': which = kind::implicit_closure; arguments = 2; break;
		case 'A': which = kind::default_argument; arguments = 3; break;
		default: return -1;

	}

	int32_t type = -1;
	int32_t labels = -1;
	uint64_t position = 0;

	if ( arguments == 1 ) {

		type = pop_kind ( kind::type );
		labels = pop_labels ( type );

		if ( type < 0 )
			return -1;

	} else if ( arguments == 2 ) {

		if ( !index ( position ) )
			return -1;

		type = pop_kind ( kind::type );

	} else if ( arguments == 3 ) {

		if ( !index ( position ) )
			return -1;

	}

	int32_t context = pop_context ( );

	if ( context < 0 )
		return -1;

	int32_t made = make ( which );

	nodes [ static_cast < size_t > ( made ) ].value = position;
	add ( made, context );
	add ( made, labels );
	add ( made, type );

	return made;

}

int32_t demangle::swift::parser::extension ( ) {

	pop_kind ( kind::generic_signature );

	int32_t module = pop_module ( );
	int32_t type = pop_type_child ( );

	if ( module < 0 || type < 0 )
		return -1;

	int32_t made = make ( kind::extension );

	add ( made, module );
	add ( made, type );

	return made;

}

int32_t demangle::swift::parser::prefixed ( const char* label, int32_t child ) {

	if ( child < 0 )
		return -1;

	int32_t count = 0;

	while ( label [ count ] )
		count++;

	int32_t made = make_text ( kind::prefix, label, count );

	add ( made, child );

	return made;

}

int32_t demangle::swift::parser::metadata ( ) {

	switch ( next ( ) ) {

		case 'a': return prefixed ( "type metadata accessor for ", pop_kind ( kind::type ) );
		case 'n': return prefixed ( "nominal type descriptor for ", pop_kind ( kind::type ) );
		case 'm': return prefixed ( "metaclass for ", pop_kind ( kind::type ) );
		case 'f': return prefixed ( "full type metadata for ", pop_kind ( kind::type ) );
		case 'o': return prefixed ( "class metadata base offset for ", pop_kind ( kind::type ) );
		case 'L': return prefixed ( "lazy cache variable for type metadata for ", pop_kind ( kind::type ) );
		case 'u': return prefixed ( "method lookup function for ", pop_kind ( kind::type ) );
		case 'U': return prefixed ( "ObjC metadata update function for ", pop_kind ( kind::type ) );
		case 'l': return prefixed ( "type metadata singleton initialization cache for ", pop_kind ( kind::type ) );
		case 'p': return prefixed ( "protocol descriptor for ", pop_protocol ( ) );
		case 'c': return prefixed ( "protocol conformance descriptor for ", pop_conformance ( ) );
		case 'V': return prefixed ( "property descriptor for ", pop_entity ( ) );
		case 'v': return prefixed ( "field offset for ", pop_entity ( ) );
		default: return -1;

	}

}

int32_t demangle::swift::parser::witness ( ) {

	switch ( next ( ) ) {

		case 'P': return prefixed ( "protocol witness table for ", pop_conformance ( ) );
		case 'a': return prefixed ( "protocol witness table accessor for ", pop_conformance ( ) );
		case 'l': return prefixed ( "lazy protocol witness table accessor for ", pop_conformance ( ) );
		case 'L': return prefixed ( "lazy protocol witness table cache variable for ", pop_conformance ( ) );
		case 'V': return prefixed ( "value witness table for ", pop_kind ( kind::type ) );
		case 'v': {

			char direct = next ( );

			if ( direct != 'd' && direct != 'i' )
				return -1;

			return prefixed ( direct == 'd' ? "direct field offset for " : "indirect field offset for ", pop_entity ( ) );

		}
		default: return -1;

	}

}

int32_t demangle::swift::parser::thunk ( ) {

	switch ( next ( ) ) {

		case 'o': return make_text ( kind::prefix, "@objc ", 6 );
		case 'O': return make_text ( kind::prefix, "@nonobjc ", 9 );
		case 'D': return make_text ( kind::prefix, "dynamic ", 8 );
		case 'A': return make_text ( kind::prefix, "partial apply forwarder for ", 28 );
		case 'a': return make_text ( kind::prefix, "partial apply ObjC forwarder for ", 33 );
		case 'm': return make_text ( kind::prefix, "merged ", 7 );
		case 'j': return prefixed ( "dispatch thunk of ", pop_entity ( ) );
		case 'q': return prefixed ( "method descriptor for ", pop_entity ( ) );
		case 'c': return prefixed ( "curry thunk of ", pop_entity ( ) );
		case 'W': {

			int32_t target = pop_entity ( );
			int32_t conformance = pop_conformance ( );

			if ( target < 0 || conformance < 0 )
				return -1;

			int32_t made = make ( kind::witness );

			add ( made, conformance );
			add ( made, target );

			return made;

		}
		default: return -1;

	}

}

int32_t demangle::swift::parser::special ( ) {

	char c = next ( );

	if ( c == 'p' ) {

		int32_t made = make ( kind::metatype );

		nodes [ static_cast < size_t > ( made ) ].value = 1;
		add ( made, pop_kind ( kind::type ) );

		return nodes [ static_cast < size_t > ( made ) ].kids.empty ( ) ? -1 : make_type ( made );

	}

	if ( c == 'E' || c == 'B' || c == 'C' ) {

		int32_t type = pop_function_type ( kind::function_type );

		if ( type < 0 || c == 'E' )
			return type;

		return make_type ( prefixed ( c == 'B' ? "@convention(block) " : "@convention(c) ", type ) );

	}

	if ( c == 'o' || c == 'w' ) {

		int32_t made = make ( c == 'o' ? kind::unowned : kind::weak );

		add ( made, pop_kind ( kind::type ) );

		return nodes [ static_cast < size_t > ( made ) ].kids.empty ( ) ? -1 : make_type ( made );

	}

	if ( c == 'l' ) {

		int32_t list = protocol_list ( );

		if ( list < 0 )
			return -1;

		nodes [ static_cast < size_t > ( kid ( list, 0 ) ) ].value = 1;

		return list;

	}

	return -1;

}

int32_t demangle::swift::parser::builtin_type ( ) {

	const char* name = nullptr;
	char c = next ( );

	switch ( c ) {

		case 'b': name = "Builtin.BridgeObject"; break;
		case 'B': name = "Builtin.UnsafeValueBuffer"; break;
		case 'I': name = "Builtin.IntLiteral"; break;
		case 'o': name = "Builtin.NativeObject"; break;
		case 'O': name = "Builtin.UnknownObject"; break;
		case 'p': name = "Builtin.RawPointer"; break;
		case 't': name = "Builtin.SILToken"; break;
		case 'w': name = "Builtin.Word"; break;
		case 'e': name = "Builtin.Executor"; break;
		case 'j': name = "Builtin.Job"; break;
		case 'c': name = "Builtin.RawUnsafeContinuation"; break;
		case 'D': name = "Builtin.DefaultActorStorage"; break;
		case 'f':
		case 'i': {

			int64_t bits = natural ( );

			if ( bits <= 0 || !eat ( '_' ) )
				return -1;

			char value [ 48 ];
			const char* head = c == 'f' ? "Builtin.FPIEEE" : "Builtin.Int";
			int32_t n = 0;

			while ( head [ n ] ) {

				value [ n ] = head [ n ];
				n++;

			}

			char digits [ 24 ];
			int32_t d = 0;

			do {

				digits [ d++ ] = static_cast < char > ( '0' + bits % 10 );
				bits /= 10;

			} while ( bits );

			while ( d )
				value [ n++ ] = digits [ --d ];

			return make_type ( make_text ( kind::builtin, value, n ) );

		}
		default: return -1;

	}

	int32_t count = 0;

	while ( name [ count ] )
		count++;

	return make_type ( make_text ( kind::builtin, name, count ) );

}

int32_t demangle::swift::parser::generic_param ( uint64_t depth, uint64_t position ) {

	int32_t made = make ( kind::generic_param );

	if ( made >= 0 ) {

		nodes [ static_cast < size_t > ( made ) ].value = depth;
		nodes [ static_cast < size_t > ( made ) ].extra = position;

	}

	return made;

}

int32_t demangle::swift::parser::generic_param_index ( ) {

	uint64_t depth = 0;
	uint64_t position = 0;

	if ( eat ( 'd' ) ) {

		if ( !index ( depth ) || !index ( position ) )
			return -1;

		return generic_param ( depth + 1, position );

	}

	if ( eat ( 'z' ) )
		return generic_param ( 0, 0 );

	if ( !index ( position ) )
		return -1;

	return generic_param ( 0, position + 1 );

}

int32_t demangle::swift::parser::generic_signature ( bool counted ) {

	int32_t made = make ( kind::generic_signature );

	if ( counted ) {

		while ( !eat ( 'l' ) ) {

			uint64_t count = 0;

			if ( !eat ( 'z' ) ) {

				if ( !index ( count ) )
					return -1;

				count++;

			}

			int32_t entry = make ( kind::param_count );

			nodes [ static_cast < size_t > ( entry ) ].value = count;
			add ( made, entry );

		}

	} else {

		int32_t entry = make ( kind::param_count );

		nodes [ static_cast < size_t > ( entry ) ].value = 1;
		add ( made, entry );

	}

	base::list < int32_t > requirements;
	int32_t item = -1;

	while ( ( item = pop_kind ( kind::requirement ) ) >= 0 )
		requirements.push ( item );

	for ( int32_t i = requirements.count ( ) - 1; i >= 0; i-- )
		add ( made, requirements [ static_cast < size_t > ( i ) ] );

	return made;

}

int32_t demangle::swift::parser::requirement ( ) {

	char c = next ( );
	char constraint = 'p';

	if ( c == 'b' )
		constraint = 'b';
	else if ( c == 's' )
		constraint = 's';
	else if ( c == 'l' )
		return -1;
	else
		at--;

	int32_t subject = make_type ( generic_param_index ( ) );
	int32_t other = constraint == 'p' ? pop_protocol ( ) : pop_kind ( kind::type );

	if ( subject < 0 || other < 0 )
		return -1;

	int32_t made = make ( kind::requirement );

	nodes [ static_cast < size_t > ( made ) ].value = static_cast < uint64_t > ( constraint );
	add ( made, subject );
	add ( made, other );

	return made;

}

int32_t demangle::swift::parser::protocol_list ( ) {

	int32_t list = make ( kind::protocol_list );

	if ( pop_kind ( kind::empty_list ) < 0 ) {

		base::list < int32_t > protocols;
		bool first = false;

		do {

			first = pop_kind ( kind::first_marker ) >= 0;

			int32_t protocol = pop_protocol ( );

			if ( protocol < 0 )
				return -1;

			protocols.push ( protocol );

		} while ( !first );

		for ( int32_t i = protocols.count ( ) - 1; i >= 0; i-- )
			add ( list, protocols [ static_cast < size_t > ( i ) ] );

	}

	return make_type ( list );

}

int32_t demangle::swift::parser::annotation ( ) {

	switch ( next ( ) ) {

		case 'a': return make ( kind::async );
		case 'b': return make ( kind::sendable );
		default: return -1;

	}

}

int32_t demangle::swift::parser::step ( ) {

	char c = next ( );

	switch ( c ) {

		case 'A': return multi_substitution ( );
		case 'B': return builtin_type ( );
		case 'C': return any_generic ( kind::klass );
		case 'D': {

			int32_t type = pop_kind ( kind::type );

			return type < 0 ? -1 : prefixed ( "", type );

		}
		case 'E': return extension ( );
		case 'F': return plain_function ( );
		case 'G': return bound_generic ( );
		case 'K': return make ( kind::throws );
		case 'L': return local_name ( );
		case 'M': return metadata ( );
		case 'N': return prefixed ( "type metadata for ", pop_kind ( kind::type ) );
		case 'O': return any_generic ( kind::enumeration );
		case 'P': return any_generic ( kind::protocol );
		case 'R': return requirement ( );
		case 'S': return standard ( );
		case 'T': return thunk ( );
		case 'V': return any_generic ( kind::structure );
		case 'W': return witness ( );
		case 'X': return special ( );
		case 'Y': return annotation ( );
		case 'Z': {

			int32_t inner = pop_entity ( );

			if ( inner < 0 )
				return -1;

			int32_t made = make ( kind::statics );

			add ( made, inner );

			return made;

		}
		case 'a': return any_generic ( kind::type_alias );
		case 'c': return pop_function_type ( kind::function_type );
		case 'd': return make ( kind::variadic );
		case 'f': return function_entity ( );
		case 'h':
		case 'n':
		case 'z': {

			int32_t inner = pop_type_child ( );

			if ( inner < 0 )
				return -1;

			int32_t made = make ( c == 'h' ? kind::shared : ( c == 'n' ? kind::owned : kind::inout ) );

			add ( made, inner );

			return make_type ( made );

		}
		case 'i': return subscript ( );
		case 'l': return generic_signature ( false );
		case 'm': {

			int32_t inner = pop_kind ( kind::type );

			if ( inner < 0 )
				return -1;

			int32_t made = make ( kind::metatype );

			add ( made, inner );

			return make_type ( made );

		}
		case 'o': return operator_identifier ( );
		case 'p': return protocol_list ( );
		case 'q': return make_type ( generic_param_index ( ) );
		case 'r': return generic_signature ( true );
		case 's': return make_text ( kind::module, "Swift", 5 );
		case 't': return tuple ( );
		case 'v': return accessor ( entity ( kind::variable ) );
		case 'x': return make_type ( generic_param ( 0, 0 ) );
		case 'y': return make ( kind::empty_list );
		case '_': return make ( kind::first_marker );
		default: break;

	}

	if ( c >= '0' && c <= '9' ) {

		at--;

		return identifier ( );

	}

	return -1;

}

bool demangle::swift::parser::run ( ) {

	if ( length >= 2 && text [ 0 ] == '$' && ( text [ 1 ] == 's' || text [ 1 ] == 'S' ) )
		at = 2;
	else if ( length >= 3 && text [ 0 ] == '_' && text [ 1 ] == '$' && ( text [ 2 ] == 's' || text [ 2 ] == 'S' ) )
		at = 3;
	else if ( length >= 3 && text [ 0 ] == '_' && text [ 1 ] == 'T' && text [ 2 ] == '0' )
		at = 3;
	else
		return false;

	while ( at < length && text [ at ] != '.' ) {

		int32_t made = step ( );

		if ( made < 0 || failed )
			return false;

		push ( made );

	}

	if ( stack.empty ( ) )
		return false;

	for ( int32_t item : stack ) {

		switch ( type_of ( item ) ) {

			case kind::identifier:
			case kind::module:
			case kind::empty_list:
			case kind::first_marker:
			case kind::variadic:
			case kind::throws:
			case kind::async:
			case kind::sendable:
			case kind::generic_signature:
			case kind::requirement:
			case kind::label_list:
				return false;

			default:
				break;

		}

	}

	root = make ( kind::global );

	for ( int32_t item : stack )
		add ( root, item );

	return root >= 0 && !failed;

}