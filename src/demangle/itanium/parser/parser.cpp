#include "demangle/itanium/parser/parser.h"

const demangle::itanium::operator_info demangle::itanium::operators [ ] = {
	{ "aN", OP_BINARY, false, precedence::assign, "operator&=" },
	{ "aS", OP_BINARY, false, precedence::assign, "operator=" },
	{ "aa", OP_BINARY, false, precedence::logical_and, "operator&&" },
	{ "ad", OP_PREFIX, false, precedence::unary, "operator&" },
	{ "an", OP_BINARY, false, precedence::bit_and, "operator&" },
	{ "at", OP_OF_ID, true, precedence::unary, "alignof " },
	{ "aw", OP_NAME_ONLY, false, precedence::primary, "operator co_await" },
	{ "az", OP_OF_ID, false, precedence::unary, "alignof " },
	{ "cc", OP_NAMED_CAST, false, precedence::postfix, "const_cast" },
	{ "cl", OP_CALL, false, precedence::postfix, "operator()" },
	{ "cm", OP_BINARY, false, precedence::comma, "operator," },
	{ "co", OP_PREFIX, false, precedence::unary, "operator~" },
	{ "cp", OP_CALL, true, precedence::postfix, "operator()" },
	{ "cv", OP_CAST, false, precedence::cast, "operator" },
	{ "dV", OP_BINARY, false, precedence::assign, "operator/=" },
	{ "da", OP_DELETE, true, precedence::unary, "operator delete[]" },
	{ "dc", OP_NAMED_CAST, false, precedence::postfix, "dynamic_cast" },
	{ "de", OP_PREFIX, false, precedence::unary, "operator*" },
	{ "dl", OP_DELETE, false, precedence::unary, "operator delete" },
	{ "ds", OP_MEMBER, false, precedence::pointer_member, "operator.*" },
	{ "dt", OP_MEMBER, false, precedence::postfix, "operator." },
	{ "dv", OP_BINARY, false, precedence::multiplicative, "operator/" },
	{ "eO", OP_BINARY, false, precedence::assign, "operator^=" },
	{ "eo", OP_BINARY, false, precedence::bit_xor, "operator^" },
	{ "eq", OP_BINARY, false, precedence::equality, "operator==" },
	{ "ge", OP_BINARY, false, precedence::relational, "operator>=" },
	{ "gt", OP_BINARY, false, precedence::relational, "operator>" },
	{ "ix", OP_ARRAY, false, precedence::postfix, "operator[]" },
	{ "lS", OP_BINARY, false, precedence::assign, "operator<<=" },
	{ "le", OP_BINARY, false, precedence::relational, "operator<=" },
	{ "ls", OP_BINARY, false, precedence::shift, "operator<<" },
	{ "lt", OP_BINARY, false, precedence::relational, "operator<" },
	{ "mI", OP_BINARY, false, precedence::assign, "operator-=" },
	{ "mL", OP_BINARY, false, precedence::assign, "operator*=" },
	{ "mi", OP_BINARY, false, precedence::additive, "operator-" },
	{ "ml", OP_BINARY, false, precedence::multiplicative, "operator*" },
	{ "mm", OP_POSTFIX, false, precedence::postfix, "operator--" },
	{ "na", OP_NEW, true, precedence::unary, "operator new[]" },
	{ "ne", OP_BINARY, false, precedence::equality, "operator!=" },
	{ "ng", OP_PREFIX, false, precedence::unary, "operator-" },
	{ "nt", OP_PREFIX, false, precedence::unary, "operator!" },
	{ "nw", OP_NEW, false, precedence::unary, "operator new" },
	{ "oR", OP_BINARY, false, precedence::assign, "operator|=" },
	{ "oo", OP_BINARY, false, precedence::logical_or, "operator||" },
	{ "or", OP_BINARY, false, precedence::bit_or, "operator|" },
	{ "pL", OP_BINARY, false, precedence::assign, "operator+=" },
	{ "pl", OP_BINARY, false, precedence::additive, "operator+" },
	{ "pm", OP_MEMBER, true, precedence::pointer_member, "operator->*" },
	{ "pp", OP_POSTFIX, false, precedence::postfix, "operator++" },
	{ "ps", OP_PREFIX, false, precedence::unary, "operator+" },
	{ "pt", OP_MEMBER, true, precedence::postfix, "operator->" },
	{ "qu", OP_CONDITIONAL, false, precedence::conditional, "operator?" },
	{ "rM", OP_BINARY, false, precedence::assign, "operator%=" },
	{ "rS", OP_BINARY, false, precedence::assign, "operator>>=" },
	{ "rc", OP_NAMED_CAST, false, precedence::postfix, "reinterpret_cast" },
	{ "rm", OP_BINARY, false, precedence::multiplicative, "operator%" },
	{ "rs", OP_BINARY, false, precedence::shift, "operator>>" },
	{ "sc", OP_NAMED_CAST, false, precedence::postfix, "static_cast" },
	{ "ss", OP_BINARY, false, precedence::spaceship, "operator<=>" },
	{ "st", OP_OF_ID, true, precedence::unary, "sizeof " },
	{ "sz", OP_OF_ID, false, precedence::unary, "sizeof " },
	{ "te", OP_OF_ID, false, precedence::postfix, "typeid " },
	{ "ti", OP_OF_ID, true, precedence::postfix, "typeid " },
};

const int32_t demangle::itanium::operator_count = sizeof ( operators ) / sizeof ( operators [ 0 ] );

const char* demangle::itanium::symbol_of ( const demangle::itanium::operator_info* op ) {

	const char* name = op->name;

	if ( op->type < demangle::itanium::OP_NAMED_CAST ) {

		name += 8;

		if ( *name == ' ' )
			name++;

	}

	return name;

}

bool demangle::itanium::is_digit ( char c ) {

	return c >= '0' && c <= '9';

}

demangle::itanium::parser::parser ( tree& target, const char* text, int32_t length ) : out ( target ), first ( text ), last ( text + length ) {

}

char demangle::itanium::parser::look ( int32_t ahead ) const {

	return ahead < last - first ? first [ ahead ] : 0;

}

bool demangle::itanium::parser::consume ( char value ) {

	if ( first < last && *first == value ) {

		first++;

		return true;

	}

	return false;

}

bool demangle::itanium::parser::consume ( const char* text ) {

	int32_t length = length_of ( text );

	if ( left ( ) < length )
		return false;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( first [ i ] != text [ i ] )
			return false;

	}

	first += length;

	return true;

}

int32_t demangle::itanium::parser::left ( ) const {

	return static_cast < int32_t > ( last - first );

}

bool demangle::itanium::parser::digit ( ) const {

	return is_digit ( look ( ) );

}

int32_t demangle::itanium::parser::make ( kind type ) {

	if ( out.nodes.count ( ) >= node_limit )
		exhausted = true;

	node& item = out.nodes.emplace ( );

	item.type = type;

	return out.nodes.count ( ) - 1;

}

int32_t demangle::itanium::parser::make_name ( const char* text ) {

	int32_t id = make ( kind::name_type );

	at ( id ).text = { text, length_of ( text ) };

	return id;

}

int32_t demangle::itanium::parser::make_name ( slice text ) {

	int32_t id = make ( kind::name_type );

	at ( id ).text = text;

	return id;

}

int32_t demangle::itanium::parser::make_pair ( kind type, int32_t a, int32_t b ) {

	int32_t id = make ( type );

	at ( id ).a = a;
	at ( id ).b = b;

	return id;

}

int32_t demangle::itanium::parser::pop_array ( int32_t begin, int32_t& count ) {

	int32_t start = out.arrays.count ( );

	count = names.count ( ) - begin;

	for ( int32_t i = begin; i < names.count ( ); i++ )
		out.arrays.push ( names [ static_cast < size_t > ( i ) ] );

	names.resize ( static_cast < size_t > ( begin ) );

	return start;

}

demangle::itanium::node& demangle::itanium::parser::at ( int32_t id ) {

	return out.nodes [ static_cast < size_t > ( id ) ];

}

demangle::slice demangle::itanium::parser::parse_number ( bool negative ) {

	const char* start = first;

	if ( negative )
		consume ( 'n' );

	if ( !digit ( ) ) {

		first = start;

		return { };

	}

	while ( digit ( ) )
		first++;

	return { start, static_cast < int32_t > ( first - start ) };

}

bool demangle::itanium::parser::parse_positive ( int32_t& out_value ) {

	out_value = 0;

	if ( !digit ( ) )
		return true;

	while ( digit ( ) ) {

		if ( out_value > 100000000 )
			return true;

		out_value = out_value * 10 + ( *first++ - '0' );

	}

	return false;

}

bool demangle::itanium::parser::parse_seq_id ( int32_t& out_value ) {

	char c = look ( );

	if ( !is_digit ( c ) && !( c >= 'A' && c <= 'Z' ) )
		return true;

	int32_t id = 0;

	while ( true ) {

		c = look ( );

		if ( is_digit ( c ) )
			id = id * 36 + ( c - '0' );
		else if ( c >= 'A' && c <= 'Z' )
			id = id * 36 + ( c - 'A' ) + 10;
		else {

			out_value = id;

			return false;

		}

		if ( id > 10000000 )
			return true;

		first++;

	}

}

demangle::slice demangle::itanium::parser::parse_bare_source_name ( ) {

	int32_t length = 0;

	if ( parse_positive ( length ) || left ( ) < length )
		return { };

	slice result = { first, length };

	first += length;

	return result;

}

void demangle::itanium::parser::skip_discriminator ( ) {

	if ( first == last )
		return;

	if ( *first == '_' ) {

		const char* t = first + 1;

		if ( t != last ) {

			if ( is_digit ( *t ) )
				first = t + 1;
			else if ( *t == '_' ) {

				t++;

				while ( t != last && is_digit ( *t ) )
					t++;

				if ( t != last && *t == '_' )
					first = t + 1;

			}

		}

	} else if ( is_digit ( *first ) ) {

		const char* t = first + 1;

		while ( t != last && is_digit ( *t ) )
			t++;

		if ( t == last )
			first = last;

	}

}

bool demangle::itanium::parser::parse_call_offset ( ) {

	if ( consume ( 'h' ) )
		return !parse_number ( true ).length || !consume ( '_' );

	if ( consume ( 'v' ) )
		return !parse_number ( true ).length || !consume ( '_' ) || !parse_number ( true ).length || !consume ( '_' );

	return true;

}

const demangle::itanium::operator_info* demangle::itanium::parser::parse_operator_encoding ( ) {

	if ( left ( ) < 2 )
		return nullptr;

	for ( int32_t i = 0; i < operator_count; i++ ) {

		if ( operators [ i ].code [ 0 ] == first [ 0 ] && operators [ i ].code [ 1 ] == first [ 1 ] ) {

			first += 2;

			return &operators [ i ];

		}

	}

	return nullptr;

}

uint8_t demangle::itanium::parser::parse_cv ( ) {

	uint8_t quals = QUAL_NONE;

	if ( consume ( 'r' ) )
		quals |= QUAL_RESTRICT;

	if ( consume ( 'V' ) )
		quals |= QUAL_VOLATILE;

	if ( consume ( 'K' ) )
		quals |= QUAL_CONST;

	return quals;

}

int32_t demangle::itanium::parser::list_size ( int32_t entry ) const {

	if ( entry == -2 )
		return outer.count ( );

	if ( entry >= 0 && entry < scoped.count ( ) )
		return scoped [ static_cast < size_t > ( entry ) ].count ( );

	return 0;

}

int32_t demangle::itanium::parser::list_item ( int32_t entry, int32_t index ) const {

	if ( entry == -2 )
		return outer [ static_cast < size_t > ( index ) ];

	return scoped [ static_cast < size_t > ( entry ) ] [ static_cast < size_t > ( index ) ];

}

void demangle::itanium::parser::list_push ( int32_t entry, int32_t value ) {

	if ( entry == -2 )
		outer.push ( value );
	else if ( entry >= 0 && entry < scoped.count ( ) )
		scoped [ static_cast < size_t > ( entry ) ].push ( value );

}

int32_t demangle::itanium::parser::new_scoped ( ) {

	scoped.emplace ( );

	return scoped.count ( ) - 1;

}

void demangle::itanium::parser::save_params ( saved_params& into ) {

	into.params = base::move ( params );
	into.outer = base::move ( outer );
	params.clear ( );
	outer.clear ( );

}

void demangle::itanium::parser::restore_params ( saved_params& from ) {

	params = base::move ( from.params );
	outer = base::move ( from.outer );

}

bool demangle::itanium::parser::resolve_forward ( name_state& state ) {

	for ( int32_t i = state.forward_begin; i < forwards.count ( ); i++ ) {

		int32_t ref = forwards [ static_cast < size_t > ( i ) ];
		int32_t index = at ( ref ).number;

		if ( params.empty ( ) || params [ 0 ] == -1 || index >= list_size ( params [ 0 ] ) )
			return true;

		at ( ref ).a = list_item ( params [ 0 ], index );

	}

	if ( forwards.count ( ) > state.forward_begin )
		forwards.resize ( static_cast < size_t > ( state.forward_begin ) );

	return false;

}

int32_t demangle::itanium::parser::parse ( ) {

	if ( consume ( "_Z" ) || consume ( "__Z" ) ) {

		int32_t encoding = parse_encoding ( );

		if ( encoding < 0 )
			return -1;

		if ( look ( ) == '.' ) {

			int32_t id = make ( kind::dot_suffix );

			at ( id ).a = encoding;
			at ( id ).text = { first, left ( ) };
			first = last;
			encoding = id;

		}

		if ( left ( ) || exhausted )
			return -1;

		return encoding;

	}

	if ( consume ( "___Z" ) || consume ( "____Z" ) ) {

		int32_t encoding = parse_encoding ( );

		if ( encoding < 0 || !consume ( "_block_invoke" ) )
			return -1;

		bool required = consume ( '_' );

		if ( !parse_number ( ).length && required )
			return -1;

		if ( look ( ) == '.' )
			first = last;

		if ( left ( ) || exhausted )
			return -1;

		int32_t id = make ( kind::special_name );

		at ( id ).text = { "invocation function for block in ", 33 };
		at ( id ).a = encoding;

		return id;

	}

	return -1;

}

int32_t demangle::itanium::parser::parse_encoding ( ) {

	if ( depth >= depth_limit || exhausted )
		return -1;

	depth++;

	saved_params saved;

	save_params ( saved );

	int32_t result = parse_encoding_body ( );

	restore_params ( saved );
	depth--;

	return result;

}

bool demangle::itanium::parser::end_of_encoding ( ) const {

	return !left ( ) || look ( ) == 'E' || look ( ) == '.' || look ( ) == '_';

}

int32_t demangle::itanium::parser::parse_encoding_body ( ) {

	if ( look ( ) == 'G' || look ( ) == 'T' )
		return parse_special_name ( );

	name_state state;

	state.forward_begin = forwards.count ( );

	int32_t name = parse_name ( &state );

	if ( name < 0 )
		return -1;

	if ( resolve_forward ( state ) )
		return -1;

	if ( end_of_encoding ( ) )
		return name;

	int32_t attrs = -1;

	if ( consume ( "Ua9enable_ifI" ) ) {

		int32_t begin = names.count ( );

		while ( !consume ( 'E' ) ) {

			int32_t arg = parse_template_arg ( );

			if ( arg < 0 )
				return -1;

			names.push ( arg );

		}

		int32_t count = 0;
		int32_t list = pop_array ( begin, count );

		attrs = make ( kind::enable_if );
		at ( attrs ).list = list;
		at ( attrs ).count = count;

	}

	int32_t result_type = -1;

	if ( !state.conversion && state.ends_with_args ) {

		result_type = parse_type ( );

		if ( result_type < 0 )
			return -1;

	}

	int32_t list = 0;
	int32_t count = 0;

	if ( !consume ( 'v' ) ) {

		int32_t begin = names.count ( );

		do {

			int32_t type = parse_type ( );

			if ( type < 0 )
				return -1;

			if ( state.explicit_object && begin == names.count ( ) ) {

				int32_t wrapped = make ( kind::explicit_object );

				at ( wrapped ).a = type;
				type = wrapped;

			}

			names.push ( type );

		} while ( !end_of_encoding ( ) && look ( ) != 'Q' );

		list = pop_array ( begin, count );

	}

	int32_t clause = -1;

	if ( consume ( 'Q' ) ) {

		clause = parse_constraint ( );

		if ( clause < 0 )
			return -1;

	}

	int32_t id = make ( kind::function_encoding );
	node& item = at ( id );

	item.a = result_type;
	item.b = name;
	item.c = attrs;
	item.d = clause;
	item.list = list;
	item.count = count;
	item.quals = state.quals;
	item.extra = state.reference;
	item.rhs = cache::yes;
	item.function = cache::yes;

	return id;

}

int32_t demangle::itanium::parser::make_special ( const char* text, int32_t child ) {

	if ( child < 0 )
		return -1;

	int32_t id = make ( kind::special_name );

	at ( id ).text = { text, length_of ( text ) };
	at ( id ).a = child;

	return id;

}

int32_t demangle::itanium::parser::parse_special_name ( ) {

	if ( look ( ) == 'T' ) {

		switch ( look ( 1 ) ) {

			case 'A':
				first += 2;
				return make_special ( "template parameter object for ", parse_template_arg ( ) );

			case 'V':
				first += 2;
				return make_special ( "vtable for ", parse_type ( ) );

			case 'T':
				first += 2;
				return make_special ( "VTT for ", parse_type ( ) );

			case 'I':
				first += 2;
				return make_special ( "typeinfo for ", parse_type ( ) );

			case 'S':
				first += 2;
				return make_special ( "typeinfo name for ", parse_type ( ) );

			case 'c':
				first += 2;

				if ( parse_call_offset ( ) || parse_call_offset ( ) )
					return -1;

				return make_special ( "covariant return thunk to ", parse_encoding ( ) );

			case 'C': {

				first += 2;

				int32_t first_type = parse_type ( );

				if ( first_type < 0 )
					return -1;

				if ( !parse_number ( true ).length || !consume ( '_' ) )
					return -1;

				int32_t second_type = parse_type ( );

				if ( second_type < 0 )
					return -1;

				return make_pair ( kind::ctor_vtable, second_type, first_type );

			}

			case 'W':
				first += 2;
				return make_special ( "thread-local wrapper routine for ", parse_name ( nullptr ) );

			case 'H':
				first += 2;
				return make_special ( "thread-local initialization routine for ", parse_name ( nullptr ) );

			default: {

				first++;

				bool is_virtual = look ( ) == 'v';

				if ( parse_call_offset ( ) )
					return -1;

				int32_t encoding = parse_encoding ( );

				return make_special ( is_virtual ? "virtual thunk to " : "non-virtual thunk to ", encoding );

			}

		}

	}

	if ( look ( ) == 'G' ) {

		switch ( look ( 1 ) ) {

			case 'V':
				first += 2;
				return make_special ( "guard variable for ", parse_name ( nullptr ) );

			case 'R': {

				first += 2;

				int32_t name = parse_name ( nullptr );

				if ( name < 0 )
					return -1;

				int32_t count = 0;
				bool parsed = !parse_seq_id ( count );

				if ( !consume ( '_' ) && parsed )
					return -1;

				return make_special ( "reference temporary for ", name );

			}

			case 'I': {

				first += 2;

				int32_t module = -1;

				if ( parse_module_name ( module ) || module < 0 )
					return -1;

				return make_special ( "initializer for module ", module );

			}

			default:
				return -1;

		}

	}

	return -1;

}

int32_t demangle::itanium::parser::parse_name ( name_state* state ) {

	if ( depth >= depth_limit || exhausted )
		return -1;

	depth++;

	int32_t result = parse_name_body ( state );

	depth--;

	return result;

}

int32_t demangle::itanium::parser::parse_name_body ( name_state* state ) {

	if ( look ( ) == 'N' )
		return parse_nested_name ( state );

	if ( look ( ) == 'Z' )
		return parse_local_name ( state );

	bool substitution = false;
	int32_t result = parse_unscoped_name ( state, &substitution );

	if ( result < 0 )
		return -1;

	if ( look ( ) == 'I' ) {

		if ( !substitution )
			subs.push ( result );

		int32_t args = parse_template_args ( state != nullptr );

		if ( args < 0 )
			return -1;

		if ( state )
			state->ends_with_args = true;

		return make_pair ( kind::name_with_args, result, args );

	}

	if ( substitution )
		return -1;

	return result;

}

int32_t demangle::itanium::parser::parse_local_name ( name_state* state ) {

	if ( !consume ( 'Z' ) )
		return -1;

	int32_t encoding = parse_encoding ( );

	if ( encoding < 0 || !consume ( 'E' ) )
		return -1;

	if ( consume ( 's' ) ) {

		skip_discriminator ( );

		int32_t literal = make_name ( "string literal" );

		return make_pair ( kind::local_name, encoding, literal );

	}

	saved_params saved;

	save_params ( saved );

	int32_t result = -1;

	if ( consume ( 'd' ) ) {

		parse_number ( true );

		if ( consume ( '_' ) ) {

			int32_t name = parse_name ( state );

			if ( name >= 0 )
				result = make_pair ( kind::local_name, encoding, name );

		}

	} else {

		int32_t entity = parse_name ( state );

		if ( entity >= 0 ) {

			skip_discriminator ( );
			result = make_pair ( kind::local_name, encoding, entity );

		}

	}

	restore_params ( saved );

	return result;

}

int32_t demangle::itanium::parser::parse_unscoped_name ( name_state* state, bool* substitution ) {

	int32_t scope = -1;

	if ( consume ( "St" ) )
		scope = make_name ( "std" );

	int32_t result = -1;
	int32_t module = -1;

	if ( look ( ) == 'S' ) {

		int32_t sub = parse_substitution ( );

		if ( sub < 0 )
			return -1;

		if ( at ( sub ).type == kind::module_name )
			module = sub;
		else if ( substitution && scope < 0 ) {

			result = sub;
			*substitution = true;

		} else
			return -1;

	}

	if ( result < 0 || scope >= 0 )
		result = parse_unqualified_name ( state, scope, module );

	return result;

}

int32_t demangle::itanium::parser::parse_unqualified_name ( name_state* state, int32_t scope, int32_t module ) {

	if ( parse_module_name ( module ) )
		return -1;

	bool friend_name = scope >= 0 && consume ( 'F' );

	consume ( 'L' );

	int32_t result = -1;

	if ( look ( ) >= '1' && look ( ) <= '9' )
		result = parse_source_name ( );
	else if ( look ( ) == 'U' )
		result = parse_unnamed_type_name ( state );
	else if ( consume ( "DC" ) ) {

		int32_t begin = names.count ( );

		do {

			int32_t binding = parse_source_name ( );

			if ( binding < 0 )
				return -1;

			names.push ( binding );

		} while ( !consume ( 'E' ) );

		int32_t count = 0;
		int32_t list = pop_array ( begin, count );

		result = make ( kind::structured_binding );
		at ( result ).list = list;
		at ( result ).count = count;

	} else if ( look ( ) == 'C' || look ( ) == 'D' ) {

		if ( scope < 0 || module >= 0 )
			return -1;

		result = parse_ctor_dtor_name ( scope, state );

	} else
		result = parse_operator_name ( state );

	if ( result >= 0 && module >= 0 )
		result = make_pair ( kind::module_entity, module, result );

	if ( result >= 0 )
		result = parse_abi_tags ( result );

	if ( result >= 0 && friend_name )
		result = make_pair ( kind::member_like_friend, scope, result );
	else if ( result >= 0 && scope >= 0 )
		result = make_pair ( kind::nested_name, scope, result );

	return result;

}

bool demangle::itanium::parser::parse_module_name ( int32_t& module ) {

	while ( consume ( 'W' ) ) {

		bool partition = consume ( 'P' );
		int32_t sub = parse_source_name ( );

		if ( sub < 0 )
			return true;

		int32_t id = make_pair ( kind::module_name, module, sub );

		at ( id ).flags = partition ? FLAG_A : 0;
		module = id;
		subs.push ( id );

	}

	return false;

}

int32_t demangle::itanium::parser::parse_abi_tags ( int32_t base ) {

	while ( consume ( 'B' ) ) {

		slice tag = parse_bare_source_name ( );

		if ( !tag.length )
			return -1;

		int32_t id = make ( kind::abi_tag );
		node& source = at ( base );
		cache rhs = source.rhs;
		cache array = source.array;
		cache function = source.function;
		node& item = at ( id );

		item.a = base;
		item.text = tag;
		item.rhs = rhs;
		item.array = array;
		item.function = function;
		base = id;

	}

	return base;

}

int32_t demangle::itanium::parser::parse_source_name ( ) {

	int32_t length = 0;

	if ( parse_positive ( length ) )
		return -1;

	if ( left ( ) < length || length == 0 )
		return -1;

	slice name = { first, length };

	first += length;

	if ( begins ( name, "_GLOBAL__N" ) )
		return make_name ( "(anonymous namespace)" );

	return make_name ( name );

}

int32_t demangle::itanium::parser::parse_unnamed_type_name ( name_state* state ) {

	if ( state )
		params.clear ( );

	if ( consume ( "Ut" ) ) {

		slice count = parse_number ( );

		if ( !consume ( '_' ) )
			return -1;

		int32_t id = make ( kind::unnamed_type );

		at ( id ).text = count;

		return id;

	}

	if ( consume ( "Ul" ) ) {

		int32_t saved_level = lambda_level;
		int32_t old_size = params.count ( );

		lambda_level = params.count ( );

		int32_t list = new_scoped ( );

		params.push ( list );

		int32_t result = parse_closure ( list );

		if ( params.count ( ) > old_size )
			params.resize ( static_cast < size_t > ( old_size ) );

		lambda_level = saved_level;

		return result;

	}

	if ( consume ( "Ub" ) ) {

		parse_number ( );

		if ( !consume ( '_' ) )
			return -1;

		return make_name ( "'block-literal'" );

	}

	return -1;

}

int32_t demangle::itanium::parser::parse_closure ( int32_t list ) {

	int32_t begin = names.count ( );

	while ( is_template_param_decl ( ) ) {

		int32_t decl = parse_template_param_decl ( list );

		if ( decl < 0 )
			return -1;

		names.push ( decl );

	}

	int32_t template_count = 0;
	int32_t template_list = pop_array ( begin, template_count );

	if ( !template_count && !params.empty ( ) )
		params.pop ( );

	int32_t first_clause = -1;

	if ( consume ( 'Q' ) ) {

		first_clause = parse_constraint ( );

		if ( first_clause < 0 )
			return -1;

	}

	if ( !consume ( 'v' ) ) {

		do {

			int32_t type = parse_type ( );

			if ( type < 0 )
				return -1;

			names.push ( type );

		} while ( look ( ) != 'E' && look ( ) != 'Q' );

	}

	int32_t param_count = 0;
	int32_t param_list = pop_array ( begin, param_count );
	int32_t second_clause = -1;

	if ( consume ( 'Q' ) ) {

		second_clause = parse_constraint ( );

		if ( second_clause < 0 )
			return -1;

	}

	if ( !consume ( 'E' ) )
		return -1;

	slice count = parse_number ( );

	if ( !consume ( '_' ) )
		return -1;

	int32_t id = make ( kind::closure_type );
	node& item = at ( id );

	item.list = template_list;
	item.count = template_count;
	item.a = first_clause;
	item.list2 = param_list;
	item.count2 = param_count;
	item.b = second_clause;
	item.text = count;

	return id;

}

int32_t demangle::itanium::parser::parse_ctor_dtor_name ( int32_t& scope, name_state* state ) {

	if ( at ( scope ).type == kind::special_substitution ) {

		uint8_t special = at ( scope ).extra;
		int32_t id = make ( kind::expanded_special );

		at ( id ).extra = special;
		scope = id;

	}

	if ( consume ( 'C' ) ) {

		bool inherited = consume ( 'I' );
		char c = look ( );

		if ( c < '1' || c > '5' )
			return -1;

		int32_t variant = c - '0';

		first++;

		if ( state )
			state->conversion = true;

		if ( inherited && parse_name ( state ) < 0 )
			return -1;

		int32_t id = make ( kind::ctor_dtor );

		at ( id ).a = scope;
		at ( id ).number = variant;

		return id;

	}

	char c = look ( 1 );

	if ( look ( ) == 'D' && ( c == '0' || c == '1' || c == '2' || c == '4' || c == '5' ) ) {

		int32_t variant = c - '0';

		first += 2;

		if ( state )
			state->conversion = true;

		int32_t id = make ( kind::ctor_dtor );

		at ( id ).a = scope;
		at ( id ).flags = FLAG_A;
		at ( id ).number = variant;

		return id;

	}

	return -1;

}

int32_t demangle::itanium::parser::parse_operator_name ( name_state* state ) {

	const operator_info* op = parse_operator_encoding ( );

	if ( op ) {

		if ( op->type == OP_CAST ) {

			bool saved_args = try_args;
			bool saved_permit = permit_forward;

			try_args = false;
			permit_forward = permit_forward || state != nullptr;

			int32_t type = parse_type ( );

			try_args = saved_args;
			permit_forward = saved_permit;

			if ( type < 0 )
				return -1;

			if ( state )
				state->conversion = true;

			int32_t id = make ( kind::conversion_operator );

			at ( id ).a = type;

			return id;

		}

		if ( op->type >= OP_NAMED_CAST )
			return -1;

		if ( op->type == OP_MEMBER && !op->flag )
			return -1;

		return make_name ( op->name );

	}

	if ( consume ( "li" ) ) {

		int32_t name = parse_source_name ( );

		if ( name < 0 )
			return -1;

		int32_t id = make ( kind::literal_operator );

		at ( id ).a = name;

		return id;

	}

	if ( consume ( 'v' ) ) {

		if ( digit ( ) ) {

			first++;

			int32_t name = parse_source_name ( );

			if ( name < 0 )
				return -1;

			int32_t id = make ( kind::conversion_operator );

			at ( id ).a = name;

			return id;

		}

		return -1;

	}

	return -1;

}

int32_t demangle::itanium::parser::parse_nested_name ( name_state* state ) {

	if ( !consume ( 'N' ) )
		return -1;

	if ( !consume ( 'H' ) ) {

		uint8_t quals = parse_cv ( );

		if ( state )
			state->quals = quals;

		if ( consume ( 'O' ) ) {

			if ( state )
				state->reference = REF_RVALUE;

		} else if ( consume ( 'R' ) ) {

			if ( state )
				state->reference = REF_LVALUE;

		} else if ( state )
			state->reference = REF_NONE;

	} else if ( state )
		state->explicit_object = true;

	int32_t so_far = -1;

	while ( !consume ( 'E' ) ) {

		if ( state )
			state->ends_with_args = false;

		if ( look ( ) == 'T' ) {

			if ( so_far >= 0 )
				return -1;

			so_far = parse_template_param ( );

		} else if ( look ( ) == 'I' ) {

			if ( so_far < 0 )
				return -1;

			int32_t args = parse_template_args ( state != nullptr );

			if ( args < 0 )
				return -1;

			if ( at ( so_far ).type == kind::name_with_args )
				return -1;

			if ( state )
				state->ends_with_args = true;

			so_far = make_pair ( kind::name_with_args, so_far, args );

		} else if ( look ( ) == 'D' && ( look ( 1 ) == 't' || look ( 1 ) == 'T' ) ) {

			if ( so_far >= 0 )
				return -1;

			so_far = parse_decltype ( );

		} else {

			int32_t module = -1;

			if ( look ( ) == 'S' ) {

				int32_t sub = -1;

				if ( look ( 1 ) == 't' ) {

					first += 2;
					sub = make_name ( "std" );

				} else
					sub = parse_substitution ( );

				if ( sub < 0 )
					return -1;

				if ( at ( sub ).type == kind::module_name )
					module = sub;
				else if ( so_far >= 0 )
					return -1;
				else {

					so_far = sub;

					continue;

				}

			}

			so_far = parse_unqualified_name ( state, so_far, module );

		}

		if ( so_far < 0 )
			return -1;

		subs.push ( so_far );
		consume ( 'M' );

	}

	if ( so_far < 0 || subs.empty ( ) )
		return -1;

	subs.pop ( );

	return so_far;

}

int32_t demangle::itanium::parser::parse_substitution ( ) {

	if ( !consume ( 'S' ) )
		return -1;

	char c = look ( );

	if ( c >= 'a' && c <= 'z' ) {

		uint8_t special = 0;

		switch ( c ) {

			case 'a':
				special = SPECIAL_ALLOCATOR;
				break;

			case 'b':
				special = SPECIAL_BASIC_STRING;
				break;

			case 'd':
				special = SPECIAL_IOSTREAM;
				break;

			case 'i':
				special = SPECIAL_ISTREAM;
				break;

			case 'o':
				special = SPECIAL_OSTREAM;
				break;

			case 's':
				special = SPECIAL_STRING;
				break;

			default:
				return -1;

		}

		first++;

		int32_t id = make ( kind::special_substitution );

		at ( id ).extra = special;

		int32_t tagged = parse_abi_tags ( id );

		if ( tagged < 0 )
			return -1;

		if ( tagged != id )
			subs.push ( tagged );

		return tagged;

	}

	if ( consume ( '_' ) ) {

		if ( subs.empty ( ) )
			return -1;

		return subs [ 0 ];

	}

	int32_t index = 0;

	if ( parse_seq_id ( index ) )
		return -1;

	index++;

	if ( !consume ( '_' ) || index >= subs.count ( ) )
		return -1;

	return subs [ static_cast < size_t > ( index ) ];

}

int32_t demangle::itanium::parser::parse_type ( ) {

	if ( depth >= depth_limit || exhausted )
		return -1;

	depth++;

	int32_t result = parse_type_body ( );

	depth--;

	return result;

}

int32_t demangle::itanium::parser::parse_builtin_d ( bool& done ) {

	done = true;

	switch ( look ( 1 ) ) {

		case 'd':
			first += 2;
			return make_name ( "decimal64" );

		case 'e':
			first += 2;
			return make_name ( "decimal128" );

		case 'f':
			first += 2;
			return make_name ( "decimal32" );

		case 'h':
			first += 2;
			return make_name ( "half" );

		case 'F': {

			first += 2;

			if ( consume ( "16b" ) )
				return make_name ( "std::bfloat16_t" );

			int32_t dimension = make_name ( parse_number ( ) );

			if ( !consume ( '_' ) )
				return -1;

			int32_t id = make ( kind::binary_fp );

			at ( id ).a = dimension;

			return id;

		}

		case 'A':
		case 'R': {

			bool accum = look ( 1 ) == 'A';
			char c = look ( 2 );

			first += 3;

			switch ( c ) {

				case 's':
					return make_name ( accum ? "short _Accum" : "short _Fract" );

				case 't':
					return make_name ( accum ? "unsigned short _Accum" : "unsigned short _Fract" );

				case 'i':
					return make_name ( accum ? "_Accum" : "_Fract" );

				case 'j':
					return make_name ( accum ? "unsigned _Accum" : "unsigned _Fract" );

				case 'l':
					return make_name ( accum ? "long _Accum" : "long _Fract" );

				case 'm':
					return make_name ( accum ? "unsigned long _Accum" : "unsigned long _Fract" );

				default:
					return -1;

			}

		}

		case 'S': {

			if ( look ( 2 ) != 'D' || ( look ( 3 ) != 'A' && look ( 3 ) != 'R' ) )
				return -1;

			bool accum = look ( 3 ) == 'A';
			char c = look ( 4 );

			first += 5;

			switch ( c ) {

				case 's':
					return make_name ( accum ? "_Sat short _Accum" : "_Sat short _Fract" );

				case 't':
					return make_name ( accum ? "_Sat unsigned short _Accum" : "_Sat unsigned short _Fract" );

				case 'i':
					return make_name ( accum ? "_Sat _Accum" : "_Sat _Fract" );

				case 'j':
					return make_name ( accum ? "_Sat unsigned _Accum" : "_Sat unsigned _Fract" );

				case 'l':
					return make_name ( accum ? "_Sat long _Accum" : "_Sat long _Fract" );

				case 'm':
					return make_name ( accum ? "_Sat unsigned long _Accum" : "_Sat unsigned long _Fract" );

				default:
					return -1;

			}

		}

		case 'i':
			first += 2;
			return make_name ( "char32_t" );

		case 's':
			first += 2;
			return make_name ( "char16_t" );

		case 'u':
			first += 2;
			return make_name ( "char8_t" );

		case 'a':
			first += 2;
			return make_name ( "auto" );

		case 'c':
			first += 2;
			return make_name ( "decltype(auto)" );

		case 'k':
		case 'K': {

			bool plain = look ( 1 ) == 'k';

			first += 2;

			int32_t constraint = parse_name ( nullptr );

			if ( constraint < 0 )
				return -1;

			int32_t id = make ( kind::postfix_qualified );

			at ( id ).a = constraint;
			at ( id ).text = plain ? slice { " auto", 5 } : slice { " decltype(auto)", 15 };

			return id;

		}

		case 'n':
			first += 2;
			return make_name ( "std::nullptr_t" );

		default:
			break;

	}

	done = false;

	switch ( look ( 1 ) ) {

		case 'B':
		case 'U': {

			bool is_signed = look ( 1 ) == 'B';

			first += 2;

			int32_t size = digit ( ) ? make_name ( parse_number ( ) ) : parse_expr ( );

			if ( size < 0 || !consume ( '_' ) )
				return -1;

			int32_t id = make ( kind::bit_int );

			at ( id ).a = size;
			at ( id ).flags = is_signed ? FLAG_A : 0;

			return id;

		}

		case 't':
		case 'T':
			return parse_decltype ( );

		case 'v':
			return parse_vector_type ( );

		case 'p': {

			first += 2;

			int32_t child = parse_type ( );

			if ( child < 0 )
				return -1;

			int32_t id = make ( kind::pack_expansion );

			at ( id ).a = child;

			return id;

		}

		case 'o':
		case 'O':
		case 'w':
		case 'x':
			return parse_function_type ( );

		default:
			return -1;

	}

}

int32_t demangle::itanium::parser::parse_type_body ( ) {

	int32_t result = -1;

	switch ( look ( ) ) {

		case 'r':
		case 'V':
		case 'K': {

			int32_t after = 0;

			if ( look ( after ) == 'r' )
				after++;

			if ( look ( after ) == 'V' )
				after++;

			if ( look ( after ) == 'K' )
				after++;

			char next = look ( after + 1 );

			if ( look ( after ) == 'F' || ( look ( after ) == 'D' && ( next == 'o' || next == 'O' || next == 'w' || next == 'x' ) ) ) {

				result = parse_function_type ( );

				break;

			}

			result = parse_qualified_type ( );

			break;

		}

		case 'U':
			result = parse_qualified_type ( );
			break;

		case 'v':
			first++;
			return make_name ( "void" );

		case 'w':
			first++;
			return make_name ( "wchar_t" );

		case 'b':
			first++;
			return make_name ( "bool" );

		case 'c':
			first++;
			return make_name ( "char" );

		case 'a':
			first++;
			return make_name ( "signed char" );

		case 'h':
			first++;
			return make_name ( "unsigned char" );

		case 's':
			first++;
			return make_name ( "short" );

		case 't':
			first++;
			return make_name ( "unsigned short" );

		case 'i':
			first++;
			return make_name ( "int" );

		case 'j':
			first++;
			return make_name ( "unsigned int" );

		case 'l':
			first++;
			return make_name ( "long" );

		case 'm':
			first++;
			return make_name ( "unsigned long" );

		case 'x':
			first++;
			return make_name ( "long long" );

		case 'y':
			first++;
			return make_name ( "unsigned long long" );

		case 'n':
			first++;
			return make_name ( "__int128" );

		case 'o':
			first++;
			return make_name ( "unsigned __int128" );

		case 'f':
			first++;
			return make_name ( "float" );

		case 'd':
			first++;
			return make_name ( "double" );

		case 'e':
			first++;
			return make_name ( "long double" );

		case 'g':
			first++;
			return make_name ( "__float128" );

		case 'z':
			first++;
			return make_name ( "..." );

		case 'u': {

			first++;

			slice name = parse_bare_source_name ( );

			if ( !name.length )
				return -1;

			if ( consume ( 'I' ) ) {

				int32_t base = parse_type ( );

				if ( base < 0 || !consume ( 'E' ) )
					return -1;

				result = make ( kind::transformed );
				at ( result ).text = name;
				at ( result ).a = base;

			} else
				result = make_name ( name );

			break;

		}

		case 'D': {

			bool done = false;

			result = parse_builtin_d ( done );

			if ( done || result < 0 )
				return result;

			break;

		}

		case 'F':
			result = parse_function_type ( );
			break;

		case 'A':
			result = parse_array_type ( );
			break;

		case 'M':
			result = parse_member_pointer_type ( );
			break;

		case 'T': {

			if ( look ( 1 ) == 's' || look ( 1 ) == 'u' || look ( 1 ) == 'e' ) {

				result = parse_class_enum_type ( );

				break;

			}

			result = parse_template_param ( );

			if ( result < 0 )
				return -1;

			if ( try_args && look ( ) == 'I' ) {

				subs.push ( result );

				int32_t args = parse_template_args ( false );

				if ( args < 0 )
					return -1;

				result = make_pair ( kind::name_with_args, result, args );

			}

			break;

		}

		case 'P':
		case 'R':
		case 'O': {

			char code = look ( );

			first++;

			int32_t pointee = parse_type ( );

			if ( pointee < 0 )
				return -1;

			cache rhs = at ( pointee ).rhs;

			result = make ( code == 'P' ? kind::pointer : kind::reference );
			at ( result ).a = pointee;
			at ( result ).rhs = rhs;
			at ( result ).extra = code == 'O' ? 1 : 0;

			break;

		}

		case 'C':
		case 'G': {

			bool complex = look ( ) == 'C';

			first++;

			int32_t child = parse_type ( );

			if ( child < 0 )
				return -1;

			result = make ( kind::postfix_qualified );
			at ( result ).a = child;
			at ( result ).text = complex ? slice { " complex", 8 } : slice { " imaginary", 10 };

			break;

		}

		case 'S': {

			if ( look ( 1 ) != 't' ) {

				bool substitution = false;

				result = parse_unscoped_name ( nullptr, &substitution );

				if ( result < 0 )
					return -1;

				if ( look ( ) == 'I' && ( !substitution || try_args ) ) {

					if ( !substitution )
						subs.push ( result );

					int32_t args = parse_template_args ( false );

					if ( args < 0 )
						return -1;

					result = make_pair ( kind::name_with_args, result, args );

				} else if ( substitution )
					return result;

				break;

			}

			result = parse_class_enum_type ( );

			break;

		}

		default:
			result = parse_class_enum_type ( );
			break;

	}

	if ( result >= 0 )
		subs.push ( result );

	return result;

}

int32_t demangle::itanium::parser::parse_qualified_type ( ) {

	if ( depth >= depth_limit || exhausted )
		return -1;

	depth++;

	int32_t result = parse_qualified_body ( );

	depth--;

	return result;

}

int32_t demangle::itanium::parser::parse_qualified_body ( ) {

	if ( consume ( 'U' ) ) {

		slice qual = parse_bare_source_name ( );

		if ( !qual.length )
			return -1;

		if ( begins ( qual, "objcproto" ) ) {

			const char* saved_first = first;
			const char* saved_last = last;

			first = qual.text + 9;
			last = qual.text + qual.length;

			slice proto = parse_bare_source_name ( );

			first = saved_first;
			last = saved_last;

			if ( !proto.length )
				return -1;

			int32_t child = parse_qualified_type ( );

			if ( child < 0 )
				return -1;

			int32_t id = make ( kind::objc_proto );

			at ( id ).a = child;
			at ( id ).text = proto;

			return id;

		}

		int32_t args = -1;

		if ( look ( ) == 'I' ) {

			args = parse_template_args ( false );

			if ( args < 0 )
				return -1;

		}

		int32_t child = parse_qualified_type ( );

		if ( child < 0 )
			return -1;

		int32_t id = make ( kind::vendor_qual );

		at ( id ).a = child;
		at ( id ).text = qual;
		at ( id ).b = args;

		return id;

	}

	uint8_t quals = parse_cv ( );
	int32_t type = parse_type ( );

	if ( type < 0 )
		return -1;

	if ( quals != QUAL_NONE ) {

		node& child = at ( type );
		cache rhs = child.rhs;
		cache array = child.array;
		cache function = child.function;
		int32_t id = make ( kind::qual_type );
		node& item = at ( id );

		item.a = type;
		item.quals = quals;
		item.rhs = rhs;
		item.array = array;
		item.function = function;
		type = id;

	}

	return type;

}

int32_t demangle::itanium::parser::parse_function_type ( ) {

	uint8_t quals = parse_cv ( );
	int32_t exception = -1;

	if ( consume ( "Do" ) )
		exception = make_name ( "noexcept" );
	else if ( consume ( "DO" ) ) {

		int32_t expr = parse_expr ( );

		if ( expr < 0 || !consume ( 'E' ) )
			return -1;

		exception = make ( kind::noexcept_spec );
		at ( exception ).a = expr;

	} else if ( consume ( "Dw" ) ) {

		int32_t begin = names.count ( );

		while ( !consume ( 'E' ) ) {

			int32_t type = parse_type ( );

			if ( type < 0 )
				return -1;

			names.push ( type );

		}

		int32_t count = 0;
		int32_t list = pop_array ( begin, count );

		exception = make ( kind::dynamic_exception_spec );
		at ( exception ).list = list;
		at ( exception ).count = count;

	}

	consume ( "Dx" );

	if ( !consume ( 'F' ) )
		return -1;

	consume ( 'Y' );

	int32_t result_type = parse_type ( );

	if ( result_type < 0 )
		return -1;

	uint8_t reference = REF_NONE;
	int32_t begin = names.count ( );

	while ( true ) {

		if ( consume ( 'E' ) )
			break;

		if ( consume ( 'v' ) )
			continue;

		if ( consume ( "RE" ) ) {

			reference = REF_LVALUE;

			break;

		}

		if ( consume ( "OE" ) ) {

			reference = REF_RVALUE;

			break;

		}

		int32_t type = parse_type ( );

		if ( type < 0 )
			return -1;

		names.push ( type );

	}

	int32_t count = 0;
	int32_t list = pop_array ( begin, count );
	int32_t id = make ( kind::function_type );
	node& item = at ( id );

	item.a = result_type;
	item.list = list;
	item.count = count;
	item.quals = quals;
	item.extra = reference;
	item.b = exception;
	item.rhs = cache::yes;
	item.function = cache::yes;

	return id;

}

int32_t demangle::itanium::parser::parse_array_type ( ) {

	if ( !consume ( 'A' ) )
		return -1;

	int32_t dimension = -1;

	if ( digit ( ) ) {

		dimension = make_name ( parse_number ( ) );

		if ( !consume ( '_' ) )
			return -1;

	} else if ( !consume ( '_' ) ) {

		dimension = parse_expr ( );

		if ( dimension < 0 || !consume ( '_' ) )
			return -1;

	}

	int32_t type = parse_type ( );

	if ( type < 0 )
		return -1;

	int32_t id = make_pair ( kind::array, type, dimension );

	at ( id ).rhs = cache::yes;
	at ( id ).array = cache::yes;

	return id;

}

int32_t demangle::itanium::parser::parse_member_pointer_type ( ) {

	if ( !consume ( 'M' ) )
		return -1;

	int32_t class_type = parse_type ( );

	if ( class_type < 0 )
		return -1;

	int32_t member_type = parse_type ( );

	if ( member_type < 0 )
		return -1;

	cache rhs = at ( member_type ).rhs;
	int32_t id = make_pair ( kind::pointer_to_member, class_type, member_type );

	at ( id ).rhs = rhs;

	return id;

}

int32_t demangle::itanium::parser::parse_class_enum_type ( ) {

	const char* elaborated = nullptr;

	if ( consume ( "Ts" ) )
		elaborated = "struct";
	else if ( consume ( "Tu" ) )
		elaborated = "union";
	else if ( consume ( "Te" ) )
		elaborated = "enum";

	int32_t name = parse_name ( nullptr );

	if ( name < 0 )
		return -1;

	if ( elaborated ) {

		int32_t id = make ( kind::elaborated );

		at ( id ).text = { elaborated, length_of ( elaborated ) };
		at ( id ).a = name;

		return id;

	}

	return name;

}

int32_t demangle::itanium::parser::parse_vector_type ( ) {

	if ( !consume ( "Dv" ) )
		return -1;

	if ( look ( ) >= '1' && look ( ) <= '9' ) {

		int32_t dimension = make_name ( parse_number ( ) );

		if ( !consume ( '_' ) )
			return -1;

		if ( consume ( 'p' ) ) {

			int32_t id = make ( kind::pixel_vector );

			at ( id ).a = dimension;

			return id;

		}

		int32_t element = parse_type ( );

		if ( element < 0 )
			return -1;

		return make_pair ( kind::vector_type, element, dimension );

	}

	if ( !consume ( '_' ) ) {

		int32_t dimension = parse_expr ( );

		if ( dimension < 0 || !consume ( '_' ) )
			return -1;

		int32_t element = parse_type ( );

		if ( element < 0 )
			return -1;

		return make_pair ( kind::vector_type, element, dimension );

	}

	int32_t element = parse_type ( );

	if ( element < 0 )
		return -1;

	return make_pair ( kind::vector_type, element, -1 );

}

int32_t demangle::itanium::parser::parse_decltype ( ) {

	if ( !consume ( 'D' ) )
		return -1;

	if ( !consume ( 't' ) && !consume ( 'T' ) )
		return -1;

	int32_t expr = parse_expr ( );

	if ( expr < 0 || !consume ( 'E' ) )
		return -1;

	int32_t id = make ( kind::enclosing_expr );

	at ( id ).text = { "decltype", 8 };
	at ( id ).a = expr;

	return id;

}

int32_t demangle::itanium::parser::parse_template_param ( ) {

	const char* begin = first;

	if ( !consume ( 'T' ) )
		return -1;

	int32_t level = 0;

	if ( consume ( 'L' ) ) {

		if ( parse_positive ( level ) )
			return -1;

		level++;

		if ( !consume ( '_' ) )
			return -1;

	}

	int32_t index = 0;

	if ( !consume ( '_' ) ) {

		if ( parse_positive ( index ) )
			return -1;

		index++;

		if ( !consume ( '_' ) )
			return -1;

	}

	if ( incomplete )
		return make_name ( slice { begin, static_cast < int32_t > ( first - 1 - begin ) } );

	if ( permit_forward && level == 0 ) {

		int32_t id = make ( kind::forward_reference );
		node& item = at ( id );

		item.number = index;
		item.rhs = cache::unknown;
		item.array = cache::unknown;
		item.function = cache::unknown;
		forwards.push ( id );

		return id;

	}

	if ( level >= params.count ( ) || params [ static_cast < size_t > ( level ) ] == -1 || index >= list_size ( params [ static_cast < size_t > ( level ) ] ) ) {

		if ( lambda_level == level && level <= params.count ( ) ) {

			if ( level == params.count ( ) )
				params.push ( -1 );

			return make_name ( "auto" );

		}

		return -1;

	}

	return list_item ( params [ static_cast < size_t > ( level ) ], index );

}

bool demangle::itanium::parser::is_template_param_decl ( ) const {

	char c = look ( 1 );

	return look ( ) == 'T' && ( c == 'y' || c == 'p' || c == 't' || c == 'n' || c == 'k' );

}

int32_t demangle::itanium::parser::invent_param ( uint8_t type, int32_t list ) {

	int32_t index = synthetic [ type ]++;
	int32_t id = make ( kind::synthetic_param );

	at ( id ).extra = type;
	at ( id ).number = index;

	if ( list != -1 )
		list_push ( list, id );

	return id;

}

int32_t demangle::itanium::parser::parse_template_param_decl ( int32_t list ) {

	if ( depth >= depth_limit || exhausted )
		return -1;

	depth++;

	int32_t result = parse_param_decl_body ( list );

	if ( result >= 0 )
		at ( result ).rhs = cache::yes;

	depth--;

	return result;

}

int32_t demangle::itanium::parser::parse_param_decl_body ( int32_t list ) {

	if ( consume ( "Ty" ) ) {

		int32_t name = invent_param ( 0, list );
		int32_t id = make ( kind::type_param_decl );

		at ( id ).a = name;

		return id;

	}

	if ( consume ( "Tk" ) ) {

		int32_t constraint = parse_name ( nullptr );

		if ( constraint < 0 )
			return -1;

		int32_t name = invent_param ( 0, list );

		return make_pair ( kind::constrained_param_decl, constraint, name );

	}

	if ( consume ( "Tn" ) ) {

		int32_t name = invent_param ( 1, list );
		int32_t type = parse_type ( );

		if ( type < 0 )
			return -1;

		return make_pair ( kind::non_type_param_decl, name, type );

	}

	if ( consume ( "Tt" ) ) {

		int32_t name = invent_param ( 2, list );
		int32_t begin = names.count ( );
		int32_t old_size = params.count ( );
		int32_t inner = new_scoped ( );
		int32_t clause = -1;
		bool failed = false;

		params.push ( inner );

		while ( !consume ( 'E' ) ) {

			int32_t param = parse_template_param_decl ( inner );

			if ( param < 0 ) {

				failed = true;

				break;

			}

			names.push ( param );

			if ( consume ( 'Q' ) ) {

				clause = parse_constraint ( );

				if ( clause < 0 || !consume ( 'E' ) )
					failed = true;

				break;

			}

		}

		if ( params.count ( ) > old_size )
			params.resize ( static_cast < size_t > ( old_size ) );

		if ( failed )
			return -1;

		int32_t count = 0;
		int32_t inner_list = pop_array ( begin, count );
		int32_t id = make ( kind::template_param_decl );

		at ( id ).a = name;
		at ( id ).list = inner_list;
		at ( id ).count = count;
		at ( id ).b = clause;

		return id;

	}

	if ( consume ( "Tp" ) ) {

		int32_t param = parse_template_param_decl ( list );

		if ( param < 0 )
			return -1;

		int32_t id = make ( kind::param_pack_decl );

		at ( id ).a = param;

		return id;

	}

	return -1;

}

int32_t demangle::itanium::parser::parse_template_args ( bool tag ) {

	if ( !consume ( 'I' ) )
		return -1;

	if ( tag ) {

		params.clear ( );
		params.push ( -2 );
		outer.clear ( );

	}

	int32_t begin = names.count ( );
	int32_t clause = -1;

	while ( !consume ( 'E' ) ) {

		int32_t arg = parse_template_arg ( );

		if ( arg < 0 )
			return -1;

		names.push ( arg );

		if ( tag ) {

			int32_t entry = arg;

			if ( at ( arg ).type == kind::qualified_arg )
				entry = at ( arg ).b;

			if ( at ( arg ).type == kind::argument_pack ) {

				int32_t list = at ( arg ).list;
				int32_t count = at ( arg ).count;

				entry = make_pack ( list, count );

			}

			outer.push ( entry );

		}

		if ( consume ( 'Q' ) ) {

			clause = parse_constraint ( );

			if ( clause < 0 || !consume ( 'E' ) )
				return -1;

			break;

		}

	}

	int32_t count = 0;
	int32_t list = pop_array ( begin, count );
	int32_t id = make ( kind::template_args );

	at ( id ).list = list;
	at ( id ).count = count;
	at ( id ).a = clause;

	return id;

}

int32_t demangle::itanium::parser::make_pack ( int32_t list, int32_t count ) {

	bool array = true;
	bool function = true;
	bool rhs = true;

	for ( int32_t i = 0; i < count; i++ ) {

		node& item = at ( out.arrays [ static_cast < size_t > ( list + i ) ] );

		array = array && item.array == cache::no;
		function = function && item.function == cache::no;
		rhs = rhs && item.rhs == cache::no;

	}

	int32_t id = make ( kind::parameter_pack );
	node& item = at ( id );

	item.list = list;
	item.count = count;
	item.array = array ? cache::no : cache::unknown;
	item.function = function ? cache::no : cache::unknown;
	item.rhs = rhs ? cache::no : cache::unknown;

	return id;

}

int32_t demangle::itanium::parser::parse_template_arg ( ) {

	if ( depth >= depth_limit || exhausted )
		return -1;

	depth++;

	int32_t result = parse_template_arg_body ( );

	depth--;

	return result;

}

int32_t demangle::itanium::parser::parse_template_arg_body ( ) {

	switch ( look ( ) ) {

		case 'X': {

			first++;

			int32_t arg = parse_expr ( );

			if ( arg < 0 || !consume ( 'E' ) )
				return -1;

			return arg;

		}

		case 'J': {

			first++;

			int32_t begin = names.count ( );

			while ( !consume ( 'E' ) ) {

				int32_t arg = parse_template_arg ( );

				if ( arg < 0 )
					return -1;

				names.push ( arg );

			}

			int32_t count = 0;
			int32_t list = pop_array ( begin, count );
			int32_t id = make ( kind::argument_pack );

			at ( id ).list = list;
			at ( id ).count = count;

			return id;

		}

		case 'L': {

			if ( look ( 1 ) == 'Z' ) {

				first += 2;

				int32_t arg = parse_encoding ( );

				if ( arg < 0 || !consume ( 'E' ) )
					return -1;

				return arg;

			}

			return parse_expr_primary ( );

		}

		case 'T': {

			if ( !is_template_param_decl ( ) )
				return parse_type ( );

			int32_t param = parse_template_param_decl ( -1 );

			if ( param < 0 )
				return -1;

			int32_t arg = parse_template_arg ( );

			if ( arg < 0 )
				return -1;

			return make_pair ( kind::qualified_arg, param, arg );

		}

		default:
			return parse_type ( );

	}

}

int32_t demangle::itanium::parser::parse_constraint ( ) {

	bool saved = incomplete;

	incomplete = true;

	int32_t result = parse_expr ( );

	incomplete = saved;

	return result;

}

int32_t demangle::itanium::parser::parse_expr ( ) {

	if ( depth >= depth_limit || exhausted )
		return -1;

	depth++;

	int32_t result = parse_expr_body ( );

	depth--;

	return result;

}

int32_t demangle::itanium::parser::make_unary ( kind type, const char* text, int32_t child, precedence order ) {

	if ( child < 0 )
		return -1;

	int32_t id = make ( type );

	at ( id ).text = { text, length_of ( text ) };
	at ( id ).a = child;
	at ( id ).order = order;

	return id;

}

int32_t demangle::itanium::parser::parse_expr_list ( char end, int32_t& count ) {

	int32_t begin = names.count ( );

	while ( !consume ( end ) ) {

		int32_t expr = parse_expr ( );

		if ( expr < 0 )
			return -1;

		names.push ( expr );

	}

	return pop_array ( begin, count );

}

int32_t demangle::itanium::parser::parse_operator_expr ( const operator_info* op, bool global ) {

	const char* symbol = symbol_of ( op );

	switch ( op->type ) {

		case OP_BINARY: {

			int32_t lhs = parse_expr ( );

			if ( lhs < 0 )
				return -1;

			int32_t rhs = parse_expr ( );

			if ( rhs < 0 )
				return -1;

			int32_t id = make_pair ( kind::binary_expr, lhs, rhs );

			at ( id ).text = { symbol, length_of ( symbol ) };
			at ( id ).order = op->order;

			return id;

		}

		case OP_PREFIX:
			return make_unary ( kind::prefix_expr, symbol, parse_expr ( ), op->order );

		case OP_POSTFIX: {

			if ( consume ( '_' ) )
				return make_unary ( kind::prefix_expr, symbol, parse_expr ( ), op->order );

			return make_unary ( kind::postfix_expr, symbol, parse_expr ( ), op->order );

		}

		case OP_ARRAY: {

			int32_t base = parse_expr ( );

			if ( base < 0 )
				return -1;

			int32_t index = parse_expr ( );

			if ( index < 0 )
				return -1;

			int32_t id = make_pair ( kind::subscript_expr, base, index );

			at ( id ).order = op->order;

			return id;

		}

		case OP_MEMBER: {

			int32_t lhs = parse_expr ( );

			if ( lhs < 0 )
				return -1;

			int32_t rhs = parse_expr ( );

			if ( rhs < 0 )
				return -1;

			int32_t id = make_pair ( kind::member_expr, lhs, rhs );

			at ( id ).text = { symbol, length_of ( symbol ) };
			at ( id ).order = op->order;

			return id;

		}

		case OP_NEW: {

			int32_t expr_count = 0;
			int32_t expr_list = parse_expr_list ( '_', expr_count );

			if ( expr_list < 0 )
				return -1;

			int32_t type = parse_type ( );

			if ( type < 0 )
				return -1;

			bool inits = consume ( "pi" );
			int32_t begin = names.count ( );

			while ( !consume ( 'E' ) ) {

				if ( !inits )
					return -1;

				int32_t init = parse_expr ( );

				if ( init < 0 )
					return -1;

				names.push ( init );

			}

			int32_t init_count = 0;
			int32_t init_list = pop_array ( begin, init_count );
			int32_t id = make ( kind::new_expr );
			node& item = at ( id );

			item.list = expr_list;
			item.count = expr_count;
			item.a = type;
			item.list2 = init_list;
			item.count2 = init_count;
			item.flags = static_cast < uint8_t > ( ( global ? FLAG_A : 0 ) | ( op->flag ? FLAG_B : 0 ) );
			item.order = op->order;

			return id;

		}

		case OP_DELETE: {

			int32_t expr = parse_expr ( );

			if ( expr < 0 )
				return -1;

			int32_t id = make ( kind::delete_expr );

			at ( id ).a = expr;
			at ( id ).flags = static_cast < uint8_t > ( ( global ? FLAG_A : 0 ) | ( op->flag ? FLAG_B : 0 ) );
			at ( id ).order = op->order;

			return id;

		}

		case OP_CALL: {

			int32_t callee = parse_expr ( );

			if ( callee < 0 )
				return -1;

			int32_t count = 0;
			int32_t list = parse_expr_list ( 'E', count );

			if ( list < 0 )
				return -1;

			int32_t id = make ( kind::call_expr );

			at ( id ).a = callee;
			at ( id ).list = list;
			at ( id ).count = count;
			at ( id ).flags = op->flag ? FLAG_A : 0;
			at ( id ).order = op->order;

			return id;

		}

		case OP_CAST: {

			bool saved = try_args;

			try_args = false;

			int32_t type = parse_type ( );

			try_args = saved;

			if ( type < 0 )
				return -1;

			int32_t begin = names.count ( );
			bool many = consume ( '_' );

			while ( !consume ( 'E' ) ) {

				int32_t expr = parse_expr ( );

				if ( expr < 0 )
					return -1;

				names.push ( expr );

				if ( !many )
					break;

			}

			int32_t count = 0;
			int32_t list = pop_array ( begin, count );

			if ( !many && count != 1 )
				return -1;

			int32_t id = make ( kind::conversion_expr );

			at ( id ).a = type;
			at ( id ).list = list;
			at ( id ).count = count;
			at ( id ).order = op->order;

			return id;

		}

		case OP_CONDITIONAL: {

			int32_t condition = parse_expr ( );

			if ( condition < 0 )
				return -1;

			int32_t lhs = parse_expr ( );

			if ( lhs < 0 )
				return -1;

			int32_t rhs = parse_expr ( );

			if ( rhs < 0 )
				return -1;

			int32_t id = make_pair ( kind::conditional_expr, condition, lhs );

			at ( id ).c = rhs;
			at ( id ).order = op->order;

			return id;

		}

		case OP_NAMED_CAST: {

			int32_t type = parse_type ( );

			if ( type < 0 )
				return -1;

			int32_t expr = parse_expr ( );

			if ( expr < 0 )
				return -1;

			int32_t id = make_pair ( kind::cast_expr, type, expr );

			at ( id ).text = { symbol, length_of ( symbol ) };
			at ( id ).order = op->order;

			return id;

		}

		case OP_OF_ID: {

			int32_t arg = op->flag ? parse_type ( ) : parse_expr ( );

			return make_unary ( kind::enclosing_expr, symbol, arg, op->order );

		}

		default:
			return -1;

	}

}

int32_t demangle::itanium::parser::parse_expr_body ( ) {

	bool global = consume ( "gs" );
	const operator_info* op = parse_operator_encoding ( );

	if ( op )
		return parse_operator_expr ( op, global );

	if ( left ( ) < 2 )
		return -1;

	if ( look ( ) == 'L' )
		return parse_expr_primary ( );

	if ( look ( ) == 'T' )
		return parse_template_param ( );

	if ( look ( ) == 'f' ) {

		if ( look ( 1 ) == 'p' || ( look ( 1 ) == 'L' && is_digit ( look ( 2 ) ) ) )
			return parse_function_param ( );

		return parse_fold_expr ( );

	}

	if ( consume ( "il" ) ) {

		int32_t begin = names.count ( );

		while ( !consume ( 'E' ) ) {

			int32_t expr = parse_braced_expr ( );

			if ( expr < 0 )
				return -1;

			names.push ( expr );

		}

		int32_t count = 0;
		int32_t list = pop_array ( begin, count );
		int32_t id = make ( kind::init_list );

		at ( id ).list = list;
		at ( id ).count = count;

		return id;

	}

	if ( consume ( "mc" ) ) {

		int32_t type = parse_type ( );

		if ( type < 0 )
			return -1;

		int32_t expr = parse_expr ( );

		if ( expr < 0 )
			return -1;

		slice offset = parse_number ( true );

		if ( !consume ( 'E' ) )
			return -1;

		int32_t id = make_pair ( kind::member_conversion_expr, type, expr );

		at ( id ).text = offset;
		at ( id ).order = precedence::unary;

		return id;

	}

	if ( consume ( "nx" ) )
		return make_unary ( kind::enclosing_expr, "noexcept ", parse_expr ( ), precedence::unary );

	if ( look ( ) == 'r' && ( look ( 1 ) == 'q' || look ( 1 ) == 'Q' ) )
		return parse_requires_expr ( );

	if ( consume ( "so" ) ) {

		int32_t type = parse_type ( );

		if ( type < 0 )
			return -1;

		int32_t expr = parse_expr ( );

		if ( expr < 0 )
			return -1;

		slice offset = parse_number ( true );
		int32_t begin = names.count ( );

		while ( consume ( '_' ) )
			names.push ( make_name ( parse_number ( ) ) );

		bool past_end = consume ( 'p' );

		if ( !consume ( 'E' ) )
			return -1;

		int32_t count = 0;
		int32_t list = pop_array ( begin, count );
		int32_t id = make_pair ( kind::subobject_expr, type, expr );

		at ( id ).text = offset;
		at ( id ).list = list;
		at ( id ).count = count;
		at ( id ).flags = past_end ? FLAG_A : 0;

		return id;

	}

	if ( consume ( "sp" ) ) {

		int32_t child = parse_expr ( );

		if ( child < 0 )
			return -1;

		int32_t id = make ( kind::pack_expansion );

		at ( id ).a = child;

		return id;

	}

	if ( consume ( "sZ" ) ) {

		if ( look ( ) == 'T' ) {

			int32_t pack = parse_template_param ( );

			if ( pack < 0 )
				return -1;

			int32_t id = make ( kind::sizeof_pack_expr );

			at ( id ).a = pack;

			return id;

		}

		return make_unary ( kind::enclosing_expr, "sizeof... ", parse_function_param ( ), precedence::primary );

	}

	if ( consume ( "sP" ) ) {

		int32_t begin = names.count ( );

		while ( !consume ( 'E' ) ) {

			int32_t arg = parse_template_arg ( );

			if ( arg < 0 )
				return -1;

			names.push ( arg );

		}

		int32_t count = 0;
		int32_t list = pop_array ( begin, count );
		int32_t pack = make ( kind::node_array );

		at ( pack ).list = list;
		at ( pack ).count = count;

		return make_unary ( kind::enclosing_expr, "sizeof... ", pack, precedence::primary );

	}

	if ( consume ( "tl" ) ) {

		int32_t type = parse_type ( );

		if ( type < 0 )
			return -1;

		int32_t begin = names.count ( );

		while ( !consume ( 'E' ) ) {

			int32_t expr = parse_braced_expr ( );

			if ( expr < 0 )
				return -1;

			names.push ( expr );

		}

		int32_t count = 0;
		int32_t list = pop_array ( begin, count );
		int32_t id = make ( kind::init_list );

		at ( id ).a = type;
		at ( id ).list = list;
		at ( id ).count = count;

		return id;

	}

	if ( consume ( "tr" ) )
		return make_name ( "throw" );

	if ( consume ( "tw" ) ) {

		int32_t expr = parse_expr ( );

		if ( expr < 0 )
			return -1;

		int32_t id = make ( kind::throw_expr );

		at ( id ).a = expr;

		return id;

	}

	if ( consume ( 'u' ) ) {

		int32_t name = parse_source_name ( );

		if ( name < 0 )
			return -1;

		bool uuid = false;
		int32_t uuid_arg = -1;

		if ( same ( at ( name ).text, "__uuidof" ) ) {

			if ( consume ( 't' ) ) {

				uuid_arg = parse_type ( );
				uuid = true;

			} else if ( consume ( 'z' ) ) {

				uuid_arg = parse_expr ( );
				uuid = true;

			}

		}

		int32_t begin = names.count ( );

		if ( uuid ) {

			if ( uuid_arg < 0 )
				return -1;

			names.push ( uuid_arg );

		} else {

			while ( !consume ( 'E' ) ) {

				int32_t arg = parse_template_arg ( );

				if ( arg < 0 )
					return -1;

				names.push ( arg );

			}

		}

		int32_t count = 0;
		int32_t list = pop_array ( begin, count );
		int32_t id = make ( kind::call_expr );

		at ( id ).a = name;
		at ( id ).list = list;
		at ( id ).count = count;
		at ( id ).order = precedence::postfix;

		return id;

	}

	return parse_unresolved_name ( global );

}

int32_t demangle::itanium::parser::parse_integer_literal ( const char* type ) {

	slice value = parse_number ( true );

	if ( !value.length || !consume ( 'E' ) )
		return -1;

	int32_t id = make ( kind::integer_literal );

	at ( id ).text = { type, length_of ( type ) };
	at ( id ).text2 = value;

	return id;

}

int32_t demangle::itanium::parser::parse_float_literal ( uint8_t width ) {

	int32_t size = width == 0 ? 8 : ( width == 1 ? 16 : 20 );

	if ( left ( ) <= size )
		return -1;

	for ( int32_t i = 0; i < size; i++ ) {

		char c = first [ i ];

		if ( !is_digit ( c ) && !( c >= 'a' && c <= 'f' ) )
			return -1;

	}

	slice data = { first, size };

	first += size;

	if ( !consume ( 'E' ) )
		return -1;

	int32_t id = make ( kind::float_literal );

	at ( id ).text = data;
	at ( id ).extra = width;

	return id;

}

int32_t demangle::itanium::parser::parse_expr_primary ( ) {

	if ( !consume ( 'L' ) )
		return -1;

	switch ( look ( ) ) {

		case 'w':
			first++;
			return parse_integer_literal ( "wchar_t" );

		case 'b': {

			if ( consume ( "b0E" ) || consume ( "b1E" ) ) {

				int32_t id = make ( kind::bool_expr );

				at ( id ).flags = first [ -2 ] == '1' ? FLAG_A : 0;

				return id;

			}

			return -1;

		}

		case 'c':
			first++;
			return parse_integer_literal ( "char" );

		case 'a':
			first++;
			return parse_integer_literal ( "signed char" );

		case 'h':
			first++;
			return parse_integer_literal ( "unsigned char" );

		case 's':
			first++;
			return parse_integer_literal ( "short" );

		case 't':
			first++;
			return parse_integer_literal ( "unsigned short" );

		case 'i':
			first++;
			return parse_integer_literal ( "" );

		case 'j':
			first++;
			return parse_integer_literal ( "u" );

		case 'l':
			first++;
			return parse_integer_literal ( "l" );

		case 'm':
			first++;
			return parse_integer_literal ( "ul" );

		case 'x':
			first++;
			return parse_integer_literal ( "ll" );

		case 'y':
			first++;
			return parse_integer_literal ( "ull" );

		case 'n':
			first++;
			return parse_integer_literal ( "__int128" );

		case 'o':
			first++;
			return parse_integer_literal ( "unsigned __int128" );

		case 'f':
			first++;
			return parse_float_literal ( 0 );

		case 'd':
			first++;
			return parse_float_literal ( 1 );

		case 'e':
			first++;
			return parse_float_literal ( 2 );

		case '_': {

			if ( consume ( "_Z" ) ) {

				int32_t result = parse_encoding ( );

				if ( result >= 0 && consume ( 'E' ) )
					return result;

			}

			return -1;

		}

		case 'A': {

			int32_t type = parse_type ( );

			if ( type < 0 || !consume ( 'E' ) )
				return -1;

			int32_t id = make ( kind::string_literal );

			at ( id ).a = type;

			return id;

		}

		case 'D': {

			if ( consume ( "Dn" ) ) {

				consume ( '0' );

				if ( consume ( 'E' ) )
					return make_name ( "nullptr" );

			}

			return -1;

		}

		case 'T':
			return -1;

		case 'U': {

			if ( look ( 1 ) != 'l' )
				return -1;

			int32_t type = parse_unnamed_type_name ( nullptr );

			if ( type < 0 || !consume ( 'E' ) )
				return -1;

			int32_t id = make ( kind::lambda_expr );

			at ( id ).a = type;

			return id;

		}

		default: {

			int32_t type = parse_type ( );

			if ( type < 0 )
				return -1;

			slice number = parse_number ( true );

			if ( !number.length || !consume ( 'E' ) )
				return -1;

			int32_t id = make ( kind::enum_literal );

			at ( id ).a = type;
			at ( id ).text = number;

			return id;

		}

	}

}

int32_t demangle::itanium::parser::parse_function_param ( ) {

	if ( consume ( "fpT" ) )
		return make_name ( "this" );

	if ( consume ( "fp" ) ) {

		parse_cv ( );

		slice number = parse_number ( );

		if ( !consume ( '_' ) )
			return -1;

		int32_t id = make ( kind::function_param );

		at ( id ).text = number;

		return id;

	}

	if ( consume ( "fL" ) ) {

		if ( !parse_number ( ).length || !consume ( 'p' ) )
			return -1;

		parse_cv ( );

		slice number = parse_number ( );

		if ( !consume ( '_' ) )
			return -1;

		int32_t id = make ( kind::function_param );

		at ( id ).text = number;

		return id;

	}

	return -1;

}

int32_t demangle::itanium::parser::parse_fold_expr ( ) {

	if ( !consume ( 'f' ) )
		return -1;

	bool left_fold = false;
	bool initializer = false;

	switch ( look ( ) ) {

		case 'L':
			left_fold = true;
			initializer = true;
			break;

		case 'R':
			initializer = true;
			break;

		case 'l':
			left_fold = true;
			break;

		case 'r':
			break;

		default:
			return -1;

	}

	first++;

	const operator_info* op = parse_operator_encoding ( );

	if ( !op )
		return -1;

	int32_t name_length = length_of ( op->name );

	if ( !( op->type == OP_BINARY || ( op->type == OP_MEMBER && op->name [ name_length - 1 ] == '*' ) ) )
		return -1;

	int32_t pack = parse_expr ( );

	if ( pack < 0 )
		return -1;

	int32_t init = -1;

	if ( initializer ) {

		init = parse_expr ( );

		if ( init < 0 )
			return -1;

	}

	if ( left_fold && init >= 0 ) {

		int32_t held = pack;

		pack = init;
		init = held;

	}

	const char* symbol = symbol_of ( op );
	int32_t id = make_pair ( kind::fold_expr, pack, init );

	at ( id ).text = { symbol, length_of ( symbol ) };
	at ( id ).flags = left_fold ? FLAG_A : 0;

	return id;

}

int32_t demangle::itanium::parser::parse_braced_expr ( ) {

	if ( depth >= depth_limit || exhausted )
		return -1;

	depth++;

	int32_t result = parse_braced_body ( );

	depth--;

	return result;

}

int32_t demangle::itanium::parser::parse_braced_body ( ) {

	if ( look ( ) == 'd' ) {

		switch ( look ( 1 ) ) {

			case 'i': {

				first += 2;

				int32_t field = parse_source_name ( );

				if ( field < 0 )
					return -1;

				int32_t init = parse_braced_expr ( );

				if ( init < 0 )
					return -1;

				return make_pair ( kind::braced_expr, field, init );

			}

			case 'x': {

				first += 2;

				int32_t index = parse_expr ( );

				if ( index < 0 )
					return -1;

				int32_t init = parse_braced_expr ( );

				if ( init < 0 )
					return -1;

				int32_t id = make_pair ( kind::braced_expr, index, init );

				at ( id ).flags = FLAG_A;

				return id;

			}

			case 'X': {

				first += 2;

				int32_t range_first = parse_expr ( );

				if ( range_first < 0 )
					return -1;

				int32_t range_last = parse_expr ( );

				if ( range_last < 0 )
					return -1;

				int32_t init = parse_braced_expr ( );

				if ( init < 0 )
					return -1;

				int32_t id = make_pair ( kind::braced_range_expr, range_first, range_last );

				at ( id ).c = init;

				return id;

			}

			default:
				break;

		}

	}

	return parse_expr ( );

}

int32_t demangle::itanium::parser::parse_requires_expr ( ) {

	int32_t param_list = 0;
	int32_t param_count = 0;

	if ( consume ( "rQ" ) ) {

		int32_t begin = names.count ( );

		while ( !consume ( '_' ) ) {

			int32_t type = parse_type ( );

			if ( type < 0 )
				return -1;

			names.push ( type );

		}

		param_list = pop_array ( begin, param_count );

	} else if ( !consume ( "rq" ) )
		return -1;

	int32_t begin = names.count ( );

	do {

		int32_t requirement = -1;

		if ( consume ( 'X' ) ) {

			int32_t expr = parse_expr ( );

			if ( expr < 0 )
				return -1;

			bool is_noexcept = consume ( 'N' );
			int32_t constraint = -1;

			if ( consume ( 'R' ) ) {

				constraint = parse_name ( nullptr );

				if ( constraint < 0 )
					return -1;

			}

			requirement = make_pair ( kind::expr_requirement, expr, constraint );
			at ( requirement ).flags = is_noexcept ? FLAG_A : 0;

		} else if ( consume ( 'T' ) ) {

			int32_t type = parse_type ( );

			if ( type < 0 )
				return -1;

			requirement = make ( kind::type_requirement );
			at ( requirement ).a = type;

		} else if ( consume ( 'Q' ) ) {

			int32_t nested = parse_expr ( );

			if ( nested < 0 )
				return -1;

			requirement = make ( kind::nested_requirement );
			at ( requirement ).a = nested;

		}

		if ( requirement < 0 )
			return -1;

		names.push ( requirement );

	} while ( !consume ( 'E' ) );

	int32_t count = 0;
	int32_t list = pop_array ( begin, count );
	int32_t id = make ( kind::requires_expr );

	at ( id ).list = param_list;
	at ( id ).count = param_count;
	at ( id ).list2 = list;
	at ( id ).count2 = count;

	return id;

}

int32_t demangle::itanium::parser::parse_unresolved_name ( bool global ) {

	int32_t so_far = -1;

	if ( consume ( "srN" ) ) {

		so_far = parse_unresolved_type ( );

		if ( so_far < 0 )
			return -1;

		if ( look ( ) == 'I' ) {

			int32_t args = parse_template_args ( false );

			if ( args < 0 )
				return -1;

			so_far = make_pair ( kind::name_with_args, so_far, args );

		}

		while ( !consume ( 'E' ) ) {

			int32_t qual = parse_simple_id ( );

			if ( qual < 0 )
				return -1;

			so_far = make_pair ( kind::qualified_name, so_far, qual );

		}

		int32_t base = parse_base_unresolved_name ( );

		if ( base < 0 )
			return -1;

		return make_pair ( kind::qualified_name, so_far, base );

	}

	if ( !consume ( "sr" ) ) {

		so_far = parse_base_unresolved_name ( );

		if ( so_far < 0 )
			return -1;

		if ( global ) {

			int32_t id = make ( kind::global_qualified );

			at ( id ).a = so_far;
			so_far = id;

		}

		return so_far;

	}

	if ( digit ( ) ) {

		do {

			int32_t qual = parse_simple_id ( );

			if ( qual < 0 )
				return -1;

			if ( so_far >= 0 )
				so_far = make_pair ( kind::qualified_name, so_far, qual );
			else if ( global ) {

				so_far = make ( kind::global_qualified );
				at ( so_far ).a = qual;

			} else
				so_far = qual;

		} while ( !consume ( 'E' ) );

	} else {

		so_far = parse_unresolved_type ( );

		if ( so_far < 0 )
			return -1;

		if ( look ( ) == 'I' ) {

			int32_t args = parse_template_args ( false );

			if ( args < 0 )
				return -1;

			so_far = make_pair ( kind::name_with_args, so_far, args );

		}

	}

	int32_t base = parse_base_unresolved_name ( );

	if ( base < 0 )
		return -1;

	return make_pair ( kind::qualified_name, so_far, base );

}

int32_t demangle::itanium::parser::parse_unresolved_type ( ) {

	if ( look ( ) == 'T' ) {

		int32_t param = parse_template_param ( );

		if ( param < 0 )
			return -1;

		subs.push ( param );

		return param;

	}

	if ( look ( ) == 'D' ) {

		int32_t type = parse_decltype ( );

		if ( type < 0 )
			return -1;

		subs.push ( type );

		return type;

	}

	return parse_substitution ( );

}

int32_t demangle::itanium::parser::parse_simple_id ( ) {

	int32_t name = parse_source_name ( );

	if ( name < 0 )
		return -1;

	if ( look ( ) == 'I' ) {

		int32_t args = parse_template_args ( false );

		if ( args < 0 )
			return -1;

		return make_pair ( kind::name_with_args, name, args );

	}

	return name;

}

int32_t demangle::itanium::parser::parse_base_unresolved_name ( ) {

	if ( digit ( ) )
		return parse_simple_id ( );

	if ( consume ( "dn" ) )
		return parse_destructor_name ( );

	consume ( "on" );

	int32_t name = parse_operator_name ( nullptr );

	if ( name < 0 )
		return -1;

	if ( look ( ) == 'I' ) {

		int32_t args = parse_template_args ( false );

		if ( args < 0 )
			return -1;

		return make_pair ( kind::name_with_args, name, args );

	}

	return name;

}

int32_t demangle::itanium::parser::parse_destructor_name ( ) {

	int32_t result = digit ( ) ? parse_simple_id ( ) : parse_unresolved_type ( );

	if ( result < 0 )
		return -1;

	int32_t id = make ( kind::dtor_name );

	at ( id ).a = result;

	return id;

}
