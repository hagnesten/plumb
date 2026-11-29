#include "demangle/itanium/printer/printer.h"

const char* const demangle::itanium::special_long [ 6 ] = { "allocator", "basic_string", "basic_string", "basic_istream", "basic_ostream", "basic_iostream" };

const char* const demangle::itanium::special_short [ 6 ] = { "allocator", "basic_string", "string", "istream", "ostream", "iostream" };

uint64_t demangle::itanium::hex_bits ( const char* text, int32_t count ) {

	uint64_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		char c = text [ i ];
		uint64_t digit = c >= '0' && c <= '9' ? static_cast < uint64_t > ( c - '0' ) : static_cast < uint64_t > ( c - 'a' + 10 );

		value = ( value << 4 ) | digit;

	}

	return value;

}

void demangle::itanium::hex_digits ( demangle::output& out, uint64_t bits, int32_t digits ) {

	char buffer [ 20 ];
	int32_t count = 0;

	for ( int32_t i = digits - 1; i >= 0; i-- ) {

		uint32_t nibble = static_cast < uint32_t > ( ( bits >> ( i * 4 ) ) & 0xF );

		buffer [ count++ ] = static_cast < char > ( nibble < 10 ? '0' + nibble : 'a' + nibble - 10 );

	}

	while ( count > 0 && buffer [ count - 1 ] == '0' )
		count--;

	if ( count ) {

		out.add ( '.' );
		out.add ( buffer, count );

	}

}

void demangle::itanium::exponent ( demangle::output& out, int64_t value ) {

	out.add ( 'p' );

	if ( value < 0 ) {

		out.add ( '-' );
		value = -value;

	} else
		out.add ( '+' );

	out.number ( static_cast < uint64_t > ( value ) );

}

void demangle::itanium::hex_double ( demangle::output& out, uint64_t bits ) {

	bool negative = ( bits >> 63 ) != 0;
	int32_t biased = static_cast < int32_t > ( ( bits >> 52 ) & 0x7FF );
	uint64_t mantissa = bits & 0xFFFFFFFFFFFFFull;

	if ( biased == 0x7FF ) {

		if ( negative )
			out.add ( '-' );

		out.add ( mantissa ? "nan" : "inf" );

		return;

	}

	if ( negative )
		out.add ( '-' );

	if ( biased == 0 && mantissa == 0 ) {

		out.add ( "0x0p+0" );

		return;

	}

	out.add ( biased == 0 ? "0x0" : "0x1" );
	hex_digits ( out, mantissa, 13 );
	exponent ( out, biased == 0 ? -1022 : biased - 1023 );

}

void demangle::itanium::hex_extended ( demangle::output& out, uint64_t high, uint64_t mantissa ) {

	bool negative = ( high >> 15 ) != 0;
	int32_t biased = static_cast < int32_t > ( high & 0x7FFF );

	if ( biased == 0x7FFF ) {

		if ( negative )
			out.add ( '-' );

		out.add ( ( mantissa << 1 ) ? "nan" : "inf" );

		return;

	}

	if ( negative )
		out.add ( '-' );

	if ( biased == 0 && mantissa == 0 ) {

		out.add ( "0x0p+0" );

		return;

	}

	uint32_t lead = static_cast < uint32_t > ( mantissa >> 60 );

	out.add ( "0x" );
	out.add ( static_cast < char > ( lead < 10 ? '0' + lead : 'a' + lead - 10 ) );
	hex_digits ( out, mantissa & 0x0FFFFFFFFFFFFFFFull, 15 );
	exponent ( out, ( biased == 0 ? 1 : biased ) - 16383 - 3 );

}

uint64_t demangle::itanium::float_to_double ( uint32_t bits ) {

	uint64_t sign = static_cast < uint64_t > ( bits >> 31 ) << 63;
	int32_t biased = static_cast < int32_t > ( ( bits >> 23 ) & 0xFF );
	uint64_t mantissa = bits & 0x7FFFFF;

	if ( biased == 0xFF )
		return sign | ( 0x7FFull << 52 ) | ( mantissa << 29 );

	if ( biased == 0 ) {

		if ( !mantissa )
			return sign;

		int32_t shift = 0;

		while ( !( mantissa & 0x800000 ) ) {

			mantissa <<= 1;
			shift++;

		}

		mantissa &= 0x7FFFFF;

		return sign | ( static_cast < uint64_t > ( 1 - 127 - shift + 1023 ) << 52 ) | ( mantissa << 29 );

	}

	return sign | ( static_cast < uint64_t > ( biased - 127 + 1023 ) << 52 ) | ( mantissa << 29 );

}

demangle::itanium::printer::printer ( tree& source_tree, output& target ) : source ( source_tree ), out ( target ) {

}

demangle::itanium::node& demangle::itanium::printer::at ( int32_t id ) {

	return source.nodes [ static_cast < size_t > ( id ) ];

}

int32_t demangle::itanium::printer::item ( int32_t list, int32_t index ) {

	return source.arrays [ static_cast < size_t > ( list + index ) ];

}

bool demangle::itanium::printer::enter ( ) {

	if ( failed )
		return false;

	if ( depth >= depth_limit || ++steps > step_limit || out.full ( ) ) {

		failed = true;

		return false;

	}

	depth++;

	return true;

}

void demangle::itanium::printer::leave ( ) {

	depth--;

}

bool demangle::itanium::printer::run ( int32_t root, bool short_form ) {

	if ( short_form )
		brief ( root );
	else
		print ( root );

	return !failed && !out.full ( );

}

void demangle::itanium::printer::brief ( int32_t id ) {

	node& item_node = at ( id );

	if ( item_node.type == kind::function_encoding ) {

		print ( item_node.b );

		return;

	}

	if ( item_node.type == kind::dot_suffix ) {

		slice suffix = item_node.text;

		brief ( item_node.a );
		out.add ( " (" );
		out.add ( suffix.text, suffix.length );
		out.add ( ')' );

		return;

	}

	if ( item_node.type == kind::special_name && at ( item_node.a ).type == kind::function_encoding ) {

		slice text = item_node.text;
		int32_t child = item_node.a;

		out.add ( text.text, text.length );
		brief ( child );

		return;

	}

	print ( id );

}

void demangle::itanium::printer::print ( int32_t id ) {

	if ( id < 0 )
		return;

	left ( id );

	if ( at ( id ).rhs != cache::no )
		right ( id );

}

void demangle::itanium::printer::operand ( int32_t id, precedence order, bool strictly ) {

	if ( id < 0 )
		return;

	bool paren = static_cast < uint32_t > ( at ( id ).order ) >= static_cast < uint32_t > ( order ) + ( strictly ? 1u : 0u );

	if ( paren )
		open ( );

	print ( id );

	if ( paren )
		close ( );

}

void demangle::itanium::printer::comma_list ( int32_t list, int32_t count ) {

	bool first_element = true;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t before = out.position ( );

		if ( !first_element )
			out.add ( ", " );

		int32_t after = out.position ( );

		operand ( item ( list, i ), precedence::comma );

		if ( after == out.position ( ) ) {

			out.rewind ( before );

			continue;

		}

		first_element = false;

	}

}

void demangle::itanium::printer::open ( char value ) {

	gt_is_gt++;
	out.add ( value );

}

void demangle::itanium::printer::close ( char value ) {

	gt_is_gt--;
	out.add ( value );

}

void demangle::itanium::printer::qualifiers ( uint8_t quals ) {

	if ( quals & QUAL_CONST )
		out.add ( " const" );

	if ( quals & QUAL_VOLATILE )
		out.add ( " volatile" );

	if ( quals & QUAL_RESTRICT )
		out.add ( " restrict" );

}

void demangle::itanium::printer::reference_qualifier ( uint8_t reference ) {

	if ( reference == REF_LVALUE )
		out.add ( " &" );
	else if ( reference == REF_RVALUE )
		out.add ( " &&" );

}

void demangle::itanium::printer::pack_start ( int32_t count ) {

	if ( pack_max == 0xFFFFFFFFu ) {

		pack_max = static_cast < uint32_t > ( count );
		pack_index = 0;

	}

}

bool demangle::itanium::printer::has_rhs ( int32_t id ) {

	cache value = at ( id ).rhs;

	if ( value != cache::unknown )
		return value == cache::yes;

	return slow ( id, 0 );

}

bool demangle::itanium::printer::has_array ( int32_t id ) {

	cache value = at ( id ).array;

	if ( value != cache::unknown )
		return value == cache::yes;

	return slow ( id, 1 );

}

bool demangle::itanium::printer::has_function ( int32_t id ) {

	cache value = at ( id ).function;

	if ( value != cache::unknown )
		return value == cache::yes;

	return slow ( id, 2 );

}

bool demangle::itanium::printer::slow ( int32_t id, int32_t which ) {

	if ( !enter ( ) )
		return false;

	bool result = false;
	node& item_node = at ( id );

	auto check = [ & ] ( int32_t child ) -> bool {

		if ( child < 0 )
			return false;

		if ( which == 0 )
			return has_rhs ( child );

		if ( which == 1 )
			return has_array ( child );

		return has_function ( child );

	};

	switch ( item_node.type ) {

		case kind::qual_type:
			result = check ( item_node.a );
			break;

		case kind::pointer:
		case kind::reference:
			result = which == 0 && check ( item_node.a );
			break;

		case kind::pointer_to_member:
			result = which == 0 && check ( item_node.b );
			break;

		case kind::forward_reference: {

			if ( item_node.printing || item_node.a < 0 )
				break;

			int32_t target = item_node.a;

			at ( id ).printing = true;
			result = check ( target );
			at ( id ).printing = false;

			break;

		}

		case kind::parameter_pack: {

			int32_t list = item_node.list;
			int32_t count = item_node.count;

			pack_start ( count );

			if ( pack_index < static_cast < uint32_t > ( count ) )
				result = check ( item ( list, static_cast < int32_t > ( pack_index ) ) );

			break;

		}

		default:
			break;

	}

	leave ( );

	return result;

}

int32_t demangle::itanium::printer::syntax ( int32_t id ) {

	if ( !enter ( ) )
		return id;

	int32_t result = id;
	node& item_node = at ( id );

	if ( item_node.type == kind::forward_reference ) {

		if ( !item_node.printing && item_node.a >= 0 ) {

			int32_t target = item_node.a;

			at ( id ).printing = true;
			result = syntax ( target );
			at ( id ).printing = false;

		}

	} else if ( item_node.type == kind::parameter_pack ) {

		int32_t list = item_node.list;
		int32_t count = item_node.count;

		pack_start ( count );

		if ( pack_index < static_cast < uint32_t > ( count ) )
			result = syntax ( item ( list, static_cast < int32_t > ( pack_index ) ) );

	}

	leave ( );

	return result;

}

demangle::slice demangle::itanium::printer::base_name ( int32_t id ) {

	slice result;

	if ( id < 0 || !enter ( ) )
		return result;

	node& item_node = at ( id );

	switch ( item_node.type ) {

		case kind::name_type:
			result = item_node.text;
			break;

		case kind::nested_name:
		case kind::module_entity:
		case kind::qualified_name:
		case kind::member_like_friend:
			result = base_name ( item_node.b );
			break;

		case kind::name_with_args:
		case kind::abi_tag:
		case kind::global_qualified:
			result = base_name ( item_node.a );
			break;

		case kind::special_substitution: {

			const char* text = special_short [ item_node.extra % 6 ];

			result = { text, length_of ( text ) };

			break;

		}

		case kind::expanded_special: {

			const char* text = special_long [ item_node.extra % 6 ];

			result = { text, length_of ( text ) };

			break;

		}

		default:
			break;

	}

	leave ( );

	return result;

}

void demangle::itanium::printer::collapse ( int32_t id, uint8_t& kind_out, int32_t& target ) {

	kind_out = at ( id ).extra;
	target = at ( id ).a;

	base::list < int32_t > previous;

	while ( !failed ) {

		int32_t node_id = syntax ( target );

		if ( at ( node_id ).type != kind::reference )
			break;

		node& reference = at ( node_id );

		target = reference.a;

		if ( reference.extra < kind_out )
			kind_out = reference.extra;

		previous.push ( target );

		if ( previous.count ( ) > 1 && target == previous [ static_cast < size_t > ( ( previous.count ( ) - 1 ) / 2 ) ] ) {

			target = -1;

			break;

		}

		if ( previous.count ( ) > 100000 ) {

			failed = true;
			target = -1;

			break;

		}

	}

}

void demangle::itanium::printer::reference_left ( int32_t id ) {

	if ( at ( id ).printing )
		return;

	at ( id ).printing = true;

	uint8_t reference = 0;
	int32_t target = -1;

	collapse ( id, reference, target );

	if ( target >= 0 ) {

		left ( target );

		bool array = has_array ( target );

		if ( array )
			out.add ( ' ' );

		if ( array || has_function ( target ) )
			out.add ( '(' );

		out.add ( reference == 0 ? "&" : "&&" );

	}

	at ( id ).printing = false;

}

void demangle::itanium::printer::reference_right ( int32_t id ) {

	if ( at ( id ).printing )
		return;

	at ( id ).printing = true;

	uint8_t reference = 0;
	int32_t target = -1;

	collapse ( id, reference, target );

	if ( target >= 0 ) {

		if ( has_array ( target ) || has_function ( target ) )
			out.add ( ')' );

		right ( target );

	}

	at ( id ).printing = false;

}

void demangle::itanium::printer::expand ( int32_t child ) {

	uint32_t saved_index = pack_index;
	uint32_t saved_max = pack_max;

	pack_index = 0xFFFFFFFFu;
	pack_max = 0xFFFFFFFFu;

	int32_t start = out.position ( );

	print ( child );

	if ( pack_max == 0xFFFFFFFFu )
		out.add ( "..." );
	else if ( pack_max == 0 )
		out.rewind ( start );
	else {

		for ( uint32_t i = 1, e = pack_max; i < e && !failed; i++ ) {

			out.add ( ", " );
			pack_index = i;
			print ( child );

		}

	}

	pack_index = saved_index;
	pack_max = saved_max;

}

void demangle::itanium::printer::declarator ( int32_t id ) {

	node& item_node = at ( id );
	int32_t list = item_node.list;
	int32_t count = item_node.count;
	int32_t list2 = item_node.list2;
	int32_t count2 = item_node.count2;
	int32_t first_requires = item_node.a;
	int32_t second_requires = item_node.b;

	if ( count ) {

		uint32_t saved = gt_is_gt;

		gt_is_gt = 0;
		out.add ( '<' );
		comma_list ( list, count );
		out.add ( '>' );
		gt_is_gt = saved;

	}

	if ( first_requires >= 0 ) {

		out.add ( " requires " );
		print ( first_requires );

	}

	open ( );
	comma_list ( list2, count2 );
	close ( );

	if ( second_requires >= 0 ) {

		out.add ( " requires " );
		print ( second_requires );

	}

}

void demangle::itanium::printer::signed_number ( slice value ) {

	if ( value.length && value.text [ 0 ] == 'n' ) {

		out.add ( '-' );
		out.add ( value.text + 1, value.length - 1 );

	} else
		out.add ( value.text, value.length );

}

void demangle::itanium::printer::float_literal ( int32_t id ) {

	node& item_node = at ( id );
	slice data = item_node.text;

	if ( item_node.extra == 0 ) {

		hex_double ( out, float_to_double ( static_cast < uint32_t > ( hex_bits ( data.text, 8 ) ) ) );
		out.add ( 'f' );

	} else if ( item_node.extra == 1 )
		hex_double ( out, hex_bits ( data.text, 16 ) );
	else {

		hex_extended ( out, hex_bits ( data.text, 4 ), hex_bits ( data.text + 4, 16 ) );
		out.add ( 'L' );

	}

}

void demangle::itanium::printer::left ( int32_t id ) {

	if ( id < 0 || !enter ( ) )
		return;

	left_body ( id );
	leave ( );

}

void demangle::itanium::printer::right ( int32_t id ) {

	if ( id < 0 || !enter ( ) )
		return;

	right_body ( id );
	leave ( );

}

void demangle::itanium::printer::left_body ( int32_t id ) {

	node& n = at ( id );
	int32_t a = n.a;
	int32_t b = n.b;
	slice text = n.text;

	switch ( n.type ) {

		case kind::name_type:
			out.add ( text.text, text.length );
			break;

		case kind::node_array:
		case kind::argument_pack:
			comma_list ( n.list, n.count );
			break;

		case kind::dot_suffix:
			print ( a );
			out.add ( " (" );
			out.add ( text.text, text.length );
			out.add ( ')' );
			break;

		case kind::vendor_qual:
			print ( a );
			out.add ( ' ' );
			out.add ( text.text, text.length );
			print ( b );
			break;

		case kind::qual_type: {

			uint8_t quals = n.quals;

			left ( a );
			qualifiers ( quals );

			break;

		}

		case kind::conversion_operator:
			out.add ( "operator " );
			print ( a );
			break;

		case kind::postfix_qualified:
			left ( a );
			out.add ( text.text, text.length );
			break;

		case kind::elaborated:
			out.add ( text.text, text.length );
			out.add ( ' ' );
			print ( a );
			break;

		case kind::transformed:
			out.add ( text.text, text.length );
			out.add ( '(' );
			print ( a );
			out.add ( ')' );
			break;

		case kind::abi_tag:
			left ( a );
			out.add ( "[abi:" );
			out.add ( text.text, text.length );
			out.add ( ']' );
			break;

		case kind::enable_if: {

			int32_t list = n.list;
			int32_t count = n.count;

			out.add ( " [enable_if:" );
			comma_list ( list, count );
			out.add ( ']' );

			break;

		}

		case kind::objc_proto:
			print ( a );
			out.add ( '<' );
			out.add ( text.text, text.length );
			out.add ( '>' );
			break;

		case kind::pointer: {

			node& pointee = at ( a );

			if ( pointee.type == kind::objc_proto && at ( pointee.a ).type == kind::name_type && same ( at ( pointee.a ).text, "objc_object" ) ) {

				slice proto = pointee.text;

				out.add ( "id<" );
				out.add ( proto.text, proto.length );
				out.add ( '>' );

				break;

			}

			left ( a );

			bool array = has_array ( a );

			if ( array )
				out.add ( ' ' );

			if ( array || has_function ( a ) )
				out.add ( '(' );

			out.add ( '*' );

			break;

		}

		case kind::reference:
			reference_left ( id );
			break;

		case kind::pointer_to_member:
			left ( b );

			if ( has_array ( b ) || has_function ( b ) )
				out.add ( '(' );
			else
				out.add ( ' ' );

			print ( a );
			out.add ( "::*" );
			break;

		case kind::array:
			left ( a );
			break;

		case kind::function_type:
			left ( a );
			out.add ( ' ' );
			break;

		case kind::noexcept_spec:
			out.add ( "noexcept" );
			open ( );
			operand ( a );
			close ( );
			break;

		case kind::dynamic_exception_spec: {

			int32_t list = n.list;
			int32_t count = n.count;

			out.add ( "throw" );
			open ( );
			comma_list ( list, count );
			close ( );

			break;

		}

		case kind::explicit_object:
			out.add ( "this " );
			print ( a );
			break;

		case kind::function_encoding:
			if ( a >= 0 ) {

				left ( a );

				if ( !has_rhs ( a ) )
					out.add ( ' ' );

			}

			print ( b );
			break;

		case kind::literal_operator:
			out.add ( "operator\"\" " );
			print ( a );
			break;

		case kind::special_name:
			out.add ( text.text, text.length );
			print ( a );
			break;

		case kind::ctor_vtable:
			out.add ( "construction vtable for " );
			print ( a );
			out.add ( "-in-" );
			print ( b );
			break;

		case kind::nested_name:
		case kind::local_name:
		case kind::qualified_name:
			print ( a );
			out.add ( "::" );
			print ( b );
			break;

		case kind::member_like_friend:
			print ( a );
			out.add ( "::friend " );
			print ( b );
			break;

		case kind::module_name: {

			bool partition = ( n.flags & FLAG_A ) != 0;

			print ( a );

			if ( a >= 0 || partition )
				out.add ( partition ? ':' : '.' );

			print ( b );

			break;

		}

		case kind::module_entity:
			print ( b );
			out.add ( '@' );
			print ( a );
			break;

		case kind::vector_type:
			print ( a );
			out.add ( " vector[" );
			print ( b );
			out.add ( ']' );
			break;

		case kind::pixel_vector:
			out.add ( "pixel vector[" );
			print ( a );
			out.add ( ']' );
			break;

		case kind::binary_fp:
			out.add ( "_Float" );
			print ( a );
			break;

		case kind::bit_int:
			if ( !( n.flags & FLAG_A ) )
				out.add ( "unsigned " );

			out.add ( "_BitInt" );
			open ( );
			operand ( a );
			close ( );
			break;

		case kind::synthetic_param: {

			int32_t number = n.number;

			out.add ( n.extra == 0 ? "$T" : ( n.extra == 1 ? "$N" : "$TT" ) );

			if ( number > 0 )
				out.number ( static_cast < uint64_t > ( number - 1 ) );

			break;

		}

		case kind::type_param_decl:
			out.add ( "typename " );
			break;

		case kind::constrained_param_decl:
			print ( a );
			out.add ( ' ' );
			break;

		case kind::non_type_param_decl:
			left ( b );

			if ( !has_rhs ( b ) )
				out.add ( ' ' );

			break;

		case kind::template_param_decl: {

			int32_t list = n.list;
			int32_t count = n.count;
			uint32_t saved = gt_is_gt;

			gt_is_gt = 0;
			out.add ( "template<" );
			comma_list ( list, count );
			out.add ( "> typename " );
			gt_is_gt = saved;

			break;

		}

		case kind::param_pack_decl:
			left ( a );
			out.add ( "..." );
			break;

		case kind::parameter_pack: {

			int32_t list = n.list;
			int32_t count = n.count;

			pack_start ( count );

			if ( pack_index < static_cast < uint32_t > ( count ) )
				left ( item ( list, static_cast < int32_t > ( pack_index ) ) );

			break;

		}

		case kind::pack_expansion:
			expand ( a );
			break;

		case kind::template_args: {

			int32_t list = n.list;
			int32_t count = n.count;
			uint32_t saved = gt_is_gt;

			gt_is_gt = 0;
			out.add ( '<' );
			comma_list ( list, count );
			out.add ( '>' );
			gt_is_gt = saved;

			break;

		}

		case kind::forward_reference:
			if ( n.printing || a < 0 )
				break;

			n.printing = true;
			left ( a );
			at ( id ).printing = false;
			break;

		case kind::name_with_args:
			print ( a );
			print ( b );
			break;

		case kind::global_qualified:
			out.add ( "::" );
			print ( a );
			break;

		case kind::expanded_special: {

			uint8_t special = n.extra % 6;

			out.add ( "std::" );
			out.add ( special_long [ special ] );

			if ( special >= SPECIAL_STRING ) {

				out.add ( "<char, std::char_traits<char>" );

				if ( special == SPECIAL_STRING )
					out.add ( ", std::allocator<char>" );

				out.add ( '>' );

			}

			break;

		}

		case kind::special_substitution:
			out.add ( "std::" );
			out.add ( special_short [ n.extra % 6 ] );
			break;

		case kind::ctor_dtor: {

			if ( n.flags & FLAG_A )
				out.add ( '~' );

			slice name = base_name ( a );

			out.add ( name.text, name.length );

			break;

		}

		case kind::dtor_name:
			out.add ( '~' );
			left ( a );
			break;

		case kind::unnamed_type:
			out.add ( "'unnamed" );
			out.add ( text.text, text.length );
			out.add ( '\'' );
			break;

		case kind::closure_type:
			out.add ( "'lambda" );
			out.add ( text.text, text.length );
			out.add ( '\'' );
			declarator ( id );
			break;

		case kind::structured_binding: {

			int32_t list = n.list;
			int32_t count = n.count;

			open ( '[' );
			comma_list ( list, count );
			close ( ']' );

			break;

		}

		case kind::qualified_arg:
			print ( b );
			break;

		default:
			left_expression ( id );
			break;

	}

}

void demangle::itanium::printer::left_expression ( int32_t id ) {

	node& n = at ( id );
	int32_t a = n.a;
	int32_t b = n.b;
	int32_t c = n.c;
	int32_t list = n.list;
	int32_t count = n.count;
	slice text = n.text;
	uint8_t flags = n.flags;
	precedence order = n.order;

	switch ( n.type ) {

		case kind::binary_expr: {

			bool paren_all = gt_is_gt == 0 && ( same ( text, ">" ) || same ( text, ">>" ) );

			if ( paren_all )
				open ( );

			bool assign = order == precedence::assign;

			operand ( a, assign ? precedence::logical_or : order, !assign );

			if ( !same ( text, "," ) )
				out.add ( ' ' );

			out.add ( text.text, text.length );
			out.add ( ' ' );
			operand ( b, order, assign );

			if ( paren_all )
				close ( );

			break;

		}

		case kind::subscript_expr:
			operand ( a, order );
			open ( '[' );
			operand ( b );
			close ( ']' );
			break;

		case kind::postfix_expr:
			operand ( a, order, true );
			out.add ( text.text, text.length );
			break;

		case kind::conditional_expr:
			operand ( a, order );
			out.add ( " ? " );
			operand ( b );
			out.add ( " : " );
			operand ( c, precedence::assign, true );
			break;

		case kind::member_expr:
			operand ( a, order, true );
			out.add ( text.text, text.length );
			operand ( b, order, false );
			break;

		case kind::subobject_expr:
			print ( b );
			out.add ( ".<" );
			print ( a );
			out.add ( " at offset " );

			if ( !text.length )
				out.add ( '0' );
			else
				signed_number ( text );

			out.add ( '>' );
			break;

		case kind::enclosing_expr:
			out.add ( text.text, text.length );
			open ( );
			print ( a );
			close ( );
			break;

		case kind::cast_expr: {

			out.add ( text.text, text.length );

			uint32_t saved = gt_is_gt;

			gt_is_gt = 0;
			out.add ( '<' );
			left ( a );
			out.add ( '>' );
			gt_is_gt = saved;
			open ( );
			operand ( b );
			close ( );

			break;

		}

		case kind::sizeof_pack_expr:
			out.add ( "sizeof..." );
			open ( );
			expand ( a );
			close ( );
			break;

		case kind::call_expr:
			if ( flags & FLAG_A )
				open ( );

			print ( a );

			if ( flags & FLAG_A )
				close ( );

			open ( );
			comma_list ( list, count );
			close ( );
			break;

		case kind::new_expr: {

			int32_t list2 = n.list2;
			int32_t count2 = n.count2;

			if ( flags & FLAG_A )
				out.add ( "::" );

			out.add ( "new" );

			if ( flags & FLAG_B )
				out.add ( "[]" );

			if ( count ) {

				open ( );
				comma_list ( list, count );
				close ( );

			}

			out.add ( ' ' );
			print ( a );

			if ( count2 ) {

				open ( );
				comma_list ( list2, count2 );
				close ( );

			}

			break;

		}

		case kind::delete_expr:
			if ( flags & FLAG_A )
				out.add ( "::" );

			out.add ( "delete" );

			if ( flags & FLAG_B )
				out.add ( "[]" );

			out.add ( ' ' );
			print ( a );
			break;

		case kind::prefix_expr:
			out.add ( text.text, text.length );
			operand ( a, order );
			break;

		case kind::function_param:
			out.add ( "fp" );
			out.add ( text.text, text.length );
			break;

		case kind::conversion_expr:
			open ( );
			print ( a );
			close ( );
			open ( );
			comma_list ( list, count );
			close ( );
			break;

		case kind::member_conversion_expr:
			open ( );
			print ( a );
			close ( );
			open ( );
			print ( b );
			close ( );
			break;

		case kind::init_list:
			print ( a );
			out.add ( '{' );
			comma_list ( list, count );
			out.add ( '}' );
			break;

		case kind::braced_expr: {

			if ( flags & FLAG_A ) {

				out.add ( '[' );
				print ( a );
				out.add ( ']' );

			} else {

				out.add ( '.' );
				print ( a );

			}

			kind init = at ( b ).type;

			if ( init != kind::braced_expr && init != kind::braced_range_expr )
				out.add ( " = " );

			print ( b );

			break;

		}

		case kind::braced_range_expr: {

			out.add ( '[' );
			print ( a );
			out.add ( " ... " );
			print ( b );
			out.add ( ']' );

			kind init = at ( c ).type;

			if ( init != kind::braced_expr && init != kind::braced_range_expr )
				out.add ( " = " );

			print ( c );

			break;

		}

		case kind::fold_expr: {

			bool left_fold = ( flags & FLAG_A ) != 0;

			open ( );

			if ( !left_fold || b >= 0 ) {

				if ( left_fold )
					operand ( b, precedence::cast, true );
				else {

					open ( );
					expand ( a );
					close ( );

				}

				out.add ( ' ' );
				out.add ( text.text, text.length );
				out.add ( ' ' );

			}

			out.add ( "..." );

			if ( left_fold || b >= 0 ) {

				out.add ( ' ' );
				out.add ( text.text, text.length );
				out.add ( ' ' );

				if ( left_fold ) {

					open ( );
					expand ( a );
					close ( );

				} else
					operand ( b, precedence::cast, true );

			}

			close ( );

			break;

		}

		case kind::throw_expr:
			out.add ( "throw " );
			print ( a );
			break;

		case kind::bool_expr:
			out.add ( flags & FLAG_A ? "true" : "false" );
			break;

		case kind::string_literal:
			out.add ( "\"<" );
			print ( a );
			out.add ( ">\"" );
			break;

		case kind::lambda_expr:
			out.add ( "[]" );

			if ( at ( a ).type == kind::closure_type )
				declarator ( a );

			out.add ( "{...}" );
			break;

		case kind::enum_literal:
			open ( );
			print ( a );
			close ( );
			signed_number ( text );
			break;

		case kind::integer_literal: {

			slice value = n.text2;

			if ( text.length > 3 ) {

				open ( );
				out.add ( text.text, text.length );
				close ( );

			}

			signed_number ( value );

			if ( text.length <= 3 )
				out.add ( text.text, text.length );

			break;

		}

		case kind::float_literal:
			float_literal ( id );
			break;

		case kind::requires_expr: {

			int32_t list2 = n.list2;
			int32_t count2 = n.count2;

			out.add ( "requires" );

			if ( count ) {

				out.add ( ' ' );
				open ( );
				comma_list ( list, count );
				close ( );

			}

			out.add ( ' ' );
			open ( '{' );

			for ( int32_t i = 0; i < count2; i++ )
				print ( item ( list2, i ) );

			out.add ( ' ' );
			close ( '}' );

			break;

		}

		case kind::expr_requirement: {

			bool is_noexcept = ( flags & FLAG_A ) != 0;

			out.add ( ' ' );

			if ( is_noexcept || b >= 0 )
				open ( '{' );

			print ( a );

			if ( is_noexcept || b >= 0 )
				close ( '}' );

			if ( is_noexcept )
				out.add ( " noexcept" );

			if ( b >= 0 ) {

				out.add ( " -> " );
				print ( b );

			}

			out.add ( ';' );

			break;

		}

		case kind::type_requirement:
			out.add ( " typename " );
			print ( a );
			out.add ( ';' );
			break;

		case kind::nested_requirement:
			out.add ( " requires " );
			print ( a );
			out.add ( ';' );
			break;

		default:
			break;

	}

}

void demangle::itanium::printer::right_body ( int32_t id ) {

	node& n = at ( id );
	int32_t a = n.a;
	int32_t b = n.b;

	switch ( n.type ) {

		case kind::qual_type:
			right ( a );
			break;

		case kind::pointer: {

			node& pointee = at ( a );

			if ( pointee.type == kind::objc_proto && at ( pointee.a ).type == kind::name_type && same ( at ( pointee.a ).text, "objc_object" ) )
				break;

			if ( has_array ( a ) || has_function ( a ) )
				out.add ( ')' );

			right ( a );

			break;

		}

		case kind::reference:
			reference_right ( id );
			break;

		case kind::pointer_to_member:
			if ( has_array ( b ) || has_function ( b ) )
				out.add ( ')' );

			right ( b );
			break;

		case kind::array:
			if ( out.back ( ) != ']' )
				out.add ( ' ' );

			out.add ( '[' );
			print ( b );
			out.add ( ']' );
			right ( a );
			break;

		case kind::function_type: {

			int32_t list = n.list;
			int32_t count = n.count;
			uint8_t quals = n.quals;
			uint8_t reference = n.extra;

			open ( );
			comma_list ( list, count );
			close ( );
			right ( a );
			qualifiers ( quals );
			reference_qualifier ( reference );

			if ( b >= 0 ) {

				out.add ( ' ' );
				print ( b );

			}

			break;

		}

		case kind::function_encoding: {

			int32_t list = n.list;
			int32_t count = n.count;
			int32_t attrs = n.c;
			int32_t clause = n.d;
			uint8_t quals = n.quals;
			uint8_t reference = n.extra;

			open ( );
			comma_list ( list, count );
			close ( );

			if ( a >= 0 )
				right ( a );

			qualifiers ( quals );
			reference_qualifier ( reference );

			if ( attrs >= 0 )
				print ( attrs );

			if ( clause >= 0 ) {

				out.add ( " requires " );
				print ( clause );

			}

			break;

		}

		case kind::type_param_decl:
			print ( a );
			break;

		case kind::constrained_param_decl:
			print ( b );
			break;

		case kind::non_type_param_decl:
			print ( a );
			right ( b );
			break;

		case kind::template_param_decl:
			print ( a );

			if ( b >= 0 ) {

				out.add ( " requires " );
				print ( b );

			}

			break;

		case kind::param_pack_decl:
			right ( a );
			break;

		case kind::parameter_pack: {

			int32_t list = n.list;
			int32_t count = n.count;

			pack_start ( count );

			if ( pack_index < static_cast < uint32_t > ( count ) )
				right ( item ( list, static_cast < int32_t > ( pack_index ) ) );

			break;

		}

		case kind::forward_reference:
			if ( n.printing || a < 0 )
				break;

			n.printing = true;
			right ( a );
			at ( id ).printing = false;
			break;

		default:
			break;

	}

}
