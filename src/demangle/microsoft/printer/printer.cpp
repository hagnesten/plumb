#include "demangle/microsoft/printer/printer.h"

bool demangle::microsoft::is_alnum ( char c ) {

	return ( c >= '0' && c <= '9' ) || ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' );

}

void demangle::microsoft::hex_escape ( demangle::output& out, uint32_t value ) {

	char buffer [ 16 ];
	int32_t count = 0;

	while ( value != 0 && count < 16 ) {

		for ( int32_t i = 0; i < 2; i++ ) {

			uint32_t digit = value % 16;

			buffer [ count++ ] = static_cast < char > ( digit < 10 ? '0' + digit : 'A' + digit - 10 );
			value /= 16;

		}

	}

	out.add ( "\\x" );

	while ( count )
		out.add ( buffer [ --count ] );

}

void demangle::microsoft::escaped_char ( output& out, uint32_t value ) {

	switch ( value ) {

		case 0:
			out.add ( "\\0" );
			return;

		case '\'':
			out.add ( "\\'" );
			return;

		case '"':
			out.add ( "\\\"" );
			return;

		case '\\':
			out.add ( "\\\\" );
			return;

		case '\a':
			out.add ( "\\a" );
			return;

		case '\b':
			out.add ( "\\b" );
			return;

		case '\f':
			out.add ( "\\f" );
			return;

		case '\n':
			out.add ( "\\n" );
			return;

		case '\r':
			out.add ( "\\r" );
			return;

		case '\t':
			out.add ( "\\t" );
			return;

		case '\v':
			out.add ( "\\v" );
			return;

		default:
			break;

	}

	if ( value > 0x1F && value < 0x7F ) {

		out.add ( static_cast < char > ( value ) );

		return;

	}

	hex_escape ( out, value );

}

demangle::microsoft::printer::printer ( tree& source_tree, output& target ) : source ( source_tree ), out ( target ) {

}

demangle::microsoft::node& demangle::microsoft::printer::at ( int32_t id ) {

	return source.nodes [ static_cast < size_t > ( id ) ];

}

bool demangle::microsoft::printer::enter ( ) {

	if ( failed )
		return false;

	if ( depth >= depth_limit || ++steps > step_limit || out.full ( ) ) {

		failed = true;

		return false;

	}

	depth++;

	return true;

}

void demangle::microsoft::printer::leave ( ) {

	depth--;

}

bool demangle::microsoft::printer::good ( ) const {

	return !failed;

}

bool demangle::microsoft::printer::run ( int32_t root, bool brief ) {

	if ( brief ) {

		node& symbol = at ( root );

		switch ( symbol.type ) {

			case kind::variable_symbol:
				if ( symbol.sub == SC_NONE && symbol.b >= 0 ) {

					emit ( root, OUT_DEFAULT );

					break;

				}

				emit ( symbol.a, OUT_DEFAULT );
				break;

			case kind::function_symbol:
			case kind::special_table_symbol:
			case kind::static_guard_variable:
			case kind::md5_symbol:
				if ( symbol.a >= 0 ) {

					emit ( symbol.a, OUT_DEFAULT );

					break;

				}

				emit ( root, OUT_DEFAULT );
				break;

			default:
				emit ( root, OUT_DEFAULT );
				break;

		}

	} else
		emit ( root, OUT_DEFAULT );

	return !failed && !out.full ( );

}

void demangle::microsoft::printer::signed_value ( int64_t value ) {

	if ( value < 0 ) {

		out.add ( '-' );
		out.number ( static_cast < uint64_t > ( -( value + 1 ) ) + 1 );

	} else
		out.number ( static_cast < uint64_t > ( value ) );

}

void demangle::microsoft::printer::space_if_necessary ( ) {

	if ( !out.position ( ) )
		return;

	char c = out.back ( );

	if ( is_alnum ( c ) || c == '>' )
		out.add ( ' ' );

}

bool demangle::microsoft::printer::single_qualifier ( uint8_t quals, uint8_t mask, bool space ) {

	if ( !( quals & mask ) )
		return space;

	if ( space )
		out.add ( ' ' );

	if ( mask == QUAL_CONST )
		out.add ( "const" );
	else if ( mask == QUAL_VOLATILE )
		out.add ( "volatile" );
	else if ( mask == QUAL_RESTRICT )
		out.add ( "__restrict" );

	return true;

}

void demangle::microsoft::printer::qualifiers ( uint8_t quals, bool before, bool after ) {

	if ( quals == QUAL_NONE )
		return;

	int32_t start = out.position ( );

	before = single_qualifier ( quals, QUAL_CONST, before );
	before = single_qualifier ( quals, QUAL_VOLATILE, before );
	single_qualifier ( quals, QUAL_RESTRICT, before );

	if ( after && out.position ( ) > start )
		out.add ( ' ' );

}

void demangle::microsoft::printer::calling ( uint8_t convention ) {

	space_if_necessary ( );

	switch ( convention ) {

		case CC_CDECL:
			out.add ( "__cdecl" );
			break;

		case CC_FASTCALL:
			out.add ( "__fastcall" );
			break;

		case CC_PASCAL:
			out.add ( "__pascal" );
			break;

		case CC_STDCALL:
			out.add ( "__stdcall" );
			break;

		case CC_THISCALL:
			out.add ( "__thiscall" );
			break;

		case CC_EABI:
			out.add ( "__eabi" );
			break;

		case CC_VECTORCALL:
			out.add ( "__vectorcall" );
			break;

		case CC_CLRCALL:
			out.add ( "__clrcall" );
			break;

		case CC_SWIFT:
			out.add ( "__attribute__((__swiftcall__)) " );
			break;

		case CC_SWIFT_ASYNC:
			out.add ( "__attribute__((__swiftasynccall__)) " );
			break;

		default:
			break;

	}

}

void demangle::microsoft::printer::template_parameters ( int32_t id ) {

	int32_t params = at ( id ).params;

	if ( params < 0 )
		return;

	out.add ( '<' );
	array ( params, ", " );
	out.add ( '>' );

}

void demangle::microsoft::printer::array ( int32_t id, const char* separator ) {

	if ( id < 0 )
		return;

	node& item = at ( id );
	int32_t list = item.list;
	int32_t count = item.count;

	for ( int32_t i = 0; i < count && !failed; i++ ) {

		if ( i )
			out.add ( separator );

		int32_t child = source.arrays [ static_cast < size_t > ( list + i ) ];

		if ( child >= 0 )
			emit ( child, OUT_DEFAULT );

	}

}

void demangle::microsoft::printer::emit ( int32_t id, uint8_t flags ) {

	if ( id < 0 || !enter ( ) )
		return;

	emit_body ( id, flags );
	leave ( );

}

void demangle::microsoft::printer::emit_body ( int32_t id, uint8_t flags ) {

	node& n = at ( id );

	switch ( n.type ) {

		case kind::named_identifier:
		case kind::intrinsic_identifier:
			out.add ( n.name.text, n.name.length );
			template_parameters ( id );
			break;

		case kind::vcall_thunk_identifier:
			out.add ( "`vcall'{" );
			out.number ( static_cast < uint64_t > ( n.numbers [ 0 ] ) );
			out.add ( ", {flat}}" );
			break;

		case kind::dynamic_structor_identifier:
			out.add ( n.flag ? "`dynamic atexit destructor for " : "`dynamic initializer for " );

			if ( n.a >= 0 ) {

				out.add ( '`' );
				emit ( n.a, flags );
				out.add ( "''" );

			} else {

				out.add ( '\'' );
				emit ( n.b, flags );
				out.add ( "''" );

			}

			break;

		case kind::literal_operator_identifier:
			out.add ( "operator \"\"" );
			out.add ( n.name.text, n.name.length );
			template_parameters ( id );
			break;

		case kind::static_guard_identifier:
			out.add ( n.flag ? "`local static thread guard'" : "`local static guard'" );

			if ( n.numbers [ 0 ] > 0 ) {

				out.add ( '{' );
				out.number ( static_cast < uint64_t > ( n.numbers [ 0 ] ) );
				out.add ( '}' );

			}

			break;

		case kind::conversion_identifier:
			out.add ( "operator" );
			template_parameters ( id );
			out.add ( ' ' );
			emit ( n.a, flags );
			break;

		case kind::structor_identifier:
			if ( n.flag )
				out.add ( '~' );

			emit ( n.a, flags );
			template_parameters ( id );
			break;

		case kind::base_class_descriptor:
			out.add ( "`RTTI Base Class Descriptor at (" );
			out.number ( static_cast < uint64_t > ( n.numbers [ 0 ] ) );
			out.add ( ", " );
			signed_value ( n.numbers [ 1 ] );
			out.add ( ", " );
			out.number ( static_cast < uint64_t > ( n.numbers [ 2 ] ) );
			out.add ( ", " );
			out.number ( static_cast < uint64_t > ( n.numbers [ 3 ] ) );
			out.add ( ")'" );
			break;

		case kind::qualified_name:
			array ( id, "::" );
			break;

		case kind::node_array:
			array ( id, ", " );
			break;

		case kind::parameter_reference: {

			int32_t offsets = n.count;

			if ( offsets > 0 )
				out.add ( '{' );
			else if ( n.sub == AFFINITY_POINTER )
				out.add ( '&' );

			if ( n.a >= 0 ) {

				emit ( n.a, flags );

				if ( offsets > 0 )
					out.add ( ", " );

			}

			for ( int32_t i = 0; i < offsets && i < 4; i++ ) {

				if ( i )
					out.add ( ", " );

				signed_value ( at ( id ).numbers [ i ] );

			}

			if ( offsets > 0 )
				out.add ( '}' );

			break;

		}

		case kind::integer_literal:
			if ( n.flag )
				out.add ( '-' );

			out.number ( static_cast < uint64_t > ( n.numbers [ 0 ] ) );
			break;

		case kind::special_table_symbol: {

			int32_t target = n.b;

			qualifiers ( n.quals, false, true );
			emit ( n.a, flags );

			if ( target >= 0 ) {

				out.add ( "{for `" );
				emit ( target, flags );
				out.add ( "'}" );

			}

			break;

		}

		case kind::static_guard_variable:
		case kind::md5_symbol:
			emit ( n.a, flags );
			break;

		case kind::string_literal_symbol:
			switch ( n.sub ) {

				case CHAR_WIDE:
					out.add ( "L\"" );
					break;

				case CHAR_16:
					out.add ( "u\"" );
					break;

				case CHAR_32:
					out.add ( "U\"" );
					break;

				default:
					out.add ( '"' );
					break;

			}

			out.add ( n.name.text, n.name.length );
			out.add ( '"' );

			if ( n.flag )
				out.add ( "..." );

			break;

		case kind::variable_symbol: {

			const char* access = nullptr;

			if ( n.sub == SC_PRIVATE_STATIC )
				access = "private";
			else if ( n.sub == SC_PUBLIC_STATIC )
				access = "public";
			else if ( n.sub == SC_PROTECTED_STATIC )
				access = "protected";

			int32_t type = n.b;
			int32_t name = n.a;

			if ( access ) {

				out.add ( access );
				out.add ( ": static " );

			}

			if ( type >= 0 ) {

				pre ( type, flags );
				space_if_necessary ( );

			}

			emit ( name, flags );

			if ( type >= 0 )
				post ( type, flags );

			break;

		}

		case kind::function_symbol: {

			int32_t signature = n.b;
			int32_t name = n.a;

			pre ( signature, flags );
			space_if_necessary ( );
			emit ( name, flags );
			post ( signature, flags );

			break;

		}

		default:
			pre ( id, flags );
			post ( id, flags );
			break;

	}

}

void demangle::microsoft::printer::pre ( int32_t id, uint8_t flags ) {

	if ( id < 0 || !enter ( ) )
		return;

	pre_body ( id, flags );
	leave ( );

}

void demangle::microsoft::printer::post ( int32_t id, uint8_t flags ) {

	if ( id < 0 || !enter ( ) )
		return;

	post_body ( id, flags );
	leave ( );

}

void demangle::microsoft::printer::pre_body ( int32_t id, uint8_t flags ) {

	node& n = at ( id );

	switch ( n.type ) {

		case kind::primitive_type:
			out.add ( n.name.text, n.name.length );
			qualifiers ( n.quals, true, false );
			break;

		case kind::function_signature:
		case kind::thunk_signature:
			signature_pre ( id, flags );
			break;

		case kind::pointer_type: {

			int32_t pointee = n.a;
			int32_t parent = n.b;
			uint8_t quals = n.quals;
			uint8_t affinity_value = n.sub;
			kind pointee_kind = pointee >= 0 ? at ( pointee ).type : kind::primitive_type;

			if ( pointee_kind == kind::function_signature )
				signature_pre ( pointee, OUT_NO_CALLING_CONVENTION );
			else
				pre ( pointee, flags );

			space_if_necessary ( );

			if ( quals & QUAL_UNALIGNED )
				out.add ( "__unaligned " );

			if ( pointee_kind == kind::array_type )
				out.add ( '(' );
			else if ( pointee_kind == kind::function_signature ) {

				out.add ( '(' );
				calling ( at ( pointee ).call );
				out.add ( ' ' );

			}

			if ( parent >= 0 ) {

				emit ( parent, flags );
				out.add ( "::" );

			}

			if ( affinity_value == AFFINITY_REFERENCE )
				out.add ( '&' );
			else if ( affinity_value == AFFINITY_RVALUE )
				out.add ( "&&" );
			else
				out.add ( '*' );

			qualifiers ( quals, false, false );

			break;

		}

		case kind::tag_type: {

			static const char* const tags [ ] = { "class", "struct", "union", "enum" };
			uint8_t quals = n.quals;

			out.add ( tags [ n.sub & 3 ] );
			out.add ( ' ' );
			emit ( n.a, flags );
			qualifiers ( quals, true, false );

			break;

		}

		case kind::array_type: {

			uint8_t quals = n.quals;

			pre ( n.b, flags );
			qualifiers ( quals, true, false );

			break;

		}

		case kind::custom_type:
			emit ( n.a, flags );
			break;

		default:
			emit ( id, flags );
			break;

	}

}

void demangle::microsoft::printer::post_body ( int32_t id, uint8_t flags ) {

	node& n = at ( id );

	switch ( n.type ) {

		case kind::function_signature:
		case kind::thunk_signature:
			signature_post ( id, flags );
			break;

		case kind::pointer_type: {

			int32_t pointee = n.a;

			if ( pointee < 0 )
				break;

			kind pointee_kind = at ( pointee ).type;

			if ( pointee_kind == kind::array_type || pointee_kind == kind::function_signature )
				out.add ( ')' );

			post ( pointee, flags );

			break;

		}

		case kind::array_type: {

			int32_t dimensions = n.a;
			int32_t element = n.b;

			out.add ( '[' );

			if ( dimensions >= 0 ) {

				node& list = at ( dimensions );
				int32_t start = list.list;
				int32_t count = list.count;

				for ( int32_t i = 0; i < count; i++ ) {

					if ( i )
						out.add ( "][" );

					node& literal = at ( source.arrays [ static_cast < size_t > ( start + i ) ] );

					if ( literal.numbers [ 0 ] != 0 ) {

						if ( literal.flag )
							out.add ( '-' );

						out.number ( static_cast < uint64_t > ( literal.numbers [ 0 ] ) );

					}

				}

			}

			out.add ( ']' );
			post ( element, flags );

			break;

		}

		default:
			break;

	}

}

void demangle::microsoft::printer::signature_pre ( int32_t id, uint8_t flags ) {

	node& n = at ( id );
	uint16_t function_class = n.function;
	int32_t result_type = n.a;
	uint8_t convention = n.call;

	if ( n.type == kind::thunk_signature )
		out.add ( "[thunk]: " );

	if ( function_class & FC_PUBLIC )
		out.add ( "public: " );

	if ( function_class & FC_PROTECTED )
		out.add ( "protected: " );

	if ( function_class & FC_PRIVATE )
		out.add ( "private: " );

	if ( !( function_class & FC_GLOBAL ) && ( function_class & FC_STATIC ) )
		out.add ( "static " );

	if ( function_class & FC_VIRTUAL )
		out.add ( "virtual " );

	if ( function_class & FC_EXTERN_C )
		out.add ( "extern \"C\" " );

	if ( result_type >= 0 ) {

		pre ( result_type, flags );
		out.add ( ' ' );

	}

	if ( !( flags & OUT_NO_CALLING_CONVENTION ) )
		calling ( convention );

}

void demangle::microsoft::printer::signature_post ( int32_t id, uint8_t flags ) {

	node& n = at ( id );
	uint16_t function_class = n.function;
	int32_t result_type = n.a;
	int32_t params = n.params;
	uint8_t quals = n.quals;
	uint8_t reference = n.reference;
	bool variadic = n.variadic;
	bool is_noexcept = n.flag;

	if ( n.type == kind::thunk_signature ) {

		if ( function_class & FC_STATIC_ADJUST ) {

			out.add ( "`adjustor{" );
			signed_value ( n.numbers [ 0 ] );
			out.add ( "}'" );

		} else if ( function_class & FC_VIRTUAL_ADJUST ) {

			if ( function_class & FC_VIRTUAL_ADJUST_EX ) {

				out.add ( "`vtordispex{" );
				signed_value ( n.numbers [ 1 ] );
				out.add ( ", " );
				signed_value ( n.numbers [ 2 ] );
				out.add ( ", " );
				signed_value ( n.numbers [ 3 ] );
				out.add ( ", " );
				signed_value ( n.numbers [ 0 ] );
				out.add ( "}'" );

			} else {

				out.add ( "`vtordisp{" );
				signed_value ( n.numbers [ 3 ] );
				out.add ( ", " );
				signed_value ( n.numbers [ 0 ] );
				out.add ( "}'" );

			}

		}

	}

	if ( !( function_class & FC_NO_PARAMETERS ) ) {

		out.add ( '(' );

		if ( params >= 0 )
			array ( params, ", " );
		else
			out.add ( "void" );

		if ( variadic ) {

			if ( out.back ( ) != '(' )
				out.add ( ", " );

			out.add ( "..." );

		}

		out.add ( ')' );

	}

	if ( quals & QUAL_CONST )
		out.add ( " const" );

	if ( quals & QUAL_VOLATILE )
		out.add ( " volatile" );

	if ( quals & QUAL_RESTRICT )
		out.add ( " __restrict" );

	if ( quals & QUAL_UNALIGNED )
		out.add ( " __unaligned" );

	if ( is_noexcept )
		out.add ( " noexcept" );

	if ( reference == REF_LVALUE )
		out.add ( " &" );
	else if ( reference == REF_RVALUE )
		out.add ( " &&" );

	if ( result_type >= 0 )
		post ( result_type, flags );

}
