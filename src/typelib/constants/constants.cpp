#include "typelib/constants/constants.h"
#include "typelib/conditions/conditions.h"

int64_t typelib::truncate_value ( int64_t value, int64_t size, bool is_unsigned ) {

	if ( size <= 0 || size >= 8 )
		return value;

	int32_t bits = static_cast < int32_t > ( size * 8 );
	uint64_t mask = ( 1ull << bits ) - 1;
	uint64_t raw = static_cast < uint64_t > ( value ) & mask;

	if ( !is_unsigned && ( raw >> ( bits - 1 ) ) & 1 )
		raw |= ~mask;

	return static_cast < int64_t > ( raw );

}

bool typelib::comparison_mark ( mark punct ) {

	return punct == mark::LESS || punct == mark::GREATER || punct == mark::LESS_EQUAL || punct == mark::GREATER_EQUAL || punct == mark::EQUAL || punct == mark::NOT_EQUAL || punct == mark::AND_AND || punct == mark::OR_OR;

}

int32_t typelib::parser::size_type ( ) {

	if ( db.info.pointer_size == 4 )
		return db.builtin ( basic::UNSIGNED_INT );

	return db.builtin ( db.info.long_size == 8 ? basic::UNSIGNED_LONG : basic::UNSIGNED_LONG_LONG );

}

typelib::cvalue typelib::parser::integer_value ( int64_t value, bool is_unsigned, int32_t type ) {

	cvalue out;

	out.ok = true;
	out.type = type;
	out.is_unsigned = is_unsigned;
	out.value = type >= 0 ? truncate_value ( value, db.size_of ( type ), is_unsigned ) : value;

	return out;

}

int32_t typelib::parser::arithmetic_type ( const cvalue& left, const cvalue& right ) {

	int64_t left_size = left.type >= 0 && db.is_integer ( left.type ) ? db.size_of ( left.type ) : 4;
	int64_t right_size = right.type >= 0 && db.is_integer ( right.type ) ? db.size_of ( right.type ) : 4;
	int64_t size = left_size > right_size ? left_size : right_size;

	if ( size < 4 )
		size = 4;

	bool wide = ( left_size == size && left.is_unsigned ) || ( right_size == size && right.is_unsigned );

	if ( size == 4 )
		return db.builtin ( wide ? basic::UNSIGNED_INT : basic::PLAIN_INT );

	if ( size == 8 )
		return db.builtin ( db.info.long_size == 8 ? ( wide ? basic::UNSIGNED_LONG : basic::LONG_INT ) : ( wide ? basic::UNSIGNED_LONG_LONG : basic::LONG_LONG ) );

	return db.builtin ( wide ? basic::UNSIGNED_INT128 : basic::INT128 );

}

int32_t typelib::parser::literal_type ( const literal_value& number, bool decimal ) {

	uint64_t value = number.value;
	int32_t long_size = db.info.long_size;

	if ( number.longs == 0 && !number.is_unsigned ) {

		if ( value <= 0x7FFFFFFFull )
			return db.builtin ( basic::PLAIN_INT );

		if ( !decimal && value <= 0xFFFFFFFFull )
			return db.builtin ( basic::UNSIGNED_INT );

	}

	if ( number.longs == 0 && number.is_unsigned && value <= 0xFFFFFFFFull )
		return db.builtin ( basic::UNSIGNED_INT );

	if ( number.longs <= 1 ) {

		bool fits_signed = long_size == 8 ? value <= 0x7FFFFFFFFFFFFFFFull : value <= 0x7FFFFFFFull;
		bool fits_unsigned = long_size == 8 ? true : value <= 0xFFFFFFFFull;

		if ( !number.is_unsigned && fits_signed )
			return db.builtin ( basic::LONG_INT );

		if ( ( number.is_unsigned || !decimal ) && fits_unsigned )
			return db.builtin ( basic::UNSIGNED_LONG );

	}

	if ( !number.is_unsigned && value <= 0x7FFFFFFFFFFFFFFFull )
		return db.builtin ( basic::LONG_LONG );

	return db.builtin ( basic::UNSIGNED_LONG_LONG );

}

typelib::cvalue typelib::parser::convert ( cvalue value, int32_t type ) {

	cvalue out = value;
	int32_t base = db.strip ( type );

	out.type = type;

	if ( base < 0 )
		return out;

	const type_entry& entry = db.types [ static_cast < size_t > ( base ) ];

	if ( value.lvalue ) {

		int32_t source = db.strip ( value.type );

		if ( source < 0 || db.types [ static_cast < size_t > ( source ) ].kind != type_kind::ARRAY )
			out.ok = false;

	}

	out.lvalue = false;

	if ( entry.kind == type_kind::POINTER )
		return out;

	if ( db.is_integer ( type ) ) {

		bool wide = db.is_unsigned ( type );

		if ( entry.kind == type_kind::BUILTIN && entry.primitive == basic::BOOLEAN )
			out.value = out.value != 0;

		out.value = truncate_value ( out.value, db.size_of ( type ), wide );
		out.is_unsigned = wide;

		return out;

	}

	if ( entry.kind == type_kind::BUILTIN && entry.primitive == basic::NOTHING )
		out.value = 0;

	return out;

}

typelib::cvalue typelib::parser::size_value ( int32_t type, const token& site ) {

	if ( type < 0 ) {

		cvalue bad;

		return bad;

	}

	int32_t base = db.strip ( type );
	bool open_array = base >= 0 && db.types [ static_cast < size_t > ( base ) ].kind == type_kind::ARRAY && db.types [ static_cast < size_t > ( base ) ].length < 0;

	if ( !open_array && !db.complete ( type ) && !( base >= 0 && db.types [ static_cast < size_t > ( base ) ].kind == type_kind::FUNCTION ) ) {

		error_at ( site, "sizeof applied to an incomplete type" );

		cvalue bad;

		return bad;

	}

	return integer_value ( db.size_of ( type ), true, size_type ( ) );

}

typelib::cvalue typelib::parser::constant_expression ( ) {

	return expr_conditional ( );

}

typelib::cvalue typelib::parser::expr_comma ( ) {

	cvalue value = expr_conditional ( );

	while ( accept ( mark::COMMA ) )
		value = expr_conditional ( );

	return value;

}

typelib::cvalue typelib::parser::expr_conditional ( ) {

	cvalue choice = expr_binary ( 1 );

	if ( !accept ( mark::QUESTION ) )
		return choice;

	cvalue first = expr_comma ( );

	if ( !accept ( mark::COLON ) ) {

		cvalue bad;

		return bad;

	}

	cvalue second = expr_conditional ( );
	cvalue out = choice.value ? first : second;

	out.ok = choice.ok && ( choice.value ? first.ok : second.ok );
	out.is_unsigned = first.is_unsigned || second.is_unsigned;

	return out;

}

typelib::cvalue typelib::parser::expr_binary ( int32_t level ) {

	cvalue left = expr_cast ( );

	while ( peek ( ).kind == token_kind::PUNCT ) {

		mark op = peek ( ).punct;
		int32_t found = binary_level ( op );

		if ( !found || found < level )
			break;

		at++;

		cvalue right = expr_binary ( found + 1 );
		pp_value a;
		pp_value b;

		a.value = left.value;
		a.is_unsigned = left.is_unsigned;
		b.value = right.value;
		b.is_unsigned = right.is_unsigned;

		if ( ( op == mark::PLUS || op == mark::MINUS ) && db.is_pointer ( left.type ) && !db.is_pointer ( right.type ) ) {

			int64_t step = db.size_of ( db.types [ static_cast < size_t > ( db.strip ( left.type ) ) ].target );

			b.value *= step > 0 ? step : 1;

		}

		bool ok = true;
		pp_value result = apply_binary ( op, a, b, ok );
		cvalue out;

		if ( op == mark::MINUS && db.is_pointer ( left.type ) && db.is_pointer ( right.type ) ) {

			int64_t step = db.size_of ( db.types [ static_cast < size_t > ( db.strip ( left.type ) ) ].target );

			result.value = step > 0 ? ( left.value - right.value ) / step : 0;

		}

		out.ok = left.ok && right.ok && ok;

		if ( comparison_mark ( op ) ) {

			out.type = db.builtin ( basic::PLAIN_INT );
			out.value = result.value;

		} else if ( db.is_pointer ( left.type ) && ( op == mark::PLUS || op == mark::MINUS ) && !db.is_pointer ( right.type ) ) {

			out.type = left.type;
			out.value = result.value;

		} else {

			out.type = arithmetic_type ( left, right );
			out.is_unsigned = db.is_unsigned ( out.type );
			out.value = truncate_value ( result.value, db.size_of ( out.type ), out.is_unsigned );

		}

		if ( op == mark::AND_AND && left.ok && left.value == 0 ) {

			out.ok = true;
			out.value = 0;

		}

		if ( op == mark::OR_OR && left.ok && left.value != 0 ) {

			out.ok = true;
			out.value = 1;

		}

		left = out;

	}

	return left;

}

typelib::cvalue typelib::parser::expr_cast ( ) {

	if ( depth >= depth_limit ) {

		error ( "expression nested too deeply" );

		cvalue bad;

		return bad;

	}

	depth++;

	cvalue out;

	if ( is ( mark::OPEN_PAREN ) && type_name_start ( 1 ) ) {

		at++;

		int32_t type = type_name ( );

		if ( !accept ( mark::CLOSE_PAREN ) ) {

			error ( "expected ')' after a cast type" );
			depth--;

			return out;

		}

		if ( is ( mark::OPEN_BRACE ) ) {

			skip_group ( );
			out.type = type;
			depth--;

			return out;

		}

		out = convert ( expr_cast ( ), type );

	} else
		out = expr_unary ( );

	depth--;

	return out;

}

typelib::cvalue typelib::parser::expr_unary ( ) {

	const token site = peek ( );

	if ( site.kind == token_kind::PUNCT ) {

		switch ( site.punct ) {

			case mark::AMPERSAND: {

				at++;

				cvalue value = expr_cast ( );

				if ( !value.lvalue ) {

					value.ok = false;

					return value;

				}

				value.lvalue = false;
				value.type = db.pointer_to ( value.type );

				return value;

			}

			case mark::STAR: {

				at++;

				cvalue value = expr_cast ( );

				if ( !db.is_pointer ( value.type ) ) {

					value.ok = false;

					return value;

				}

				value.lvalue = true;
				value.type = db.types [ static_cast < size_t > ( db.strip ( value.type ) ) ].target;

				return value;

			}

			case mark::PLUS: {

				at++;

				cvalue value = expr_cast ( );

				value.lvalue = false;

				return value;

			}

			case mark::MINUS: {

				at++;

				cvalue value = expr_cast ( );

				value.value = static_cast < int64_t > ( 0 - static_cast < uint64_t > ( value.value ) );

				if ( value.type >= 0 && db.is_integer ( value.type ) )
					value.value = truncate_value ( value.value, db.size_of ( value.type ) < 4 ? 4 : db.size_of ( value.type ), value.is_unsigned );

				value.lvalue = false;

				return value;

			}

			case mark::TILDE: {

				at++;

				cvalue value = expr_cast ( );

				value.value = ~value.value;

				if ( value.type >= 0 && db.is_integer ( value.type ) )
					value.value = truncate_value ( value.value, db.size_of ( value.type ) < 4 ? 4 : db.size_of ( value.type ), value.is_unsigned );

				value.lvalue = false;

				return value;

			}

			case mark::BANG: {

				at++;

				cvalue value = expr_cast ( );
				cvalue out = integer_value ( value.value == 0, false, db.builtin ( basic::PLAIN_INT ) );

				out.ok = value.ok;

				return out;

			}

			case mark::INCREMENT:
			case mark::DECREMENT: {

				at++;

				cvalue value = expr_cast ( );

				value.ok = false;

				return value;

			}

			default:
				break;

		}

	}

	keyword found = word ( );

	if ( found == keyword::SIZEOF_WORD ) {

		at++;

		if ( is ( mark::OPEN_PAREN ) && type_name_start ( 1 ) ) {

			at++;

			int32_t type = type_name ( );

			accept ( mark::CLOSE_PAREN );

			if ( is ( mark::OPEN_BRACE ) )
				skip_group ( );

			return size_value ( type, site );

		}

		cvalue value = expr_unary ( );

		return size_value ( value.type, site );

	}

	if ( found == keyword::ALIGNOF_WORD ) {

		at++;

		int32_t type = -1;

		if ( is ( mark::OPEN_PAREN ) && type_name_start ( 1 ) ) {

			at++;
			type = type_name ( );
			accept ( mark::CLOSE_PAREN );

		} else
			type = expr_unary ( ).type;

		if ( type < 0 ) {

			cvalue bad;

			return bad;

		}

		return integer_value ( db.align_of ( type ), true, size_type ( ) );

	}

	if ( found == keyword::OFFSETOF_WORD )
		return offset_of ( );

	if ( found == keyword::EXTENSION_WORD ) {

		at++;

		return expr_cast ( );

	}

	if ( found == keyword::GENERIC_WORD ) {

		at++;

		if ( is ( mark::OPEN_PAREN ) )
			skip_group ( );

		cvalue bad;

		return bad;

	}

	return expr_postfix ( expr_primary ( ) );

}

typelib::cvalue typelib::parser::member_access ( cvalue value, bool arrow ) {

	cvalue bad;

	if ( !plain_name ( ) ) {

		error ( "expected a member name" );

		return bad;

	}

	uint32_t name = peek ( ).text;
	int32_t record = -1;

	at++;

	if ( arrow ) {

		if ( !db.is_pointer ( value.type ) )
			return bad;

		record = db.types [ static_cast < size_t > ( db.strip ( value.type ) ) ].target;

	} else {

		if ( !value.lvalue )
			return bad;

		record = value.type;

	}

	int64_t offset = 0;
	int32_t field = db.member ( record, name, offset );

	if ( field < 0 ) {

		error ( "no member named '", db.names.text ( name ), "'" );

		return bad;

	}

	cvalue out;

	out.ok = value.ok;
	out.value = value.value + offset;
	out.type = db.fields [ static_cast < size_t > ( field ) ].type;
	out.lvalue = true;

	return out;

}

typelib::cvalue typelib::parser::expr_postfix ( cvalue value ) {

	while ( !at_end ( ) ) {

		if ( accept ( mark::ARROW ) ) {

			value = member_access ( value, true );

			continue;

		}

		if ( accept ( mark::DOT ) ) {

			value = member_access ( value, false );

			continue;

		}

		if ( accept ( mark::OPEN_BRACKET ) ) {

			cvalue index = expr_comma ( );

			accept ( mark::CLOSE_BRACKET );

			int32_t base = db.strip ( value.type );
			int32_t element = -1;

			if ( base >= 0 && db.types [ static_cast < size_t > ( base ) ].kind == type_kind::POINTER )
				element = db.types [ static_cast < size_t > ( base ) ].target;
			else if ( base >= 0 && db.types [ static_cast < size_t > ( base ) ].kind == type_kind::ARRAY && value.lvalue )
				element = db.types [ static_cast < size_t > ( base ) ].target;

			if ( element < 0 ) {

				cvalue bad;

				value = bad;

				continue;

			}

			value.value += index.value * db.size_of ( element );
			value.type = element;
			value.lvalue = true;
			value.ok = value.ok && index.ok;

			continue;

		}

		if ( is ( mark::OPEN_PAREN ) ) {

			skip_group ( );
			value.ok = false;
			value.type = -1;
			value.lvalue = false;

			continue;

		}

		if ( is ( mark::INCREMENT ) || is ( mark::DECREMENT ) ) {

			at++;
			value.ok = false;

			continue;

		}

		break;

	}

	return value;

}

typelib::cvalue typelib::parser::offset_of ( ) {

	cvalue bad;

	at++;

	if ( !accept ( mark::OPEN_PAREN ) )
		return bad;

	int32_t open = at - 1;
	int32_t close = matching ( open );
	int32_t current = type_name ( );
	int64_t offset = 0;
	bool ok = accept ( mark::COMMA );

	while ( ok && !at_end ( ) && !is ( mark::CLOSE_PAREN ) ) {

		if ( accept ( mark::DOT ) )
			continue;

		if ( accept ( mark::OPEN_BRACKET ) ) {

			cvalue index = expr_comma ( );

			accept ( mark::CLOSE_BRACKET );

			int32_t base = db.strip ( current );

			if ( base < 0 || db.types [ static_cast < size_t > ( base ) ].kind != type_kind::ARRAY || !index.ok ) {

				ok = false;

				break;

			}

			current = db.types [ static_cast < size_t > ( base ) ].target;
			offset += index.value * db.size_of ( current );

			continue;

		}

		if ( !plain_name ( ) ) {

			ok = false;

			break;

		}

		int64_t inner = 0;
		int32_t field = db.member ( current, peek ( ).text, inner );

		if ( field < 0 ) {

			error ( "no member named '", db.names.text ( peek ( ).text ), "' in offsetof" );
			ok = false;

			break;

		}

		at++;
		offset += inner;
		current = db.fields [ static_cast < size_t > ( field ) ].type;

	}

	at = close < 0 ? tokens.count ( ) : close + 1;

	if ( !ok )
		return bad;

	return integer_value ( offset, true, size_type ( ) );

}

typelib::cvalue typelib::parser::expr_primary ( ) {

	const token site = peek ( );
	cvalue out;

	switch ( site.kind ) {

		case token_kind::NUMBER: {

			at++;

			const char* text = db.names.text ( site.text );
			literal_value number = parse_number ( text, db.names.length ( site.text ) );

			if ( !number.ok ) {

				error_at ( site, "bad number" );

				return out;

			}

			if ( number.floating ) {

				out.ok = true;
				out.value = static_cast < int64_t > ( number.value );
				out.type = db.builtin ( basic::DOUBLE_FLOAT );

				return out;

			}

			bool decimal = !( text [ 0 ] == '0' && db.names.length ( site.text ) > 1 );
			int32_t type = literal_type ( number, decimal );

			return integer_value ( static_cast < int64_t > ( number.value ), db.is_unsigned ( type ), type );

		}

		case token_kind::CHARACTER: {

			at++;

			literal_value number = parse_character ( db.names.text ( site.text ), db.names.length ( site.text ) );

			out = integer_value ( static_cast < int64_t > ( number.value ), false, db.builtin ( basic::PLAIN_INT ) );
			out.ok = number.ok;

			return out;

		}

		case token_kind::STRING: {

			int64_t units = 0;
			int32_t unit = 1;

			while ( peek ( ).kind == token_kind::STRING ) {

				int32_t kind = 1;

				units += string_units ( db.names.text ( peek ( ).text ), db.names.length ( peek ( ).text ), kind ) - 1;

				if ( kind != 1 )
					unit = kind;

				at++;

			}

			int32_t element = db.builtin ( basic::PLAIN_CHAR );

			if ( unit == 0 )
				element = db.find_typedef ( "wchar_t" ) >= 0 ? db.find_typedef ( "wchar_t" ) : db.builtin ( basic::UNSIGNED_SHORT );
			else if ( unit == 2 )
				element = db.builtin ( basic::UNSIGNED_SHORT );
			else if ( unit == 4 )
				element = db.builtin ( basic::UNSIGNED_INT );

			out.ok = true;
			out.lvalue = true;
			out.type = db.array_of ( element, units + 1 );

			return out;

		}

		case token_kind::NAME: {

			keyword found = word ( );

			if ( found != keyword::NONE && found < keyword::NAMESPACE_WORD ) {

				error_at ( site, "unexpected keyword in an expression" );

				return out;

			}

			at++;

			int32_t constant = db.constant_named ( site.text );

			if ( constant >= 0 ) {

				const constant_entry& entry = db.constants [ static_cast < size_t > ( constant ) ];
				int32_t type = entry.owner >= 0 ? entry.owner : db.builtin ( basic::PLAIN_INT );

				out.ok = true;
				out.value = entry.value;
				out.type = type;
				out.is_unsigned = db.is_unsigned ( type );

				return out;

			}

			if ( db.names.is ( site.text, "__builtin_constant_p" ) && is ( mark::OPEN_PAREN ) ) {

				skip_group ( );

				return integer_value ( 0, false, db.builtin ( basic::PLAIN_INT ) );

			}

			if ( db.names.is ( site.text, "__builtin_expect" ) && accept ( mark::OPEN_PAREN ) ) {

				int32_t open = at - 1;
				cvalue value = expr_conditional ( );
				int32_t close = matching ( open );

				at = close < 0 ? tokens.count ( ) : close + 1;

				return value;

			}

			error_at ( site, "'", db.names.text ( site.text ), "' is not a constant" );

			return out;

		}

		case token_kind::PUNCT:

			if ( site.punct == mark::OPEN_PAREN ) {

				at++;
				out = expr_comma ( );

				if ( !accept ( mark::CLOSE_PAREN ) ) {

					error ( "expected ')'" );
					out.ok = false;

				}

				return out;

			}

			if ( site.punct == mark::CLOSE_PAREN || site.punct == mark::CLOSE_BRACKET || site.punct == mark::CLOSE_BRACE || site.punct == mark::SEMICOLON || site.punct == mark::COMMA ) {

				error_at ( site, "expected an expression" );

				return out;

			}

			at++;
			error_at ( site, "expected an expression" );

			return out;

		default:

			if ( !at_end ( ) )
				at++;

			error_at ( site, "expected an expression" );

			return out;

	}

}
