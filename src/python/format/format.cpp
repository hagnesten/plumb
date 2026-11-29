#include "python/format/format.h"
#include "python/dict/dict.h"
#include "python/floats/floats.h"
#include "python/operators/operators.h"

void python::append_text ( base::list < wchar_t >& out, const wchar_t* text, int32_t length ) {

	for ( int32_t i = 0; length < 0 ? text [ i ] != 0 : i < length; i++ )
		out.push ( text [ i ] );

}

void python::append_integer ( base::list < wchar_t >& out, int64_t number ) {

	wchar_t digits [ 24 ];
	int32_t n = 0;
	uint64_t magnitude = number < 0 ? static_cast < uint64_t > ( 0 ) - static_cast < uint64_t > ( number ) : static_cast < uint64_t > ( number );

	do {

		digits [ n++ ] = static_cast < wchar_t > ( L'0' + magnitude % 10 );
		magnitude /= 10;

	} while ( magnitude );

	if ( number < 0 )
		out.push ( L'-' );

	while ( n )
		out.push ( digits [ --n ] );

}

void python::quote_text ( const str_object* text, base::list < wchar_t >& out ) {

	bool single = false;
	bool twin = false;

	for ( int32_t i = 0; i < text->size ( ); i++ ) {

		single = single || text->chars [ static_cast < size_t > ( i ) ] == L'\'';
		twin = twin || text->chars [ static_cast < size_t > ( i ) ] == L'"';

	}

	wchar_t quote = single && !twin ? L'"' : L'\'';

	out.push ( quote );

	for ( int32_t i = 0; i < text->size ( ); i++ ) {

		wchar_t c = text->chars [ static_cast < size_t > ( i ) ];

		if ( c == quote || c == L'\\' ) {

			out.push ( L'\\' );
			out.push ( c );

		} else if ( c == L'\n' )
			append_text ( out, L"\\n" );
		else if ( c == L'\r' )
			append_text ( out, L"\\r" );
		else if ( c == L'\t' )
			append_text ( out, L"\\t" );
		else if ( c < 0x20 || c == 0x7F ) {

			const wchar_t* hex = L"0123456789abcdef";

			append_text ( out, L"\\x" );
			out.push ( hex [ ( c >> 4 ) & 0xF ] );
			out.push ( hex [ c & 0xF ] );

		} else
			out.push ( c );

	}

	out.push ( quote );

}

void python::group_digits ( base::list < wchar_t >& digits, wchar_t separator, int32_t every ) {

	base::list < wchar_t > grouped;
	int32_t count = digits.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( i > 0 && ( count - i ) % every == 0 )
			grouped.push ( separator );

		grouped.push ( digits [ static_cast < size_t > ( i ) ] );

	}

	digits = base::move ( grouped );

}

bool python::parse_spec ( const wchar_t* text, int32_t length, format_spec& out ) {

	int32_t at = 0;

	auto is_align = [ ] ( wchar_t c ) {

		return c == L'<' || c == L'>' || c == L'^' || c == L'=';

	};

	if ( length >= 2 && is_align ( text [ 1 ] ) ) {

		out.fill = text [ 0 ];
		out.align = text [ 1 ];
		at = 2;

	} else if ( length >= 1 && is_align ( text [ 0 ] ) ) {

		out.align = text [ 0 ];
		at = 1;

	}

	if ( at < length && ( text [ at ] == L'+' || text [ at ] == L'-' || text [ at ] == L' ' ) )
		out.sign = text [ at++ ];

	if ( at < length && text [ at ] == L'#' ) {

		out.alternate = true;
		at++;

	}

	if ( at < length && text [ at ] == L'0' ) {

		out.zero = true;
		at++;

	}

	if ( at < length && text [ at ] >= L'0' && text [ at ] <= L'9' ) {

		out.width = 0;

		while ( at < length && text [ at ] >= L'0' && text [ at ] <= L'9' )
			out.width = out.width * 10 + ( text [ at++ ] - L'0' );

	}

	if ( at < length && ( text [ at ] == L',' || text [ at ] == L'_' ) )
		out.grouping = text [ at++ ];

	if ( at < length && text [ at ] == L'.' ) {

		at++;
		out.precision = 0;

		if ( at >= length || text [ at ] < L'0' || text [ at ] > L'9' )
			return false;

		while ( at < length && text [ at ] >= L'0' && text [ at ] <= L'9' )
			out.precision = out.precision * 10 + ( text [ at++ ] - L'0' );

	}

	if ( at < length )
		out.type = text [ at++ ];

	return at == length;

}

void python::pad_text ( const wchar_t* body, int32_t length, const format_spec& spec, wchar_t fallback, base::list < wchar_t >& out ) {

	wchar_t align = spec.align ? spec.align : fallback;
	int32_t padding = spec.width > length ? spec.width - length : 0;
	int32_t left = 0;

	if ( align == L'>' )
		left = padding;
	else if ( align == L'^' )
		left = padding / 2;

	for ( int32_t i = 0; i < left; i++ )
		out.push ( spec.fill );

	append_text ( out, body, length );

	for ( int32_t i = left; i < padding; i++ )
		out.push ( spec.fill );

}

bool python::interpreter::stringify ( const value& item, base::list < wchar_t >& out, bool quoted ) {

	switch ( item.tag ) {

		case kind::EMPTY:
		case kind::NONE:
			append_text ( out, L"None" );
			return true;

		case kind::BOOL:
			append_text ( out, item.number ? L"True" : L"False" );
			return true;

		case kind::INT:
			append_integer ( out, item.number );
			return true;

		case kind::FLOAT:
			float_repr ( item.decimal, out );
			return true;

		default:
			break;

	}

	if ( format_depth > 60 ) {

		append_text ( out, L"..." );

		return true;

	}

	switch ( item.item->type ) {

		case shape::BIG:
			big_to_text ( as_big ( item )->number, 10, false, out );
			return true;

		case shape::STR:

			if ( quoted )
				quote_text ( as_str ( item ), out );
			else
				append_text ( out, as_str ( item )->text ( ), as_str ( item )->size ( ) );

			return true;

		case shape::BYTES: {

			const bytes_object* data = as_bytes ( item );
			bool single = false;
			bool twin = false;

			for ( uint8_t c : data->data ) {

				single = single || c == '\'';
				twin = twin || c == '"';

			}

			wchar_t quote = single && !twin ? L'"' : L'\'';

			out.push ( L'b' );
			out.push ( quote );

			for ( uint8_t c : data->data ) {

				if ( c == quote || c == '\\' ) {

					out.push ( L'\\' );
					out.push ( c );

				} else if ( c == '\n' )
					append_text ( out, L"\\n" );
				else if ( c == '\r' )
					append_text ( out, L"\\r" );
				else if ( c == '\t' )
					append_text ( out, L"\\t" );
				else if ( c < 0x20 || c >= 0x7F ) {

					const wchar_t* hex = L"0123456789abcdef";

					append_text ( out, L"\\x" );
					out.push ( hex [ c >> 4 ] );
					out.push ( hex [ c & 0xF ] );

				} else
					out.push ( c );

			}

			out.push ( quote );

			return true;

		}

		case shape::LIST:
		case shape::TUPLE: {

			bool tuple = item.item->type == shape::TUPLE;
			const sequence_object* items = as_sequence ( item );

			out.push ( tuple ? L'(' : L'[' );
			format_depth++;

			for ( int32_t i = 0; i < items->items.count ( ); i++ ) {

				if ( i )
					append_text ( out, L", " );

				value element = items->items [ static_cast < size_t > ( i ) ];

				if ( element.tag == kind::OBJECT && element.item == item.item )
					append_text ( out, tuple ? L"(...)" : L"[...]" );
				else if ( !stringify ( element, out, true ) ) {

					format_depth--;

					return false;

				}

			}

			format_depth--;

			if ( tuple && items->items.count ( ) == 1 )
				out.push ( L',' );

			out.push ( tuple ? L')' : L']' );

			return true;

		}

		case shape::DICT:
		case shape::SET: {

			bool set = item.item->type == shape::SET;
			const table& map = as_dict ( item )->map;

			if ( set && map.live == 0 ) {

				append_text ( out, L"set()" );

				return true;

			}

			out.push ( L'{' );
			format_depth++;

			bool first = true;

			for ( int32_t i = 0; i < map.entries.count ( ); i++ ) {

				const entry& part = map.entries [ static_cast < size_t > ( i ) ];

				if ( part.key.empty ( ) )
					continue;

				if ( !first )
					append_text ( out, L", " );

				first = false;

				value key = part.key;
				value element = part.item;

				if ( !stringify ( key, out, true ) ) {

					format_depth--;

					return false;

				}

				if ( !set ) {

					append_text ( out, L": " );

					if ( element.tag == kind::OBJECT && element.item == item.item )
						append_text ( out, L"{...}" );
					else if ( !stringify ( element, out, true ) ) {

						format_depth--;

						return false;

					}

				}

			}

			format_depth--;
			out.push ( L'}' );

			return true;

		}

		case shape::FUNCTION:
			append_text ( out, L"<function " );
			append_text ( out, code.name_text ( code.functions [ static_cast < size_t > ( static_cast < function_object* > ( item.item )->definition ) ].name ) );
			out.push ( L'>' );
			return true;

		case shape::BUILTIN: {

			const builtin_object* builtin = static_cast < const builtin_object* > ( item.item );

			append_text ( out, builtin->self.empty ( ) ? L"<built-in function " : L"<built-in method " );

			if ( builtin->name == W_HOST_CALL && builtin->label.is ( shape::STR ) )
				append_text ( out, as_str ( builtin->label )->text ( ) );
			else
				append_text ( out, code.name_text ( builtin->name ) );

			out.push ( L'>' );

			return true;

		}

		case shape::CLASS: {

			const class_object* owner = as_class ( item );

			append_text ( out, L"<class '" );

			if ( owner->native < 0 )
				append_text ( out, L"__main__." );

			append_text ( out, as_str ( owner->name )->text ( ) );
			append_text ( out, L"'>" );

			return true;

		}

		case shape::INSTANCE: {

			instance_object* instance = as_instance ( item );
			value owner = instance->owner;
			value result;
			bool found = false;
			arguments none;

			format_depth++;

			bool ok = dunder ( item, quoted ? W_D_REPR : W_D_STR, none, result, found );

			if ( ok && !found && !quoted )
				ok = dunder ( item, W_D_REPR, none, result, found );

			format_depth--;

			if ( !ok )
				return false;

			if ( found ) {

				if ( !result.is ( shape::STR ) )
					return type_error ( quoted ? L"__repr__ returned non-string" : L"__str__ returned non-string" );

				append_text ( out, as_str ( result )->text ( ), as_str ( result )->size ( ) );

				return true;

			}

			const class_object* made_class = as_class ( owner );

			if ( made_class->exception ) {

				const entry* args = find_text ( instance->attributes, as_str ( code.names [ W_ARGS ] ) );
				value given = args ? args->item : make_tuple ( );
				int32_t count = given.is ( shape::TUPLE ) ? as_sequence ( given )->items.count ( ) : 0;

				if ( quoted ) {

					append_text ( out, as_str ( made_class->name )->text ( ) );
					out.push ( L'(' );

					for ( int32_t i = 0; i < count; i++ ) {

						if ( i )
							append_text ( out, L", " );

						if ( !stringify ( as_sequence ( given )->items [ static_cast < size_t > ( i ) ], out, true ) )
							return false;

					}

					out.push ( L')' );

					return true;

				}

				if ( count == 0 )
					return true;

				if ( count == 1 ) {

					bool key_error = is_subclass ( owner, natives [ W_KEY_ERROR ] );

					return stringify ( as_sequence ( given )->items [ 0 ], out, key_error );

				}

				return stringify ( given, out, true );

			}

			append_text ( out, L"<__main__." );
			append_text ( out, as_str ( made_class->name )->text ( ) );
			append_text ( out, L" object>" );

			return true;

		}

		case shape::METHOD:
			append_text ( out, L"<bound method>" );
			return true;

		case shape::RANGE: {

			const range_object* r = static_cast < const range_object* > ( item.item );

			append_text ( out, L"range(" );
			append_integer ( out, r->start );
			append_text ( out, L", " );
			append_integer ( out, r->stop );

			if ( r->step != 1 ) {

				append_text ( out, L", " );
				append_integer ( out, r->step );

			}

			out.push ( L')' );

			return true;

		}

		case shape::GENERATOR:
			append_text ( out, L"<generator object>" );
			return true;

		case shape::ITERATOR:
			append_text ( out, L"<iterator object>" );
			return true;

		case shape::MODULE:
			append_text ( out, L"<module '" );
			append_text ( out, as_str ( static_cast < module_object* > ( item.item )->name )->text ( ) );
			append_text ( out, L"'>" );
			return true;

		case shape::SLICE: {

			const slice_object* s = static_cast < const slice_object* > ( item.item );

			append_text ( out, L"slice(" );

			if ( !stringify ( s->start, out, true ) )
				return false;

			append_text ( out, L", " );

			if ( !stringify ( s->stop, out, true ) )
				return false;

			append_text ( out, L", " );

			if ( !stringify ( s->step, out, true ) )
				return false;

			out.push ( L')' );

			return true;

		}

		default:
			append_text ( out, L"<object>" );
			return true;

	}

}

bool python::interpreter::format_number ( const value& item, const wchar_t* spec_text, int32_t length, base::list < wchar_t >& out ) {

	format_spec spec;

	if ( !parse_spec ( spec_text, length, spec ) )
		return raise_text ( W_VALUE_ERROR, L"Invalid format specifier" );

	if ( spec.zero && !spec.align ) {

		spec.fill = L'0';
		spec.align = L'=';

	}

	bool negative = false;
	base::list < wchar_t > prefix;
	base::list < wchar_t > body;
	wchar_t type = spec.type;

	if ( is_integer ( item ) && ( type == 0 || type == L'd' || type == L'n' || type == L'x' || type == L'X' || type == L'o' || type == L'b' || type == L'c' ) ) {

		big number;

		to_big ( item, number );
		negative = number.negative;
		number.negative = false;

		if ( type == L'c' ) {

			int64_t code_point = 0;

			if ( !big_fits ( number, code_point ) || code_point > 0xFFFF )
				return raise_text ( W_OVERFLOW_ERROR, L"%c arg not in range" );

			body.push ( static_cast < wchar_t > ( code_point ) );
			negative = false;

		} else {

			int32_t radix = type == L'x' || type == L'X' ? 16 : ( type == L'o' ? 8 : ( type == L'b' ? 2 : 10 ) );

			big_to_text ( number, radix, type == L'X', body );

			if ( spec.grouping )
				group_digits ( body, spec.grouping, radix == 10 ? 3 : 4 );

			if ( spec.alternate && radix != 10 ) {

				prefix.push ( L'0' );
				prefix.push ( type == L'X' ? L'X' : ( type == L'x' ? L'x' : ( type == L'o' ? L'o' : L'b' ) ) );

			}

		}

	} else if ( is_number ( item ) && ( type == 0 || type == L'f' || type == L'F' || type == L'e' || type == L'E' || type == L'g' || type == L'G' || type == L'%' ) ) {

		double number = 0.0;

		if ( !to_float ( item, number ) )
			return false;

		negative = float_negative ( number ) && !float_nan ( number );

		double magnitude = negative ? -number : number;

		if ( type == 0 && spec.precision < 0 && item.tag == kind::FLOAT )
			float_format ( magnitude, L'r', -1, false, body );
		else if ( type == 0 && item.tag != kind::FLOAT && spec.precision < 0 )
			float_format ( magnitude, L'r', -1, false, body );
		else
			float_format ( magnitude, type == 0 ? L'0' : type, spec.precision, spec.alternate, body );

		if ( spec.grouping && float_finite ( number ) ) {

			base::list < wchar_t > whole;
			base::list < wchar_t > tail;
			int32_t i = 0;

			for ( ; i < body.count ( ) && body [ static_cast < size_t > ( i ) ] >= L'0' && body [ static_cast < size_t > ( i ) ] <= L'9'; i++ )
				whole.push ( body [ static_cast < size_t > ( i ) ] );

			for ( ; i < body.count ( ); i++ )
				tail.push ( body [ static_cast < size_t > ( i ) ] );

			group_digits ( whole, spec.grouping, 3 );
			body = base::move ( whole );

			for ( wchar_t c : tail )
				body.push ( c );

		}

	} else {

		base::list < wchar_t > message;

		append_text ( message, L"Unknown format code '" );
		message.push ( type ? type : L'?' );
		append_text ( message, L"' for object of type '" );
		append_text ( message, type_name ( item ) );
		message.push ( L'\'' );
		message.push ( 0 );

		return raise_text ( W_VALUE_ERROR, message.data ( ) );

	}

	base::list < wchar_t > sign;

	if ( negative )
		sign.push ( L'-' );
	else if ( spec.sign == L'+' )
		sign.push ( L'+' );
	else if ( spec.sign == L' ' )
		sign.push ( L' ' );

	int32_t total = sign.count ( ) + prefix.count ( ) + body.count ( );
	wchar_t align = spec.align ? spec.align : L'>';

	if ( align == L'=' ) {

		append_text ( out, sign.data ( ), sign.count ( ) );
		append_text ( out, prefix.data ( ), prefix.count ( ) );

		for ( int32_t i = total; i < spec.width; i++ )
			out.push ( spec.fill );

		append_text ( out, body.data ( ), body.count ( ) );

		return true;

	}

	base::list < wchar_t > whole;

	append_text ( whole, sign.data ( ), sign.count ( ) );
	append_text ( whole, prefix.data ( ), prefix.count ( ) );
	append_text ( whole, body.data ( ), body.count ( ) );
	spec.align = align;
	pad_text ( whole.data ( ), whole.count ( ), spec, L'>', out );

	return true;

}

bool python::interpreter::format_value ( const value& item, const wchar_t* spec, int32_t length, base::list < wchar_t >& out ) {

	if ( length == 0 )
		return stringify ( item, out, false );

	if ( is_number ( item ) )
		return format_number ( item, spec, length, out );

	format_spec parsed;

	if ( !parse_spec ( spec, length, parsed ) || ( parsed.type && parsed.type != L's' ) )
		return raise_text ( W_VALUE_ERROR, L"Invalid format specifier for this type" );

	base::list < wchar_t > text;

	if ( !stringify ( item, text, false ) )
		return false;

	int32_t size = text.count ( );

	if ( parsed.precision >= 0 && parsed.precision < size )
		size = parsed.precision;

	pad_text ( text.data ( ), size, parsed, L'<', out );

	return true;

}

bool python::interpreter::percent_format ( const value& pattern, const value& given, value& out ) {

	const str_object* text = as_str ( pattern );
	base::list < wchar_t > result;
	base::list < value > args;
	bool mapping = given.is ( shape::DICT );
	int32_t next = 0;

	if ( given.is ( shape::TUPLE ) )
		args = as_sequence ( given )->items;
	else
		args.push ( given );

	for ( int32_t i = 0; i < text->size ( ); i++ ) {

		wchar_t c = text->chars [ static_cast < size_t > ( i ) ];

		if ( c != L'%' ) {

			result.push ( c );

			continue;

		}

		i++;

		if ( i >= text->size ( ) )
			return raise_text ( W_VALUE_ERROR, L"incomplete format" );

		if ( text->chars [ static_cast < size_t > ( i ) ] == L'%' ) {

			result.push ( L'%' );

			continue;

		}

		value argument;
		bool have = false;

		if ( text->chars [ static_cast < size_t > ( i ) ] == L'(' ) {

			int32_t start = ++i;

			while ( i < text->size ( ) && text->chars [ static_cast < size_t > ( i ) ] != L')' )
				i++;

			if ( !mapping )
				return type_error ( L"format requires a mapping" );

			value key = make_str ( text->text ( ) + start, i - start );
			bool found = false;

			if ( !table_get ( as_dict ( given )->map, key, argument, found ) )
				return false;

			if ( !found )
				return raise_value ( new_exception ( W_KEY_ERROR, key ) );

			have = true;
			i++;

		}

		base::list < wchar_t > spec;
		bool left = false;
		bool zero = false;
		wchar_t sign = 0;
		bool alternate = false;

		for ( ; i < text->size ( ); i++ ) {

			wchar_t flag = text->chars [ static_cast < size_t > ( i ) ];

			if ( flag == L'-' )
				left = true;
			else if ( flag == L'0' )
				zero = true;
			else if ( flag == L'+' || flag == L' ' )
				sign = flag;
			else if ( flag == L'#' )
				alternate = true;
			else
				break;

		}

		if ( left )
			spec.push ( L'<' );

		if ( sign )
			spec.push ( sign );

		if ( alternate )
			spec.push ( L'#' );

		if ( zero && !left )
			spec.push ( L'0' );

		while ( i < text->size ( ) && text->chars [ static_cast < size_t > ( i ) ] >= L'0' && text->chars [ static_cast < size_t > ( i ) ] <= L'9' )
			spec.push ( text->chars [ static_cast < size_t > ( i++ ) ] );

		if ( i < text->size ( ) && text->chars [ static_cast < size_t > ( i ) ] == L'.' ) {

			spec.push ( L'.' );
			i++;

			while ( i < text->size ( ) && text->chars [ static_cast < size_t > ( i ) ] >= L'0' && text->chars [ static_cast < size_t > ( i ) ] <= L'9' )
				spec.push ( text->chars [ static_cast < size_t > ( i++ ) ] );

		}

		if ( i >= text->size ( ) )
			return raise_text ( W_VALUE_ERROR, L"incomplete format" );

		wchar_t conversion = text->chars [ static_cast < size_t > ( i ) ];

		if ( !have ) {

			if ( mapping )
				argument = given;
			else {

				if ( next >= args.count ( ) )
					return type_error ( L"not enough arguments for format string" );

				argument = args [ static_cast < size_t > ( next++ ) ];

			}

		}

		if ( conversion == L's' || conversion == L'r' || conversion == L'a' ) {

			base::list < wchar_t > converted;

			if ( !stringify ( argument, converted, conversion != L's' ) )
				return false;

			format_spec parsed;

			parse_spec ( spec.data ( ), spec.count ( ), parsed );

			int32_t size = converted.count ( );

			if ( parsed.precision >= 0 && parsed.precision < size )
				size = parsed.precision;

			pad_text ( converted.data ( ), size, parsed, L'>', result );

			continue;

		}

		if ( conversion == L'd' || conversion == L'i' || conversion == L'u' ) {

			if ( argument.tag == kind::FLOAT ) {

				big whole;

				if ( !big_from_double ( whole, argument.decimal ) )
					return raise_text ( W_VALUE_ERROR, L"cannot convert float to integer" );

				argument = big_value ( whole );

			}

			conversion = L'd';

		}

		if ( conversion == L'c' && argument.is ( shape::STR ) ) {

			format_spec parsed;

			parse_spec ( spec.data ( ), spec.count ( ), parsed );
			pad_text ( as_str ( argument )->text ( ), as_str ( argument )->size ( ), parsed, L'>', result );

			continue;

		}

		if ( !is_number ( argument ) )
			return type_error ( L"%", L"format: a number is required, not ", type_name ( argument ) );

		spec.push ( conversion );

		if ( !format_number ( argument, spec.data ( ), spec.count ( ), result ) )
			return false;

	}

	if ( !mapping && next < args.count ( ) && given.is ( shape::TUPLE ) )
		return type_error ( L"not all arguments converted during string formatting" );

	out = text_value ( result );

	return true;

}

bool python::interpreter::format_method ( const value& pattern, const arguments& given, value& out ) {

	const str_object* text = as_str ( pattern );
	base::list < wchar_t > result;
	int32_t automatic = 0;

	for ( int32_t i = 0; i < text->size ( ); i++ ) {

		wchar_t c = text->chars [ static_cast < size_t > ( i ) ];

		if ( c == L'{' && i + 1 < text->size ( ) && text->chars [ static_cast < size_t > ( i + 1 ) ] == L'{' ) {

			result.push ( L'{' );
			i++;

			continue;

		}

		if ( c == L'}' ) {

			if ( i + 1 < text->size ( ) && text->chars [ static_cast < size_t > ( i + 1 ) ] == L'}' )
				i++;

			result.push ( L'}' );

			continue;

		}

		if ( c != L'{' ) {

			result.push ( c );

			continue;

		}

		int32_t start = ++i;
		int32_t nest = 0;

		while ( i < text->size ( ) && ( text->chars [ static_cast < size_t > ( i ) ] != L'}' || nest > 0 ) ) {

			if ( text->chars [ static_cast < size_t > ( i ) ] == L'{' )
				nest++;
			else if ( text->chars [ static_cast < size_t > ( i ) ] == L'}' )
				nest--;

			i++;

		}

		if ( i >= text->size ( ) )
			return raise_text ( W_VALUE_ERROR, L"Single '{' encountered in format string" );

		const wchar_t* field = text->text ( ) + start;
		int32_t length = i - start;
		int32_t name_end = 0;

		while ( name_end < length && field [ name_end ] != L'!' && field [ name_end ] != L':' && field [ name_end ] != L'.' && field [ name_end ] != L'[' )
			name_end++;

		value item;

		if ( name_end == 0 || ( field [ 0 ] >= L'0' && field [ 0 ] <= L'9' ) ) {

			int32_t index = 0;

			if ( name_end == 0 )
				index = automatic++;
			else {

				for ( int32_t k = 0; k < name_end; k++ )
					index = index * 10 + ( field [ k ] - L'0' );

			}

			if ( index >= given.count )
				return raise_text ( W_INDEX_ERROR, L"Replacement index out of range for positional args tuple" );

			item = given.items [ index ];

		} else {

			int32_t name = code.intern ( field, name_end );
			bool found = false;

			for ( int32_t k = 0; k < given.named_count && !found; k++ ) {

				if ( given.names [ k ] == name ) {

					item = given.named [ k ];
					found = true;

				}

			}

			if ( !found )
				return raise_value ( new_exception ( W_KEY_ERROR, make_str ( field, name_end ) ) );

		}

		int32_t at = name_end;

		while ( at < length && ( field [ at ] == L'.' || field [ at ] == L'[' ) ) {

			if ( field [ at ] == L'.' ) {

				int32_t begin = ++at;

				while ( at < length && field [ at ] != L'.' && field [ at ] != L'[' && field [ at ] != L'!' && field [ at ] != L':' )
					at++;

				value next;

				if ( !get_attribute ( item, code.intern ( field + begin, at - begin ), next ) )
					return false;

				item = next;

				continue;

			}

			int32_t begin = ++at;

			while ( at < length && field [ at ] != L']' )
				at++;

			value key;
			bool digits = at > begin;

			for ( int32_t k = begin; k < at; k++ )
				digits = digits && field [ k ] >= L'0' && field [ k ] <= L'9';

			if ( digits ) {

				int64_t number = 0;

				for ( int32_t k = begin; k < at; k++ )
					number = number * 10 + ( field [ k ] - L'0' );

				key = value::integer ( number );

			} else
				key = make_str ( field + begin, at - begin );

			value next;

			if ( !get_item ( item, key, next ) )
				return false;

			item = next;
			at++;

		}

		if ( at < length && field [ at ] == L'!' ) {

			wchar_t conversion = at + 1 < length ? field [ at + 1 ] : 0;
			base::list < wchar_t > converted;

			if ( !stringify ( item, converted, conversion != L's' ) )
				return false;

			item = text_value ( converted );
			at += 2;

		}

		base::list < wchar_t > spec;

		if ( at < length && field [ at ] == L':' ) {

			for ( int32_t k = at + 1; k < length; k++ ) {

				if ( field [ k ] != L'{' ) {

					spec.push ( field [ k ] );

					continue;

				}

				int32_t inner_start = k;

				while ( k < length && field [ k ] != L'}' )
					k++;

				value inner_pattern = make_str ( field + inner_start, k - inner_start + 1 );
				value expanded;
				arguments inner_given = given;

				if ( !format_method ( inner_pattern, inner_given, expanded ) )
					return false;

				append_text ( spec, as_str ( expanded )->text ( ), as_str ( expanded )->size ( ) );

			}

		}

		if ( !format_value ( item, spec.data ( ), spec.count ( ), result ) )
			return false;

	}

	out = text_value ( result );

	return true;

}
