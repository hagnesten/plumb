#include "demangle/rust/parser/parser.h"

const char* demangle::rust::basic_type ( char tag ) {

	switch ( tag ) {

		case 'a': return "i8";
		case 'b': return "bool";
		case 'c': return "char";
		case 'd': return "f64";
		case 'e': return "str";
		case 'f': return "f32";
		case 'h': return "u8";
		case 'i': return "isize";
		case 'j': return "usize";
		case 'l': return "i32";
		case 'm': return "u32";
		case 'n': return "i128";
		case 'o': return "u128";
		case 's': return "i16";
		case 't': return "u16";
		case 'u': return "()";
		case 'v': return "...";
		case 'x': return "i64";
		case 'y': return "u64";
		case 'z': return "!";
		case 'p': return "_";
		default: return nullptr;

	}

}

bool demangle::rust::signed_integer ( char tag ) {

	return tag == 'a' || tag == 's' || tag == 'l' || tag == 'x' || tag == 'n' || tag == 'i';

}

bool demangle::rust::unsigned_integer ( char tag ) {

	return tag == 'h' || tag == 't' || tag == 'm' || tag == 'y' || tag == 'o' || tag == 'j';

}

int32_t demangle::rust::hex_value ( char value ) {

	if ( value >= '0' && value <= '9' )
		return value - '0';

	if ( value >= 'a' && value <= 'f' )
		return value - 'a' + 10;

	return -1;

}

int32_t demangle::rust::puny_digit ( char value ) {

	if ( value >= 'a' && value <= 'z' )
		return value - 'a';

	if ( value >= '0' && value <= '9' )
		return value - '0' + 26;

	return -1;

}

uint32_t demangle::rust::puny_adapt ( uint32_t delta, uint32_t points, bool first ) {

	delta = first ? delta / 700 : delta / 2;
	delta += delta / points;

	uint32_t k = 0;

	while ( delta > ( ( 36 - 1 ) * 26 ) / 2 ) {

		delta /= 36 - 1;
		k += 36;

	}

	return k + ( 36 * delta ) / ( delta + 38 );

}

demangle::rust::parser::parser ( const char* text, int32_t length, bool brief ) : text ( text ), length ( length ), brief ( brief ) {

}

char demangle::rust::parser::peek ( ) const {

	return at < length ? text [ at ] : 0;

}

bool demangle::rust::parser::eat ( char value ) {

	if ( peek ( ) != value || !value )
		return false;

	at++;

	return true;

}

char demangle::rust::parser::next ( ) {

	if ( at >= length ) {

		failed = true;

		return 0;

	}

	return text [ at++ ];

}

bool demangle::rust::parser::fail ( ) {

	failed = true;

	return false;

}

void demangle::rust::parser::emit ( const char* value ) {

	for ( ; value && *value; value++ )
		emit ( static_cast < wchar_t > ( static_cast < uint8_t > ( *value ) ) );

}

void demangle::rust::parser::emit ( wchar_t value ) {

	if ( quiet )
		return;

	if ( out.count ( ) >= output_limit ) {

		failed = true;

		return;

	}

	out.push ( value );

}

void demangle::rust::parser::emit_number ( uint64_t value ) {

	char digits [ 24 ];
	int32_t count = 0;

	do {

		digits [ count++ ] = static_cast < char > ( '0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		emit ( static_cast < wchar_t > ( digits [ --count ] ) );

}

void demangle::rust::parser::emit_code_point ( uint32_t value ) {

	if ( value >= 0x10000 && value <= 0x10FFFF ) {

		value -= 0x10000;
		emit ( static_cast < wchar_t > ( 0xD800 + ( value >> 10 ) ) );
		emit ( static_cast < wchar_t > ( 0xDC00 + ( value & 0x3FF ) ) );

		return;

	}

	if ( value > 0x10FFFF || ( value >= 0xD800 && value <= 0xDFFF ) )
		value = 0xFFFD;

	emit ( static_cast < wchar_t > ( value ) );

}

bool demangle::rust::parser::integer62 ( uint64_t& value ) {

	if ( eat ( '_' ) ) {

		value = 0;

		return true;

	}

	uint64_t total = 0;

	while ( true ) {

		char c = next ( );
		uint64_t digit = 0;

		if ( c == '_' )
			break;

		if ( c >= '0' && c <= '9' )
			digit = static_cast < uint64_t > ( c - '0' );
		else if ( c >= 'a' && c <= 'z' )
			digit = static_cast < uint64_t > ( c - 'a' + 10 );
		else if ( c >= 'A' && c <= 'Z' )
			digit = static_cast < uint64_t > ( c - 'A' + 36 );
		else
			return fail ( );

		if ( total > ( ~0ull - digit ) / 62 )
			return fail ( );

		total = total * 62 + digit;

	}

	if ( total == ~0ull )
		return fail ( );

	value = total + 1;

	return true;

}

bool demangle::rust::parser::optional62 ( char tag, uint64_t& value ) {

	value = 0;

	if ( !eat ( tag ) )
		return true;

	if ( !integer62 ( value ) || value == ~0ull )
		return fail ( );

	value++;

	return true;

}

bool demangle::rust::parser::decimal ( uint64_t& value ) {

	char c = peek ( );

	if ( c < '0' || c > '9' )
		return fail ( );

	if ( c == '0' ) {

		at++;
		value = 0;

		return true;

	}

	uint64_t total = 0;

	while ( peek ( ) >= '0' && peek ( ) <= '9' ) {

		uint64_t digit = static_cast < uint64_t > ( next ( ) - '0' );

		if ( total > ( ~0ull - digit ) / 10 )
			return fail ( );

		total = total * 10 + digit;

	}

	value = total;

	return true;

}

bool demangle::rust::parser::read_identifier ( identifier& value ) {

	value.punycode = eat ( 'u' );

	uint64_t size = 0;

	if ( !decimal ( size ) )
		return false;

	eat ( '_' );

	if ( size > static_cast < uint64_t > ( length - at ) )
		return fail ( );

	value.text = text + at;
	value.length = static_cast < int32_t > ( size );
	at += value.length;

	return true;

}

bool demangle::rust::parser::emit_identifier ( const identifier& value ) {

	if ( value.punycode )
		return emit_punycode ( value );

	for ( int32_t i = 0; i < value.length; i++ )
		emit ( static_cast < wchar_t > ( static_cast < uint8_t > ( value.text [ i ] ) ) );

	return true;

}

bool demangle::rust::parser::emit_punycode ( const identifier& value ) {

	constexpr int32_t capacity = 512;
	uint32_t points [ capacity ];
	int32_t count = 0;
	int32_t split = -1;

	for ( int32_t i = 0; i < value.length; i++ ) {

		if ( value.text [ i ] == '_' )
			split = i;

	}

	int32_t cursor = 0;

	if ( split >= 0 ) {

		for ( ; cursor < split; cursor++ ) {

			if ( count >= capacity )
				return fail ( );

			points [ count++ ] = static_cast < uint8_t > ( value.text [ cursor ] );

		}

		cursor = split + 1;

	}

	uint32_t n = 128;
	uint32_t bias = 72;
	uint32_t index = 0;
	bool first = true;

	while ( cursor < value.length ) {

		uint32_t previous = index;
		uint32_t weight = 1;

		for ( uint32_t k = 36; ; k += 36 ) {

			if ( cursor >= value.length )
				return fail ( );

			int32_t digit = puny_digit ( value.text [ cursor++ ] );

			if ( digit < 0 )
				return fail ( );

			uint64_t step = static_cast < uint64_t > ( digit ) * weight;

			if ( step > 0xFFFFFFFFull - index )
				return fail ( );

			index += static_cast < uint32_t > ( step );

			uint32_t threshold = k <= bias ? 1 : ( k >= bias + 26 ? 26 : k - bias );

			if ( static_cast < uint32_t > ( digit ) < threshold )
				break;

			uint64_t grown = static_cast < uint64_t > ( weight ) * ( 36 - threshold );

			if ( grown > 0xFFFFFFFFull )
				return fail ( );

			weight = static_cast < uint32_t > ( grown );

		}

		uint32_t total = static_cast < uint32_t > ( count ) + 1;

		bias = puny_adapt ( index - previous, total, first );
		first = false;

		if ( index / total > 0x10FFFF - n )
			return fail ( );

		n += index / total;
		index %= total;

		if ( count >= capacity )
			return fail ( );

		for ( int32_t move = count; move > static_cast < int32_t > ( index ); move-- )
			points [ move ] = points [ move - 1 ];

		points [ index ] = n;
		count++;
		index++;

	}

	for ( int32_t i = 0; i < count; i++ )
		emit_code_point ( points [ i ] );

	return true;

}

bool demangle::rust::parser::enter ( ) {

	if ( ++depth > depth_limit )
		return fail ( );

	return true;

}

void demangle::rust::parser::leave ( ) {

	depth--;

}

bool demangle::rust::parser::backref ( int32_t& target ) {

	int32_t start = at - 1;
	uint64_t value = 0;

	if ( !integer62 ( value ) )
		return false;

	if ( value >= static_cast < uint64_t > ( start ) )
		return fail ( );

	target = static_cast < int32_t > ( value );

	return true;

}

bool demangle::rust::parser::path ( bool in_value ) {

	if ( !enter ( ) )
		return false;

	bool ok = true;
	char tag = next ( );

	switch ( tag ) {

		case 'C': {

			uint64_t disambiguator = 0;
			identifier name;

			ok = optional62 ( 's', disambiguator ) && read_identifier ( name ) && emit_identifier ( name );

			break;

		}

		case 'N': {

			char space = next ( );

			if ( !( ( space >= 'a' && space <= 'z' ) || ( space >= 'A' && space <= 'Z' ) ) ) {

				ok = fail ( );

				break;

			}

			uint64_t disambiguator = 0;
			identifier name;

			ok = path ( in_value ) && optional62 ( 's', disambiguator ) && read_identifier ( name );

			if ( !ok )
				break;

			if ( space >= 'A' && space <= 'Z' ) {

				emit ( "::{" );

				if ( space == 'C' )
					emit ( "closure" );
				else if ( space == 'S' )
					emit ( "shim" );
				else
					emit ( static_cast < wchar_t > ( space ) );

				if ( name.length ) {

					emit ( L':' );
					ok = emit_identifier ( name );

				}

				emit ( L'#' );
				emit_number ( disambiguator );
				emit ( L'}' );

			} else if ( name.length ) {

				emit ( "::" );
				ok = emit_identifier ( name );

			}

			break;

		}

		case 'M':
		case 'X':
		case 'Y': {

			if ( tag != 'Y' ) {

				uint64_t disambiguator = 0;

				quiet++;
				ok = optional62 ( 's', disambiguator ) && path ( false );
				quiet--;

			}

			if ( !ok )
				break;

			emit ( L'<' );
			ok = type ( );

			if ( ok && tag != 'M' ) {

				emit ( " as " );
				ok = path ( false );

			}

			emit ( L'>' );

			break;

		}

		case 'I': {

			ok = path ( in_value );

			if ( !ok )
				break;

			if ( brief )
				quiet++;

			if ( in_value )
				emit ( "::" );

			emit ( L'<' );
			ok = generic_arguments ( );
			emit ( L'>' );

			if ( brief )
				quiet--;

			break;

		}

		case 'B': {

			int32_t target = 0;

			ok = backref ( target );

			if ( ok ) {

				int32_t saved = at;

				at = target;
				ok = path ( in_value );
				at = saved;

			}

			break;

		}

		default:
			ok = fail ( );

	}

	leave ( );

	return ok && !failed;

}

bool demangle::rust::parser::path_open_generics ( bool& open ) {

	open = false;

	if ( eat ( 'B' ) ) {

		int32_t target = 0;

		if ( !backref ( target ) )
			return false;

		int32_t saved = at;

		at = target;

		bool ok = enter ( ) && path_open_generics ( open );

		leave ( );
		at = saved;

		return ok;

	}

	if ( eat ( 'I' ) ) {

		if ( !path ( false ) )
			return false;

		emit ( L'<' );
		open = true;

		return generic_arguments ( );

	}

	return path ( false );

}

bool demangle::rust::parser::generic_arguments ( ) {

	for ( int32_t i = 0; !eat ( 'E' ); i++ ) {

		if ( failed || at >= length )
			return fail ( );

		if ( i )
			emit ( ", " );

		if ( !generic_argument ( ) )
			return false;

	}

	return true;

}

bool demangle::rust::parser::generic_argument ( ) {

	if ( eat ( 'L' ) ) {

		uint64_t index = 0;

		return integer62 ( index ) && lifetime_index ( index );

	}

	if ( eat ( 'K' ) )
		return constant ( );

	return type ( );

}

bool demangle::rust::parser::lifetime_index ( uint64_t index ) {

	emit ( L'\'' );

	if ( index == 0 ) {

		emit ( L'_' );

		return true;

	}

	if ( index > bound_lifetimes )
		return fail ( );

	uint64_t position = bound_lifetimes - index;

	if ( position < 26 ) {

		emit ( static_cast < wchar_t > ( L'a' + position ) );

	} else {

		emit ( L'_' );
		emit_number ( position );

	}

	return true;

}

bool demangle::rust::parser::binder ( uint64_t& count ) {

	count = 0;

	if ( !optional62 ( 'G', count ) )
		return false;

	if ( !count )
		return true;

	if ( count > 1024 )
		return fail ( );

	emit ( "for<" );

	for ( uint64_t i = 0; i < count; i++ ) {

		if ( i )
			emit ( ", " );

		bound_lifetimes++;

		if ( !lifetime_index ( 1 ) )
			return false;

	}

	emit ( "> " );

	return true;

}

bool demangle::rust::parser::type ( ) {

	if ( !enter ( ) )
		return false;

	bool ok = true;
	char tag = next ( );
	const char* basic = basic_type ( tag );

	if ( basic ) {

		emit ( basic );
		leave ( );

		return !failed;

	}

	switch ( tag ) {

		case 'R':
		case 'Q': {

			emit ( L'&' );

			if ( eat ( 'L' ) ) {

				uint64_t index = 0;

				ok = integer62 ( index );

				if ( ok && index ) {

					ok = lifetime_index ( index );
					emit ( L' ' );

				}

			}

			if ( ok && tag == 'Q' )
				emit ( "mut " );

			ok = ok && type ( );

			break;

		}

		case 'P':
			emit ( "*const " );
			ok = type ( );
			break;

		case 'O':
			emit ( "*mut " );
			ok = type ( );
			break;

		case 'A':
			emit ( L'[' );
			ok = type ( );
			emit ( "; " );
			ok = ok && constant ( );
			emit ( L']' );
			break;

		case 'S':
			emit ( L'[' );
			ok = type ( );
			emit ( L']' );
			break;

		case 'T': {

			emit ( L'(' );

			int32_t count = 0;

			for ( ; ok && !eat ( 'E' ); count++ ) {

				if ( failed || at >= length ) {

					ok = fail ( );

					break;

				}

				if ( count )
					emit ( ", " );

				ok = type ( );

			}

			if ( count == 1 )
				emit ( L',' );

			emit ( L')' );

			break;

		}

		case 'F':
			ok = function_signature ( );
			break;

		case 'D':
			ok = dyn_bounds ( );
			break;

		case 'B': {

			int32_t target = 0;

			ok = backref ( target );

			if ( ok ) {

				int32_t saved = at;

				at = target;
				ok = type ( );
				at = saved;

			}

			break;

		}

		default:
			at--;
			ok = path ( false );

	}

	leave ( );

	return ok && !failed;

}

bool demangle::rust::parser::function_signature ( ) {

	uint64_t saved_lifetimes = bound_lifetimes;
	uint64_t count = 0;

	if ( !binder ( count ) )
		return false;

	if ( eat ( 'U' ) )
		emit ( "unsafe " );

	if ( eat ( 'K' ) ) {

		emit ( "extern \"" );

		if ( eat ( 'C' ) ) {

			emit ( L'C' );

		} else {

			identifier abi;

			if ( !read_identifier ( abi ) || abi.punycode )
				return fail ( );

			for ( int32_t i = 0; i < abi.length; i++ )
				emit ( static_cast < wchar_t > ( abi.text [ i ] == '_' ? '-' : abi.text [ i ] ) );

		}

		emit ( "\" " );

	}

	emit ( "fn(" );

	for ( int32_t i = 0; !eat ( 'E' ); i++ ) {

		if ( failed || at >= length )
			return fail ( );

		if ( i )
			emit ( ", " );

		if ( !type ( ) )
			return false;

	}

	emit ( L')' );

	if ( !eat ( 'u' ) ) {

		emit ( " -> " );

		if ( !type ( ) )
			return false;

	}

	bound_lifetimes = saved_lifetimes;

	return true;

}

bool demangle::rust::parser::dyn_bounds ( ) {

	uint64_t saved_lifetimes = bound_lifetimes;
	uint64_t count = 0;

	emit ( "dyn " );

	if ( !binder ( count ) )
		return false;

	for ( int32_t i = 0; !eat ( 'E' ); i++ ) {

		if ( failed || at >= length )
			return fail ( );

		if ( i )
			emit ( " + " );

		bool open = false;

		if ( !path_open_generics ( open ) )
			return false;

		while ( eat ( 'p' ) ) {

			emit ( open ? ", " : "<" );
			open = true;

			identifier name;

			if ( !read_identifier ( name ) || !emit_identifier ( name ) )
				return false;

			emit ( " = " );

			if ( !type ( ) )
				return false;

		}

		if ( open )
			emit ( L'>' );

	}

	bound_lifetimes = saved_lifetimes;

	if ( !eat ( 'L' ) )
		return fail ( );

	uint64_t index = 0;

	if ( !integer62 ( index ) )
		return false;

	if ( index ) {

		emit ( " + " );

		return lifetime_index ( index );

	}

	return true;

}

bool demangle::rust::parser::constant_hex ( uint64_t& value, int32_t& digits, int32_t& start ) {

	value = 0;
	digits = 0;
	start = at;

	while ( true ) {

		char c = next ( );

		if ( c == '_' )
			break;

		int32_t nibble = hex_value ( c );

		if ( nibble < 0 )
			return fail ( );

		if ( digits < 16 )
			value = ( value << 4 ) | static_cast < uint64_t > ( nibble );

		digits++;

	}

	return true;

}

bool demangle::rust::parser::constant ( ) {

	if ( !enter ( ) )
		return false;

	bool ok = true;
	char tag = next ( );

	if ( tag == 'B' ) {

		int32_t target = 0;

		ok = backref ( target );

		if ( ok ) {

			int32_t saved = at;

			at = target;
			ok = constant ( );
			at = saved;

		}

		leave ( );

		return ok && !failed;

	}

	if ( tag == 'p' ) {

		emit ( L'_' );
		leave ( );

		return true;

	}

	uint64_t value = 0;
	int32_t digits = 0;
	int32_t start = 0;

	if ( signed_integer ( tag ) || unsigned_integer ( tag ) ) {

		bool negative = signed_integer ( tag ) && eat ( 'n' );

		ok = constant_hex ( value, digits, start );

		if ( ok ) {

			if ( negative )
				emit ( L'-' );

			if ( digits <= 16 ) {

				emit_number ( value );

			} else {

				emit ( "0x" );

				for ( int32_t i = 0; i < digits; i++ )
					emit ( static_cast < wchar_t > ( text [ start + i ] ) );

			}

			if ( !brief )
				emit ( basic_type ( tag ) );

		}

	} else if ( tag == 'b' ) {

		ok = constant_hex ( value, digits, start ) && digits <= 16 && value <= 1;

		if ( ok )
			emit ( value ? "true" : "false" );
		else
			ok = fail ( );

	} else if ( tag == 'c' ) {

		ok = constant_hex ( value, digits, start ) && digits <= 8 && value <= 0x10FFFF;

		if ( ok ) {

			emit ( L'\'' );

			if ( value == '\'' || value == '\\' )
				emit ( L'\\' );

			emit_code_point ( static_cast < uint32_t > ( value ) );
			emit ( L'\'' );

		} else {

			ok = fail ( );

		}

	} else if ( tag == 'e' ) {

		ok = constant_hex ( value, digits, start ) && ( digits % 2 ) == 0;

		if ( ok ) {

			emit ( L'"' );

			for ( int32_t i = 0; i < digits; i += 2 ) {

				wchar_t byte = static_cast < wchar_t > ( hex_value ( text [ start + i ] ) * 16 + hex_value ( text [ start + i + 1 ] ) );

				if ( byte == L'"' || byte == L'\\' )
					emit ( L'\\' );

				emit ( byte < 0x20 || byte > 0x7E ? L'?' : byte );

			}

			emit ( L'"' );

		} else {

			ok = fail ( );

		}

	} else {

		ok = fail ( );

	}

	leave ( );

	return ok && !failed;

}

bool demangle::rust::parser::run ( ) {

	if ( peek ( ) >= '0' && peek ( ) <= '9' ) {

		uint64_t version = 0;

		if ( !decimal ( version ) )
			return false;

	}

	if ( !path ( true ) )
		return false;

	if ( peek ( ) >= 'A' && peek ( ) <= 'Z' ) {

		quiet++;

		bool ok = path ( false );

		quiet--;

		if ( !ok )
			return false;

	}

	if ( at < length ) {

		if ( text [ at ] != '.' )
			return false;

		if ( !brief ) {

			emit ( " (" );

			for ( ; at < length; at++ )
				emit ( static_cast < wchar_t > ( static_cast < uint8_t > ( text [ at ] ) ) );

			emit ( L')' );

		}

		at = length;

	}

	return !failed;

}

bool demangle::rust::parser::copy ( wchar_t* into, int32_t room ) const {

	if ( !into || room <= 0 || failed )
		return false;

	int32_t i = 0;

	for ( ; i < out.count ( ) && i < room - 1; i++ )
		into [ i ] = out [ static_cast < size_t > ( i ) ];

	into [ i ] = 0;

	return true;

}
