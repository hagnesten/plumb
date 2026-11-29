#include "demangle/microsoft/parser/parser.h"
#include "demangle/microsoft/printer/printer.h"

const char* const demangle::microsoft::basic_codes [ 36 ] = {
	nullptr, nullptr, "operator new", "operator delete", "operator=", "operator>>", "operator<<", "operator!", "operator==", "operator!=",
	"operator[]", nullptr, "operator->", "operator*", "operator++", "operator--", "operator-", "operator+", "operator&", "operator->*",
	"operator/", "operator%", "operator<", "operator<=", "operator>", "operator>=", "operator,", "operator()", "operator~", "operator^",
	"operator|", "operator&&", "operator||", "operator*=", "operator+=", "operator-="
};

const char* const demangle::microsoft::under_codes [ 36 ] = {
	"operator/=", "operator%=", "operator>>=", "operator<<=", "operator&=", "operator|=", "operator^=", nullptr, nullptr, nullptr,
	nullptr, nullptr, nullptr, "`vbase dtor'", "`vector deleting dtor'", "`default ctor closure'", "`scalar deleting dtor'", "`vector ctor iterator'", "`vector dtor iterator'", "`vector vbase ctor iterator'",
	"`virtual displacement map'", "`eh vector ctor iterator'", "`eh vector dtor iterator'", "`eh vector vbase ctor iterator'", "`copy ctor closure'", nullptr, nullptr, nullptr, nullptr, "`local vftable ctor closure'",
	"operator new[]", "operator delete[]", nullptr, nullptr, nullptr, nullptr
};

const char* const demangle::microsoft::double_under_codes [ 36 ] = {
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
	"`managed vector ctor iterator'", "`managed vector dtor iterator'", "`EH vector copy ctor iterator'", "`EH vector vbase copy ctor iterator'", nullptr, nullptr, "`vector copy ctor iterator'", "`vector vbase copy constructor iterator'", "`managed vector vbase copy constructor iterator'", nullptr,
	nullptr, "operator co_await", "operator<=>", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

bool demangle::microsoft::is_digit ( char c ) {

	return c >= '0' && c <= '9';

}

bool demangle::microsoft::rebased_hex ( char c ) {

	return c >= 'A' && c <= 'P';

}

uint32_t demangle::microsoft::trailing_nulls ( const uint8_t* bytes, int32_t length ) {

	uint32_t count = 0;

	while ( length > 0 && bytes [ length - 1 ] == 0 ) {

		length--;
		count++;

	}

	return count;

}

uint32_t demangle::microsoft::embedded_nulls ( const uint8_t* bytes, uint32_t length ) {

	uint32_t count = 0;

	for ( uint32_t i = 0; i < length; i++ ) {

		if ( bytes [ i ] == 0 )
			count++;

	}

	return count;

}

uint32_t demangle::microsoft::char_size ( const uint8_t* bytes, uint32_t chars, uint64_t total ) {

	if ( total % 2 == 1 )
		return 1;

	if ( total < 32 ) {

		uint32_t nulls = trailing_nulls ( bytes, static_cast < int32_t > ( chars ) );

		if ( nulls >= 4 && total % 4 == 0 )
			return 4;

		if ( nulls >= 2 )
			return 2;

		return 1;

	}

	uint32_t nulls = embedded_nulls ( bytes, chars );

	if ( nulls >= 2 * chars / 3 && total % 4 == 0 )
		return 4;

	if ( nulls >= chars / 3 )
		return 2;

	return 1;

}

demangle::microsoft::parser::parser ( tree& target, const char* text, int32_t length ) : out ( target ), first ( text ), last ( text + length ) {

}

bool demangle::microsoft::parser::empty ( ) const {

	return first >= last;

}

char demangle::microsoft::parser::front ( ) const {

	return first < last ? *first : 0;

}

int32_t demangle::microsoft::parser::left ( ) const {

	return static_cast < int32_t > ( last - first );

}

bool demangle::microsoft::parser::consume ( char value ) {

	if ( first < last && *first == value ) {

		first++;

		return true;

	}

	return false;

}

bool demangle::microsoft::parser::starts ( const char* text ) const {

	int32_t length = length_of ( text );

	if ( left ( ) < length )
		return false;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( first [ i ] != text [ i ] )
			return false;

	}

	return true;

}

bool demangle::microsoft::parser::consume ( const char* text ) {

	if ( !starts ( text ) )
		return false;

	first += length_of ( text );

	return true;

}

bool demangle::microsoft::parser::starts_digit ( ) const {

	return first < last && is_digit ( *first );

}

void demangle::microsoft::parser::skip ( int32_t count ) {

	first = count < left ( ) ? first + count : last;

}

int32_t demangle::microsoft::parser::make ( kind type ) {

	if ( out.nodes.count ( ) >= node_limit )
		error = true;

	node& item = out.nodes.emplace ( );

	item.type = type;

	return out.nodes.count ( ) - 1;

}

demangle::microsoft::node& demangle::microsoft::parser::at ( int32_t id ) {

	if ( id < 0 || id >= out.nodes.count ( ) ) {

		error = true;
		spare = node ( );

		return spare;

	}

	return out.nodes [ static_cast < size_t > ( id ) ];

}

demangle::slice demangle::microsoft::parser::store ( const output& text ) {

	base::list < char >& chars = out.strings.emplace ( );
	int32_t length = text.position ( );

	chars.reserve ( static_cast < size_t > ( length > 0 ? length : 1 ) );

	for ( int32_t i = 0; i < length; i++ )
		chars.push ( text.data ( ) [ i ] );

	return { chars.data ( ), length };

}

bool demangle::microsoft::parser::enter ( ) {

	if ( error || depth >= depth_limit ) {

		error = true;

		return false;

	}

	depth++;

	return true;

}

void demangle::microsoft::parser::leave ( ) {

	depth--;

}

int32_t demangle::microsoft::parser::pop_array ( int32_t begin ) {

	int32_t id = make ( kind::node_array );
	int32_t start = out.arrays.count ( );
	int32_t count = scratch.count ( ) - begin;

	for ( int32_t i = begin; i < scratch.count ( ); i++ )
		out.arrays.push ( scratch [ static_cast < size_t > ( i ) ] );

	scratch.resize ( static_cast < size_t > ( begin ) );
	at ( id ).list = start;
	at ( id ).count = count;

	return id;

}

int32_t demangle::microsoft::parser::last_component ( int32_t qualified ) const {

	const node& item = out.nodes [ static_cast < size_t > ( qualified ) ];

	if ( item.count <= 0 )
		return -1;

	return out.arrays [ static_cast < size_t > ( item.list + item.count - 1 ) ];

}

int32_t demangle::microsoft::parser::parse ( ) {

	int32_t result = parse_symbol ( );

	return error ? -1 : result;

}

int32_t demangle::microsoft::parser::parse_symbol ( ) {

	if ( !enter ( ) )
		return -1;

	int32_t result = -1;

	if ( starts ( "." ) )
		result = typeinfo_name ( );
	else if ( starts ( "??@" ) )
		result = md5_name ( );
	else if ( !consume ( '?' ) )
		error = true;
	else {

		bool handled = false;

		result = special_intrinsic ( handled );

		if ( !handled )
			result = declarator ( );

	}

	leave ( );

	return error ? -1 : result;

}

int32_t demangle::microsoft::parser::typeinfo_name ( ) {

	consume ( '.' );

	int32_t type = parse_type ( MODE_RESULT );

	if ( error || !empty ( ) ) {

		error = true;

		return -1;

	}

	return synthesize_variable ( type, "`RTTI Type Descriptor Name'" );

}

int32_t demangle::microsoft::parser::md5_name ( ) {

	const char* start = first;
	const char* at_sign = first + 3;

	while ( at_sign < last && *at_sign != '@' )
		at_sign++;

	if ( at_sign >= last ) {

		error = true;

		return -1;

	}

	first = at_sign + 1;
	consume ( "??_R4@" );

	int32_t identifier = make ( kind::named_identifier );

	at ( identifier ).name = { start, static_cast < int32_t > ( first - start ) };

	int32_t symbol = make ( kind::md5_symbol );

	at ( symbol ).a = synthesize_name ( identifier );

	return symbol;

}

int32_t demangle::microsoft::parser::special_intrinsic ( bool& handled ) {

	handled = true;

	if ( consume ( "?_7" ) )
		return special_table ( "`vftable'" );

	if ( consume ( "?_8" ) )
		return special_table ( "`vbtable'" );

	if ( consume ( "?_9" ) )
		return vcall_thunk ( );

	if ( consume ( "?_A" ) || consume ( "?_P" ) ) {

		error = true;

		return -1;

	}

	if ( consume ( "?_B" ) )
		return static_guard ( false );

	if ( consume ( "?_C" ) )
		return string_literal ( );

	if ( consume ( "?_R0" ) ) {

		int32_t type = parse_type ( MODE_RESULT );

		if ( error || !consume ( "@8" ) || !empty ( ) ) {

			error = true;

			return -1;

		}

		return synthesize_variable ( type, "`RTTI Type Descriptor'" );

	}

	if ( consume ( "?_R1" ) )
		return base_class_descriptor ( );

	if ( consume ( "?_R2" ) )
		return untyped_variable ( "`RTTI Base Class Array'" );

	if ( consume ( "?_R3" ) )
		return untyped_variable ( "`RTTI Class Hierarchy Descriptor'" );

	if ( consume ( "?_R4" ) )
		return special_table ( "`RTTI Complete Object Locator'" );

	if ( consume ( "?_S" ) )
		return special_table ( "`local vftable'" );

	if ( consume ( "?__E" ) )
		return init_fini ( false );

	if ( consume ( "?__F" ) )
		return init_fini ( true );

	if ( consume ( "?__J" ) )
		return static_guard ( true );

	handled = false;

	return -1;

}

uint8_t demangle::microsoft::parser::char_literal ( ) {

	if ( empty ( ) ) {

		error = true;

		return 0;

	}

	if ( front ( ) != '?' ) {

		uint8_t value = static_cast < uint8_t > ( *first );

		first++;

		return value;

	}

	first++;

	if ( empty ( ) ) {

		error = true;

		return 0;

	}

	if ( consume ( '$' ) ) {

		if ( left ( ) < 2 || !rebased_hex ( first [ 0 ] ) || !rebased_hex ( first [ 1 ] ) ) {

			error = true;

			return 0;

		}

		uint8_t value = static_cast < uint8_t > ( ( ( first [ 0 ] - 'A' ) << 4 ) | ( first [ 1 ] - 'A' ) );

		first += 2;

		return value;

	}

	char c = front ( );

	if ( is_digit ( c ) ) {

		const char* lookup = ",/\\:. \n\t'-";

		first++;

		return static_cast < uint8_t > ( lookup [ c - '0' ] );

	}

	if ( c >= 'a' && c <= 'z' ) {

		first++;

		return static_cast < uint8_t > ( 0xE1 + ( c - 'a' ) );

	}

	if ( c >= 'A' && c <= 'Z' ) {

		first++;

		return static_cast < uint8_t > ( 0xC1 + ( c - 'A' ) );

	}

	error = true;

	return 0;

}

uint32_t demangle::microsoft::parser::wide_literal ( ) {

	uint8_t high = char_literal ( );

	if ( error || empty ( ) ) {

		error = true;

		return 0;

	}

	uint8_t low = char_literal ( );

	if ( error )
		return 0;

	return ( static_cast < uint32_t > ( high ) << 8 ) | low;

}

int32_t demangle::microsoft::parser::string_literal ( ) {

	output text;

	if ( !consume ( "@_" ) || empty ( ) ) {

		error = true;

		return -1;

	}

	char type = front ( );

	first++;

	bool wide = false;

	if ( type == '1' )
		wide = true;
	else if ( type != '0' ) {

		error = true;

		return -1;

	}

	uint64_t size = 0;
	bool negative = false;

	if ( !number ( size, negative ) || negative || size < ( wide ? 2u : 1u ) ) {

		error = true;

		return -1;

	}

	while ( first < last && *first != '@' )
		first++;

	if ( empty ( ) ) {

		error = true;

		return -1;

	}

	first++;

	if ( empty ( ) ) {

		error = true;

		return -1;

	}

	int32_t id = make ( kind::string_literal_symbol );
	bool truncated = false;
	uint8_t kind_value = CHAR_NARROW;

	if ( wide ) {

		kind_value = CHAR_WIDE;

		if ( size > 64 )
			truncated = true;

		while ( !consume ( '@' ) ) {

			if ( left ( ) < 2 ) {

				error = true;

				return -1;

			}

			uint32_t value = wide_literal ( );

			if ( error )
				return -1;

			if ( size != 2 || truncated )
				escaped_char ( text, value );

			size -= 2;

		}

	} else {

		uint8_t bytes [ 128 ];
		uint32_t decoded = 0;

		while ( !consume ( '@' ) ) {

			if ( empty ( ) || decoded >= 128 ) {

				error = true;

				return -1;

			}

			bytes [ decoded++ ] = char_literal ( );

			if ( error )
				return -1;

		}

		if ( size > decoded )
			truncated = true;

		uint32_t width = char_size ( bytes, decoded, size );

		kind_value = width == 1 ? CHAR_NARROW : ( width == 2 ? CHAR_16 : CHAR_32 );

		uint32_t chars = decoded / width;

		for ( uint32_t i = 0; i < chars; i++ ) {

			uint32_t value = 0;

			for ( uint32_t k = 0; k < width; k++ )
				value |= static_cast < uint32_t > ( bytes [ i * width + k ] ) << ( 8 * k );

			if ( i + 1 < chars || truncated )
				escaped_char ( text, value );

		}

	}

	if ( text.full ( ) ) {

		error = true;

		return -1;

	}

	slice decoded_text = store ( text );

	at ( id ).sub = kind_value;
	at ( id ).flag = truncated;
	at ( id ).name = decoded_text;

	return id;

}

int32_t demangle::microsoft::parser::special_table ( const char* text ) {

	int32_t identifier = make ( kind::named_identifier );

	at ( identifier ).name = { text, length_of ( text ) };

	int32_t name = name_scope_chain ( identifier );

	if ( error )
		return -1;

	int32_t symbol = make ( kind::special_table_symbol );

	at ( symbol ).a = name;

	if ( empty ( ) ) {

		error = true;

		return -1;

	}

	char code = front ( );

	first++;

	if ( code != '6' && code != '7' ) {

		error = true;

		return -1;

	}

	bool member = false;
	uint8_t quals = qualifiers ( member );

	at ( symbol ).quals = quals;

	if ( !consume ( '@' ) ) {

		int32_t target = fully_qualified_type_name ( );

		at ( symbol ).b = target;

	}

	return error ? -1 : symbol;

}

int32_t demangle::microsoft::parser::vcall_thunk ( ) {

	int32_t symbol = make ( kind::function_symbol );
	int32_t identifier = make ( kind::vcall_thunk_identifier );
	int32_t signature = make ( kind::thunk_signature );

	at ( signature ).function = FC_NO_PARAMETERS;
	at ( symbol ).b = signature;

	int32_t name = name_scope_chain ( identifier );

	at ( symbol ).a = name;

	if ( !error )
		error = !consume ( "$B" );

	if ( !error )
		at ( identifier ).numbers [ 0 ] = static_cast < int64_t > ( unsigned_number ( ) );

	if ( !error )
		error = !consume ( 'A' );

	if ( !error ) {

		uint8_t convention = calling ( );

		at ( signature ).call = convention;

	}

	return error ? -1 : symbol;

}

int32_t demangle::microsoft::parser::static_guard ( bool thread ) {

	int32_t identifier = make ( kind::static_guard_identifier );

	at ( identifier ).flag = thread;

	int32_t name = name_scope_chain ( identifier );

	if ( error )
		return -1;

	int32_t symbol = make ( kind::static_guard_variable );

	at ( symbol ).a = name;

	if ( consume ( "4IA" ) )
		at ( symbol ).flag = false;
	else if ( consume ( '5' ) )
		at ( symbol ).flag = true;
	else {

		error = true;

		return -1;

	}

	if ( !empty ( ) ) {

		uint64_t index = unsigned_number ( );

		at ( identifier ).numbers [ 0 ] = static_cast < uint32_t > ( index );

	}

	return error ? -1 : symbol;

}

int32_t demangle::microsoft::parser::untyped_variable ( const char* text ) {

	int32_t identifier = make ( kind::named_identifier );

	at ( identifier ).name = { text, length_of ( text ) };

	int32_t name = name_scope_chain ( identifier );
	int32_t symbol = make ( kind::variable_symbol );

	at ( symbol ).a = name;

	if ( !error && consume ( '8' ) )
		return symbol;

	error = true;

	return -1;

}

int32_t demangle::microsoft::parser::base_class_descriptor ( ) {

	int32_t identifier = make ( kind::base_class_descriptor );
	uint64_t nv = unsigned_number ( );
	int64_t vbptr = signed_number ( );
	uint64_t vbtable = unsigned_number ( );
	uint64_t flags = unsigned_number ( );

	if ( error )
		return -1;

	node& item = at ( identifier );

	item.numbers [ 0 ] = static_cast < uint32_t > ( nv );
	item.numbers [ 1 ] = static_cast < int32_t > ( vbptr );
	item.numbers [ 2 ] = static_cast < uint32_t > ( vbtable );
	item.numbers [ 3 ] = static_cast < uint32_t > ( flags );

	int32_t symbol = make ( kind::variable_symbol );
	int32_t name = name_scope_chain ( identifier );

	at ( symbol ).a = name;
	consume ( '8' );

	return error ? -1 : symbol;

}

int32_t demangle::microsoft::parser::init_fini ( bool destructor ) {

	int32_t identifier = make ( kind::dynamic_structor_identifier );

	at ( identifier ).flag = destructor;

	bool static_member = consume ( '?' );
	int32_t symbol = declarator ( );

	if ( error || symbol < 0 )
		return -1;

	int32_t function = -1;

	if ( at ( symbol ).type == kind::variable_symbol ) {

		at ( identifier ).a = symbol;

		int32_t count = static_member ? 2 : 1;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( !consume ( '@' ) ) {

				error = true;

				return -1;

			}

		}

		function = function_encoding ( );

		if ( function >= 0 && !error ) {

			int32_t name = synthesize_name ( identifier );

			at ( function ).a = name;

		}

	} else {

		if ( static_member ) {

			error = true;

			return -1;

		}

		function = symbol;
		at ( identifier ).b = at ( symbol ).a;

		int32_t name = synthesize_name ( identifier );

		at ( function ).a = name;

	}

	return error ? -1 : function;

}

int32_t demangle::microsoft::parser::declarator ( ) {

	int32_t name = fully_qualified_symbol_name ( );

	if ( error )
		return -1;

	int32_t symbol = encoded_symbol ( name );

	if ( error || symbol < 0 )
		return -1;

	at ( symbol ).a = name;

	int32_t last_name = last_component ( name );

	if ( last_name >= 0 && at ( last_name ).type == kind::conversion_identifier && at ( last_name ).a < 0 ) {

		error = true;

		return -1;

	}

	return symbol;

}

int32_t demangle::microsoft::parser::fully_qualified_symbol_name ( ) {

	int32_t identifier = unqualified_symbol_name ( NAMES_SIMPLE );

	if ( error )
		return -1;

	int32_t name = name_scope_chain ( identifier );

	if ( error )
		return -1;

	if ( at ( identifier ).type == kind::structor_identifier ) {

		node& qualified = at ( name );

		if ( qualified.count < 2 ) {

			error = true;

			return -1;

		}

		int32_t parent = out.arrays [ static_cast < size_t > ( qualified.list + qualified.count - 2 ) ];

		at ( identifier ).a = parent;

	}

	return name;

}

int32_t demangle::microsoft::parser::fully_qualified_type_name ( ) {

	int32_t identifier = unqualified_type_name ( true );

	if ( error )
		return -1;

	int32_t name = name_scope_chain ( identifier );

	return error ? -1 : name;

}

int32_t demangle::microsoft::parser::name_scope_chain ( int32_t identifier ) {

	int32_t begin = scratch.count ( );

	scratch.push ( identifier );

	while ( !consume ( '@' ) ) {

		if ( empty ( ) || error ) {

			error = true;

			return -1;

		}

		int32_t piece = name_scope_piece ( );

		if ( error )
			return -1;

		scratch.push ( piece );

	}

	int32_t count = scratch.count ( ) - begin;
	int32_t name = make ( kind::qualified_name );
	int32_t start = out.arrays.count ( );

	for ( int32_t i = scratch.count ( ) - 1; i >= begin; i-- )
		out.arrays.push ( scratch [ static_cast < size_t > ( i ) ] );

	scratch.resize ( static_cast < size_t > ( begin ) );
	at ( name ).list = start;
	at ( name ).count = count;

	return name;

}

int32_t demangle::microsoft::parser::name_scope_piece ( ) {

	if ( starts_digit ( ) )
		return backref_name ( );

	if ( starts ( "?$" ) )
		return template_instantiation ( NAMES_TEMPLATE );

	if ( starts ( "?A" ) )
		return anonymous_namespace ( );

	if ( local_scope_pattern ( ) )
		return locally_scoped_piece ( );

	return simple_name ( true );

}

int32_t demangle::microsoft::parser::backref_name ( ) {

	int32_t index = front ( ) - '0';

	if ( index >= refs.name_count ) {

		error = true;

		return -1;

	}

	first++;

	return refs.names [ index ];

}

int32_t demangle::microsoft::parser::template_instantiation ( uint8_t behavior ) {

	if ( !enter ( ) )
		return -1;

	consume ( "?$" );

	backrefs outer = refs;

	refs = backrefs ( );

	int32_t identifier = unqualified_symbol_name ( NAMES_SIMPLE );

	if ( !error ) {

		int32_t params = template_parameters ( );

		if ( !error )
			at ( identifier ).params = params;

	}

	refs = outer;
	leave ( );

	if ( error )
		return -1;

	if ( behavior & NAMES_TEMPLATE ) {

		kind type = at ( identifier ).type;

		if ( type == kind::conversion_identifier || type == kind::structor_identifier ) {

			error = true;

			return -1;

		}

		memorize_identifier ( identifier );

	}

	return identifier;

}

int32_t demangle::microsoft::parser::unqualified_symbol_name ( uint8_t behavior ) {

	if ( starts_digit ( ) )
		return backref_name ( );

	if ( starts ( "?$" ) )
		return template_instantiation ( behavior );

	if ( starts ( "?" ) )
		return identifier_code ( );

	return simple_name ( ( behavior & NAMES_SIMPLE ) != 0 );

}

int32_t demangle::microsoft::parser::unqualified_type_name ( bool memorize ) {

	if ( starts_digit ( ) )
		return backref_name ( );

	if ( starts ( "?$" ) )
		return template_instantiation ( NAMES_TEMPLATE );

	return simple_name ( memorize );

}

int32_t demangle::microsoft::parser::simple_name ( bool memorize ) {

	slice text = simple_string ( memorize );

	if ( error )
		return -1;

	int32_t identifier = make ( kind::named_identifier );

	at ( identifier ).name = text;

	return identifier;

}

demangle::slice demangle::microsoft::parser::simple_string ( bool memorize ) {

	for ( const char* at_sign = first; at_sign < last; at_sign++ ) {

		if ( *at_sign != '@' )
			continue;

		if ( at_sign == first )
			break;

		slice text = { first, static_cast < int32_t > ( at_sign - first ) };

		first = at_sign + 1;

		if ( memorize )
			memorize_string ( text );

		return text;

	}

	error = true;

	return { };

}

int32_t demangle::microsoft::parser::anonymous_namespace ( ) {

	consume ( "?A" );

	int32_t identifier = make ( kind::named_identifier );

	at ( identifier ).name = { "`anonymous namespace'", 21 };

	const char* at_sign = first;

	while ( at_sign < last && *at_sign != '@' )
		at_sign++;

	if ( at_sign >= last ) {

		error = true;

		return -1;

	}

	memorize_string ( { first, static_cast < int32_t > ( at_sign - first ) } );
	first = at_sign + 1;

	return identifier;

}

bool demangle::microsoft::parser::local_scope_pattern ( ) const {

	if ( front ( ) != '?' )
		return false;

	const char* start = first + 1;
	const char* end = start;

	while ( end < last && *end != '?' )
		end++;

	if ( end >= last )
		return false;

	int32_t length = static_cast < int32_t > ( end - start );

	if ( length == 0 )
		return false;

	if ( length == 1 )
		return start [ 0 ] == '@' || is_digit ( start [ 0 ] );

	if ( start [ length - 1 ] != '@' )
		return false;

	length--;

	if ( start [ 0 ] < 'B' || start [ 0 ] > 'P' )
		return false;

	for ( int32_t i = 1; i < length; i++ ) {

		if ( start [ i ] < 'A' || start [ i ] > 'P' )
			return false;

	}

	return true;

}

int32_t demangle::microsoft::parser::locally_scoped_piece ( ) {

	int32_t identifier = make ( kind::named_identifier );

	consume ( '?' );

	uint64_t value = 0;
	bool negative = false;

	number ( value, negative );
	consume ( '?' );

	if ( error )
		return -1;

	int32_t scope = parse_symbol ( );

	if ( error || scope < 0 )
		return -1;

	output text;
	printer writer ( out, text );

	text.add ( '`' );
	writer.emit ( scope, OUT_DEFAULT );
	text.add ( "'::`" );
	text.number ( value );
	text.add ( '\'' );

	if ( !writer.good ( ) || text.full ( ) ) {

		error = true;

		return -1;

	}

	slice name = store ( text );

	at ( identifier ).name = name;

	return identifier;

}

int32_t demangle::microsoft::parser::identifier_code ( ) {

	consume ( '?' );

	if ( empty ( ) ) {

		error = true;

		return -1;

	}

	if ( consume ( "__" ) )
		return identifier_code ( GROUP_DOUBLE_UNDER );

	if ( consume ( '_' ) )
		return identifier_code ( GROUP_UNDER );

	return identifier_code ( GROUP_BASIC );

}

int32_t demangle::microsoft::parser::identifier_code ( identifier_group group ) {

	if ( empty ( ) ) {

		error = true;

		return -1;

	}

	char c = front ( );

	first++;

	if ( group == GROUP_BASIC ) {

		if ( c == '0' || c == '1' ) {

			int32_t identifier = make ( kind::structor_identifier );

			at ( identifier ).flag = c == '1';

			return identifier;

		}

		if ( c == 'B' )
			return make ( kind::conversion_identifier );

	}

	if ( group == GROUP_DOUBLE_UNDER && c == 'K' ) {

		int32_t identifier = make ( kind::literal_operator_identifier );
		slice text = simple_string ( false );

		at ( identifier ).name = text;

		return identifier;

	}

	if ( !is_digit ( c ) && !( c >= 'A' && c <= 'Z' ) ) {

		error = true;

		return -1;

	}

	const char* text = nullptr;
	int32_t index = is_digit ( c ) ? c - '0' : c - 'A' + 10;

	if ( group == GROUP_BASIC )
		text = basic_codes [ index ];
	else if ( group == GROUP_UNDER )
		text = under_codes [ index ];
	else
		text = double_under_codes [ index ];

	int32_t identifier = make ( kind::intrinsic_identifier );

	if ( text )
		at ( identifier ).name = { text, length_of ( text ) };

	return identifier;

}

void demangle::microsoft::parser::memorize_string ( slice text ) {

	if ( refs.name_count >= backrefs::max )
		return;

	for ( int32_t i = 0; i < refs.name_count; i++ ) {

		slice known = at ( refs.names [ i ] ).name;

		if ( known.length != text.length )
			continue;

		bool equal = true;

		for ( int32_t k = 0; k < text.length && equal; k++ )
			equal = known.text [ k ] == text.text [ k ];

		if ( equal )
			return;

	}

	int32_t identifier = make ( kind::named_identifier );

	at ( identifier ).name = text;
	refs.names [ refs.name_count++ ] = identifier;

}

void demangle::microsoft::parser::memorize_identifier ( int32_t identifier ) {

	output text;
	printer writer ( out, text );

	writer.emit ( identifier, OUT_DEFAULT );

	if ( !writer.good ( ) || text.full ( ) ) {

		error = true;

		return;

	}

	memorize_string ( store ( text ) );

}

bool demangle::microsoft::parser::number ( uint64_t& value, bool& negative ) {

	negative = consume ( '?' );
	value = 0;

	if ( starts_digit ( ) ) {

		value = static_cast < uint64_t > ( front ( ) - '0' ) + 1;
		first++;

		return true;

	}

	for ( const char* at_sign = first; at_sign < last; at_sign++ ) {

		char c = *at_sign;

		if ( c == '@' ) {

			first = at_sign + 1;

			return true;

		}

		if ( c >= 'A' && c <= 'P' ) {

			value = ( value << 4 ) + static_cast < uint64_t > ( c - 'A' );

			continue;

		}

		break;

	}

	error = true;
	value = 0;
	negative = false;

	return false;

}

uint64_t demangle::microsoft::parser::unsigned_number ( ) {

	uint64_t value = 0;
	bool negative = false;

	number ( value, negative );

	if ( negative )
		error = true;

	return value;

}

int64_t demangle::microsoft::parser::signed_number ( ) {

	uint64_t value = 0;
	bool negative = false;

	number ( value, negative );

	if ( value > 0x7FFFFFFFFFFFFFFFull )
		error = true;

	int64_t result = static_cast < int64_t > ( value );

	return negative ? -result : result;

}

int32_t demangle::microsoft::parser::encoded_symbol ( int32_t name ) {

	if ( empty ( ) ) {

		error = true;

		return -1;

	}

	char c = front ( );

	if ( c >= '0' && c <= '4' ) {

		first++;

		uint8_t storage = static_cast < uint8_t > ( SC_PRIVATE_STATIC + ( c - '0' ) );

		return variable_encoding ( storage );

	}

	int32_t function = function_encoding ( );

	if ( error || function < 0 )
		return -1;

	int32_t last_name = last_component ( name );

	if ( last_name >= 0 && at ( last_name ).type == kind::conversion_identifier ) {

		int32_t result_type = at ( at ( function ).b ).a;

		at ( last_name ).a = result_type;

	}

	return function;

}

int32_t demangle::microsoft::parser::variable_encoding ( uint8_t storage ) {

	int32_t symbol = make ( kind::variable_symbol );
	int32_t type = parse_type ( MODE_DROP );

	at ( symbol ).b = type;
	at ( symbol ).sub = storage;

	if ( error || type < 0 )
		return -1;

	if ( at ( type ).type == kind::pointer_type ) {

		uint8_t ext = pointer_ext_qualifiers ( );

		at ( type ).quals |= ext;

		bool member = false;
		uint8_t child = qualifiers ( member );

		if ( at ( type ).b >= 0 )
			fully_qualified_type_name ( );

		int32_t pointee = at ( type ).a;

		if ( pointee >= 0 )
			at ( pointee ).quals |= child;

	} else {

		bool member = false;
		uint8_t quals = qualifiers ( member );

		at ( type ).quals = quals;

	}

	return error ? -1 : symbol;

}

int32_t demangle::microsoft::parser::function_encoding ( ) {

	uint16_t extra = FC_NONE;

	if ( consume ( "$$J0" ) )
		extra = FC_EXTERN_C;

	if ( !consume ( "$$F" ) )
		consume ( "$$H" );

	if ( empty ( ) ) {

		error = true;

		return -1;

	}

	uint16_t function_class = static_cast < uint16_t > ( function_class_code ( ) | extra );

	if ( error )
		return -1;

	int32_t thunk = -1;

	if ( function_class & FC_STATIC_ADJUST ) {

		thunk = make ( kind::thunk_signature );

		int64_t offset = signed_number ( );

		at ( thunk ).numbers [ 0 ] = static_cast < uint32_t > ( offset );

	} else if ( function_class & FC_VIRTUAL_ADJUST ) {

		thunk = make ( kind::thunk_signature );

		if ( function_class & FC_VIRTUAL_ADJUST_EX ) {

			int64_t vbptr = signed_number ( );
			int64_t vboffset = signed_number ( );

			at ( thunk ).numbers [ 1 ] = static_cast < int32_t > ( vbptr );
			at ( thunk ).numbers [ 2 ] = static_cast < int32_t > ( vboffset );

		}

		int64_t vtordisp = signed_number ( );
		int64_t offset = signed_number ( );

		at ( thunk ).numbers [ 3 ] = static_cast < int32_t > ( vtordisp );
		at ( thunk ).numbers [ 0 ] = static_cast < uint32_t > ( offset );

	}

	int32_t signature = -1;

	if ( function_class & FC_NO_PARAMETERS )
		signature = make ( kind::function_signature );
	else
		signature = function_type ( !( function_class & ( FC_GLOBAL | FC_STATIC ) ) );

	if ( error || signature < 0 )
		return -1;

	if ( thunk >= 0 ) {

		node copy = at ( signature );
		node& target = at ( thunk );

		copy.type = kind::thunk_signature;

		for ( int32_t i = 0; i < 4; i++ )
			copy.numbers [ i ] = target.numbers [ i ];

		target = copy;
		signature = thunk;

	}

	at ( signature ).function = function_class;

	int32_t symbol = make ( kind::function_symbol );

	at ( symbol ).b = signature;

	return symbol;

}

uint16_t demangle::microsoft::parser::function_class_code ( ) {

	char c = front ( );

	first++;

	switch ( c ) {

		case '9':
			return FC_EXTERN_C | FC_NO_PARAMETERS;

		case 'A':
			return FC_PRIVATE;

		case 'B':
			return FC_PRIVATE | FC_FAR;

		case 'C':
			return FC_PRIVATE | FC_STATIC;

		case 'D':
			return FC_PRIVATE | FC_STATIC | FC_FAR;

		case 'E':
			return FC_PRIVATE | FC_VIRTUAL;

		case 'F':
			return FC_PRIVATE | FC_VIRTUAL | FC_FAR;

		case 'G':
			return FC_PRIVATE | FC_STATIC_ADJUST;

		case 'H':
			return FC_PRIVATE | FC_STATIC_ADJUST | FC_FAR;

		case 'I':
			return FC_PROTECTED;

		case 'J':
			return FC_PROTECTED | FC_FAR;

		case 'K':
			return FC_PROTECTED | FC_STATIC;

		case 'L':
			return FC_PROTECTED | FC_STATIC | FC_FAR;

		case 'M':
			return FC_PROTECTED | FC_VIRTUAL;

		case 'N':
			return FC_PROTECTED | FC_VIRTUAL | FC_FAR;

		case 'O':
			return FC_PROTECTED | FC_VIRTUAL | FC_STATIC_ADJUST;

		case 'P':
			return FC_PROTECTED | FC_VIRTUAL | FC_STATIC_ADJUST | FC_FAR;

		case 'Q':
			return FC_PUBLIC;

		case 'R':
			return FC_PUBLIC | FC_FAR;

		case 'S':
			return FC_PUBLIC | FC_STATIC;

		case 'T':
			return FC_PUBLIC | FC_STATIC | FC_FAR;

		case 'U':
			return FC_PUBLIC | FC_VIRTUAL;

		case 'V':
			return FC_PUBLIC | FC_VIRTUAL | FC_FAR;

		case 'W':
			return FC_PUBLIC | FC_VIRTUAL | FC_STATIC_ADJUST;

		case 'X':
			return FC_PUBLIC | FC_VIRTUAL | FC_STATIC_ADJUST | FC_FAR;

		case 'Y':
			return FC_GLOBAL;

		case 'Z':
			return FC_GLOBAL | FC_FAR;

		case '$': {

			uint16_t flag = FC_VIRTUAL_ADJUST;

			if ( consume ( 'R' ) )
				flag |= FC_VIRTUAL_ADJUST_EX;

			if ( empty ( ) )
				break;

			char code = front ( );

			first++;

			switch ( code ) {

				case '0':
					return FC_PRIVATE | FC_VIRTUAL | flag;

				case '1':
					return FC_PRIVATE | FC_VIRTUAL | flag | FC_FAR;

				case '2':
					return FC_PROTECTED | FC_VIRTUAL | flag;

				case '3':
					return FC_PROTECTED | FC_VIRTUAL | flag | FC_FAR;

				case '4':
					return FC_PUBLIC | FC_VIRTUAL | flag;

				case '5':
					return FC_PUBLIC | FC_VIRTUAL | flag | FC_FAR;

				default:
					break;

			}

			break;

		}

		default:
			break;

	}

	error = true;

	return FC_PUBLIC;

}

int32_t demangle::microsoft::parser::function_type ( bool this_quals ) {

	if ( !enter ( ) )
		return -1;

	int32_t signature = make ( kind::function_signature );

	if ( this_quals ) {

		uint8_t quals = pointer_ext_qualifiers ( );

		if ( starts ( "$A" ) || starts ( "$B" ) || starts ( "$C" ) )
			skip ( 2 );

		uint8_t reference = function_ref_qualifier ( );
		bool member = false;

		quals |= qualifiers ( member );
		at ( signature ).quals = quals;
		at ( signature ).reference = reference;

	}

	uint8_t convention = calling ( );

	at ( signature ).call = convention;

	if ( !consume ( '@' ) ) {

		int32_t result_type = parse_type ( MODE_RESULT );

		at ( signature ).a = result_type;

	}

	bool variadic = false;
	int32_t params = error ? -1 : function_parameters ( variadic );
	bool is_noexcept = error ? false : throw_spec ( );

	at ( signature ).params = params;
	at ( signature ).variadic = variadic;
	at ( signature ).flag = is_noexcept;
	leave ( );

	return error ? -1 : signature;

}

uint8_t demangle::microsoft::parser::pointer_ext_qualifiers ( ) {

	uint8_t quals = QUAL_NONE;

	if ( consume ( 'E' ) )
		quals |= QUAL_POINTER64;

	if ( consume ( 'I' ) )
		quals |= QUAL_RESTRICT;

	if ( consume ( 'F' ) )
		quals |= QUAL_UNALIGNED;

	return quals;

}

uint8_t demangle::microsoft::parser::function_ref_qualifier ( ) {

	if ( consume ( 'G' ) )
		return REF_LVALUE;

	if ( consume ( 'H' ) )
		return REF_RVALUE;

	return REF_NONE;

}

uint8_t demangle::microsoft::parser::qualifiers ( bool& member ) {

	member = false;

	if ( empty ( ) ) {

		error = true;

		return QUAL_NONE;

	}

	char c = front ( );

	first++;

	switch ( c ) {

		case 'Q':
			member = true;
			return QUAL_NONE;

		case 'R':
			member = true;
			return QUAL_CONST;

		case 'S':
			member = true;
			return QUAL_VOLATILE;

		case 'T':
			member = true;
			return QUAL_CONST | QUAL_VOLATILE;

		case 'A':
			return QUAL_NONE;

		case 'B':
			return QUAL_CONST;

		case 'C':
			return QUAL_VOLATILE;

		case 'D':
			return QUAL_CONST | QUAL_VOLATILE;

		default:
			break;

	}

	error = true;

	return QUAL_NONE;

}

uint8_t demangle::microsoft::parser::calling ( ) {

	if ( empty ( ) ) {

		error = true;

		return CC_NONE;

	}

	char c = front ( );

	first++;

	switch ( c ) {

		case 'A':
		case 'B':
			return CC_CDECL;

		case 'C':
		case 'D':
			return CC_PASCAL;

		case 'E':
		case 'F':
			return CC_THISCALL;

		case 'G':
		case 'H':
			return CC_STDCALL;

		case 'I':
		case 'J':
			return CC_FASTCALL;

		case 'M':
		case 'N':
			return CC_CLRCALL;

		case 'O':
		case 'P':
			return CC_EABI;

		case 'Q':
			return CC_VECTORCALL;

		case 'S':
			return CC_SWIFT;

		case 'W':
			return CC_SWIFT_ASYNC;

		default:
			return CC_NONE;

	}

}

bool demangle::microsoft::parser::throw_spec ( ) {

	if ( consume ( "_E" ) )
		return true;

	if ( consume ( 'Z' ) )
		return false;

	error = true;

	return false;

}

int32_t demangle::microsoft::parser::function_parameters ( bool& variadic ) {

	if ( consume ( 'X' ) )
		return -1;

	int32_t begin = scratch.count ( );

	while ( !error && !starts ( "@" ) && !starts ( "Z" ) ) {

		if ( starts_digit ( ) ) {

			int32_t index = front ( ) - '0';

			if ( index >= refs.param_count ) {

				error = true;

				return -1;

			}

			first++;
			scratch.push ( refs.params [ index ] );

			continue;

		}

		int32_t before = left ( );
		int32_t type = parse_type ( MODE_DROP );

		if ( type < 0 || error )
			return -1;

		scratch.push ( type );

		if ( refs.param_count <= 9 && before - left ( ) > 1 )
			refs.params [ refs.param_count++ ] = type;

	}

	if ( error )
		return -1;

	int32_t params = pop_array ( begin );

	if ( consume ( '@' ) )
		return params;

	if ( consume ( 'Z' ) ) {

		variadic = true;

		return params;

	}

	error = true;

	return -1;

}

int32_t demangle::microsoft::parser::template_parameters ( ) {

	if ( !enter ( ) )
		return -1;

	int32_t begin = scratch.count ( );

	while ( !starts ( "@" ) ) {

		if ( consume ( "$S" ) || consume ( "$$V" ) || consume ( "$$$V" ) || consume ( "$$Z" ) )
			continue;

		int32_t param = template_parameter ( );

		if ( error ) {

			leave ( );

			return -1;

		}

		scratch.push ( param );

	}

	consume ( '@' );
	leave ( );

	return pop_array ( begin );

}

int32_t demangle::microsoft::parser::template_parameter ( ) {

	bool auto_nttp = consume ( "$M" );

	if ( auto_nttp ) {

		parse_type ( MODE_DROP );

		if ( error )
			return -1;

	}

	if ( consume ( "$$Y" ) )
		return fully_qualified_type_name ( );

	if ( consume ( "$$B" ) )
		return parse_type ( MODE_DROP );

	if ( consume ( "$$C" ) )
		return parse_type ( MODE_MANGLE );

	auto prefixed = [ & ] ( const char* full, const char* bare ) -> bool {

		return starts ( auto_nttp ? bare : full );

	};

	if ( prefixed ( "$1", "1" ) || prefixed ( "$H", "H" ) || prefixed ( "$I", "I" ) || prefixed ( "$J", "J" ) ) {

		int32_t reference = make ( kind::parameter_reference );

		at ( reference ).flag = true;

		if ( !auto_nttp )
			first++;

		char inheritance = front ( );

		first++;

		int32_t symbol = -1;

		if ( starts ( "?" ) ) {

			symbol = parse_symbol ( );

			if ( error || symbol < 0 || at ( symbol ).a < 0 ) {

				error = true;

				return -1;

			}

			int32_t last_name = last_component ( at ( symbol ).a );

			if ( last_name >= 0 )
				memorize_identifier ( last_name );

		}

		int32_t offsets = inheritance == 'J' ? 3 : ( inheritance == 'I' ? 2 : ( inheritance == 'H' ? 1 : 0 ) );

		for ( int32_t i = 0; i < offsets; i++ ) {

			int64_t value = signed_number ( );
			node& item = at ( reference );

			item.numbers [ item.count++ ] = value;

		}

		at ( reference ).sub = AFFINITY_POINTER;
		at ( reference ).a = symbol;

		return error ? -1 : reference;

	}

	if ( starts ( "$E?" ) ) {

		consume ( "$E" );

		int32_t reference = make ( kind::parameter_reference );
		int32_t symbol = parse_symbol ( );

		at ( reference ).a = symbol;
		at ( reference ).sub = AFFINITY_REFERENCE;

		return error ? -1 : reference;

	}

	if ( prefixed ( "$F", "F" ) || prefixed ( "$G", "G" ) ) {

		int32_t reference = make ( kind::parameter_reference );

		if ( !auto_nttp )
			first++;

		char inheritance = front ( );

		first++;

		int32_t offsets = inheritance == 'G' ? 3 : 2;

		for ( int32_t i = 0; i < offsets; i++ ) {

			int64_t value = signed_number ( );
			node& item = at ( reference );

			item.numbers [ item.count++ ] = value;

		}

		at ( reference ).flag = true;

		return error ? -1 : reference;

	}

	if ( consume ( "$0" ) || ( auto_nttp && consume ( '0' ) ) ) {

		uint64_t value = 0;
		bool negative = false;

		number ( value, negative );

		int32_t literal = make ( kind::integer_literal );

		at ( literal ).numbers [ 0 ] = static_cast < int64_t > ( value );
		at ( literal ).flag = negative;

		return error ? -1 : literal;

	}

	return parse_type ( MODE_DROP );

}

int32_t demangle::microsoft::parser::parse_type ( uint8_t mode ) {

	if ( !enter ( ) )
		return -1;

	int32_t result = parse_type_body ( mode );

	leave ( );

	return error ? -1 : result;

}

int32_t demangle::microsoft::parser::parse_type_body ( uint8_t mode ) {

	uint8_t quals = QUAL_NONE;
	bool member = false;

	if ( mode == MODE_MANGLE )
		quals = qualifiers ( member );
	else if ( mode == MODE_RESULT && consume ( '?' ) )
		quals = qualifiers ( member );

	if ( empty ( ) ) {

		error = true;

		return -1;

	}

	int32_t type = -1;
	char c = front ( );

	if ( c == 'T' || c == 'U' || c == 'V' || c == 'W' )
		type = class_type ( );
	else if ( starts ( "$$Q" ) || c == 'A' || c == 'P' || c == 'Q' || c == 'R' || c == 'S' ) {

		bool failed = false;

		if ( is_member_pointer ( failed ) )
			type = member_pointer_type ( );
		else if ( !failed )
			type = pointer_type ( );
		else {

			error = true;

			return -1;

		}

	} else if ( c == 'Y' )
		type = array_type ( );
	else if ( starts ( "$$A8@@" ) ) {

		consume ( "$$A8@@" );
		type = function_type ( true );

	} else if ( starts ( "$$A6" ) ) {

		consume ( "$$A6" );
		type = function_type ( false );

	} else if ( c == '?' )
		type = custom_type ( );
	else
		type = primitive_type ( );

	if ( type < 0 || error )
		return type;

	at ( type ).quals |= quals;

	return type;

}

bool demangle::microsoft::parser::is_member_pointer ( bool& failed ) const {

	failed = false;

	char c = front ( );
	const char* at_char = first + 1;

	if ( c == '$' || c == 'A' )
		return false;

	if ( at_char < last && is_digit ( *at_char ) ) {

		if ( *at_char != '6' && *at_char != '8' ) {

			failed = true;

			return false;

		}

		return *at_char == '8';

	}

	if ( at_char < last && *at_char == 'E' )
		at_char++;

	if ( at_char < last && *at_char == 'I' )
		at_char++;

	if ( at_char < last && *at_char == 'F' )
		at_char++;

	if ( at_char >= last ) {

		failed = true;

		return false;

	}

	switch ( *at_char ) {

		case 'A':
		case 'B':
		case 'C':
		case 'D':
			return false;

		case 'Q':
		case 'R':
		case 'S':
		case 'T':
			return true;

		default:
			failed = true;
			return false;

	}

}

void demangle::microsoft::parser::pointer_cv ( uint8_t& quals, uint8_t& affinity_out ) {

	quals = QUAL_NONE;

	if ( consume ( "$$Q" ) ) {

		affinity_out = AFFINITY_RVALUE;

		return;

	}

	char c = front ( );

	first++;
	affinity_out = AFFINITY_POINTER;

	switch ( c ) {

		case 'A':
			affinity_out = AFFINITY_REFERENCE;
			break;

		case 'Q':
			quals = QUAL_CONST;
			break;

		case 'R':
			quals = QUAL_VOLATILE;
			break;

		case 'S':
			quals = QUAL_CONST | QUAL_VOLATILE;
			break;

		default:
			break;

	}

}

int32_t demangle::microsoft::parser::pointer_type ( ) {

	int32_t pointer = make ( kind::pointer_type );
	uint8_t quals = 0;
	uint8_t affinity_value = 0;

	pointer_cv ( quals, affinity_value );
	at ( pointer ).quals = quals;
	at ( pointer ).sub = affinity_value;

	if ( consume ( '6' ) ) {

		int32_t pointee = function_type ( false );

		at ( pointer ).a = pointee;

		return error ? -1 : pointer;

	}

	uint8_t ext = pointer_ext_qualifiers ( );

	at ( pointer ).quals |= ext;

	int32_t pointee = parse_type ( MODE_MANGLE );

	at ( pointer ).a = pointee;

	return error ? -1 : pointer;

}

int32_t demangle::microsoft::parser::member_pointer_type ( ) {

	int32_t pointer = make ( kind::pointer_type );
	uint8_t quals = 0;
	uint8_t affinity_value = 0;

	pointer_cv ( quals, affinity_value );

	uint8_t ext = pointer_ext_qualifiers ( );

	at ( pointer ).quals = static_cast < uint8_t > ( quals | ext );
	at ( pointer ).sub = affinity_value;

	if ( consume ( '8' ) ) {

		int32_t parent = fully_qualified_type_name ( );

		at ( pointer ).b = parent;

		int32_t pointee = error ? -1 : function_type ( true );

		at ( pointer ).a = pointee;

	} else {

		bool member = false;
		uint8_t pointee_quals = qualifiers ( member );
		int32_t parent = error ? -1 : fully_qualified_type_name ( );

		at ( pointer ).b = parent;

		int32_t pointee = error ? -1 : parse_type ( MODE_DROP );

		at ( pointer ).a = pointee;

		if ( pointee >= 0 )
			at ( pointee ).quals = pointee_quals;

	}

	return error ? -1 : pointer;

}

int32_t demangle::microsoft::parser::class_type ( ) {

	char c = front ( );

	first++;

	uint8_t tag = TAG_CLASS;

	switch ( c ) {

		case 'T':
			tag = TAG_UNION;
			break;

		case 'U':
			tag = TAG_STRUCT;
			break;

		case 'V':
			tag = TAG_CLASS;
			break;

		default:
			if ( !consume ( '4' ) ) {

				error = true;

				return -1;

			}

			tag = TAG_ENUM;
			break;

	}

	int32_t type = make ( kind::tag_type );

	at ( type ).sub = tag;

	int32_t name = fully_qualified_type_name ( );

	at ( type ).a = name;

	return error ? -1 : type;

}

int32_t demangle::microsoft::parser::array_type ( ) {

	first++;

	uint64_t rank = 0;
	bool negative = false;

	number ( rank, negative );

	if ( error || negative || rank == 0 || rank > static_cast < uint64_t > ( left ( ) ) ) {

		error = true;

		return -1;

	}

	int32_t type = make ( kind::array_type );
	int32_t begin = scratch.count ( );

	for ( uint64_t i = 0; i < rank; i++ ) {

		uint64_t dimension = 0;

		number ( dimension, negative );

		if ( error || negative ) {

			error = true;

			return -1;

		}

		int32_t literal = make ( kind::integer_literal );

		at ( literal ).numbers [ 0 ] = static_cast < int64_t > ( dimension );
		scratch.push ( literal );

	}

	int32_t dimensions = pop_array ( begin );

	at ( type ).a = dimensions;

	if ( consume ( "$$C" ) ) {

		bool member = false;
		uint8_t quals = qualifiers ( member );

		if ( member ) {

			error = true;

			return -1;

		}

		at ( type ).quals = quals;

	}

	int32_t element = parse_type ( MODE_DROP );

	at ( type ).b = element;

	return error ? -1 : type;

}

int32_t demangle::microsoft::parser::custom_type ( ) {

	first++;

	int32_t type = make ( kind::custom_type );
	int32_t identifier = unqualified_type_name ( true );

	at ( type ).a = identifier;

	if ( !consume ( '@' ) )
		error = true;

	return error ? -1 : type;

}

int32_t demangle::microsoft::parser::primitive ( const char* text ) {

	int32_t type = make ( kind::primitive_type );

	at ( type ).name = { text, length_of ( text ) };

	return type;

}

int32_t demangle::microsoft::parser::primitive_type ( ) {

	if ( consume ( "$$T" ) )
		return primitive ( "std::nullptr_t" );

	char c = front ( );

	first++;

	switch ( c ) {

		case 'X':
			return primitive ( "void" );

		case 'D':
			return primitive ( "char" );

		case 'C':
			return primitive ( "signed char" );

		case 'E':
			return primitive ( "unsigned char" );

		case 'F':
			return primitive ( "short" );

		case 'G':
			return primitive ( "unsigned short" );

		case 'H':
			return primitive ( "int" );

		case 'I':
			return primitive ( "unsigned int" );

		case 'J':
			return primitive ( "long" );

		case 'K':
			return primitive ( "unsigned long" );

		case 'M':
			return primitive ( "float" );

		case 'N':
			return primitive ( "double" );

		case 'O':
			return primitive ( "long double" );

		case '_': {

			if ( empty ( ) )
				break;

			char code = front ( );

			first++;

			switch ( code ) {

				case 'N':
					return primitive ( "bool" );

				case 'J':
					return primitive ( "__int64" );

				case 'K':
					return primitive ( "unsigned __int64" );

				case 'W':
					return primitive ( "wchar_t" );

				case 'Q':
					return primitive ( "char8_t" );

				case 'S':
					return primitive ( "char16_t" );

				case 'U':
					return primitive ( "char32_t" );

				default:
					break;

			}

			break;

		}

		default:
			break;

	}

	error = true;

	return -1;

}

int32_t demangle::microsoft::parser::synthesize_name ( int32_t identifier ) {

	int32_t name = make ( kind::qualified_name );
	int32_t start = out.arrays.count ( );

	out.arrays.push ( identifier );
	at ( name ).list = start;
	at ( name ).count = 1;

	return name;

}

int32_t demangle::microsoft::parser::synthesize_name ( const char* text ) {

	int32_t identifier = make ( kind::named_identifier );

	at ( identifier ).name = { text, length_of ( text ) };

	return synthesize_name ( identifier );

}

int32_t demangle::microsoft::parser::synthesize_variable ( int32_t type, const char* text ) {

	int32_t symbol = make ( kind::variable_symbol );
	int32_t name = synthesize_name ( text );

	at ( symbol ).b = type;
	at ( symbol ).a = name;

	return symbol;

}
