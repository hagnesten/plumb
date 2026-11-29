#include "idc/builtins/output/output.h"
#include "idc/convert/convert.h"

void idc::put_number ( base::list < wchar_t >& out, const format_spec& spec, const wchar_t* sign, const wchar_t* prefix, const base::list < wchar_t >& digits ) {

	base::list < wchar_t > body;
	int32_t sign_length = 0;
	int32_t prefix_length = 0;

	while ( sign [ sign_length ] )
		sign_length++;

	while ( prefix [ prefix_length ] )
		prefix_length++;

	for ( int32_t i = digits.count ( ); i < spec.precision; i++ )
		body.push ( L'0' );

	append ( body, digits.data ( ), digits.count ( ) );

	int32_t total = sign_length + prefix_length + body.count ( );

	if ( spec.left ) {

		append ( out, sign, sign_length );
		append ( out, prefix, prefix_length );
		append ( out, body.data ( ), body.count ( ) );

		for ( int32_t i = total; i < spec.width; i++ )
			out.push ( L' ' );

		return;

	}

	if ( spec.zero && spec.precision < 0 ) {

		append ( out, sign, sign_length );
		append ( out, prefix, prefix_length );

		for ( int32_t i = total; i < spec.width; i++ )
			out.push ( L'0' );

		append ( out, body.data ( ), body.count ( ) );

		return;

	}

	for ( int32_t i = total; i < spec.width; i++ )
		out.push ( L' ' );

	append ( out, sign, sign_length );
	append ( out, prefix, prefix_length );
	append ( out, body.data ( ), body.count ( ) );

}

void idc::put_real ( base::list < wchar_t >& out, const format_spec& spec, const base::extended& number ) {

	const wchar_t* sign = number.negative ? L"-" : ( spec.plus ? L"+" : ( spec.space ? L" " : L"" ) );
	int32_t sign_length = 0;
	base::list < wchar_t > body;

	while ( sign [ sign_length ] )
		sign_length++;

	if ( base::extended_is_special ( number ) ) {

		wchar_t text [ 8 ];
		int32_t length = base::extended_text ( number, 15, text, 8 );

		append_padded ( out, text, length, spec.width, spec.left, L' ' );

		return;

	}

	uint8_t digits [ 32 ];
	int32_t exponent = 0;
	int32_t used = base::extended_digits ( number, 15, digits, exponent );
	int32_t width = spec.width;
	int32_t precision = spec.precision < 0 ? 0 : spec.precision;
	bool plain = !width || ( precision && width - precision < 3 );
	bool fixed = false;

	if ( !plain )
		fixed = precision ? exponent >= -( width - precision - 2 ) && exponent <= width - precision - 3 : exponent >= -width && exponent <= width;

	auto digit_at = [ & ] ( int32_t index ) {

		return index < used ? static_cast < wchar_t > ( L'0' + digits [ index ] ) : L'0';

	};

	auto put_fraction = [ & ] ( int32_t first, int32_t leading ) {

		base::list < wchar_t > fraction;

		for ( int32_t i = 0; i < leading; i++ )
			fraction.push ( L'0' );

		for ( int32_t i = first; i < used; i++ )
			fraction.push ( digit_at ( i ) );

		if ( plain || !precision ) {

			if ( fraction.empty ( ) )
				fraction.push ( L'0' );

		} else {

			while ( fraction.count ( ) > precision )
				fraction.pop ( );

			while ( fraction.count ( ) < precision )
				fraction.push ( L'0' );

		}

		body.push ( L'.' );
		append ( body, fraction.data ( ), fraction.count ( ) );

	};

	if ( fixed ) {

		if ( exponent >= 0 ) {

			for ( int32_t i = 0; i <= exponent; i++ )
				body.push ( digit_at ( i ) );

			put_fraction ( exponent + 1, 0 );

		} else {

			body.push ( L'0' );
			put_fraction ( 0, -exponent - 1 );

		}

	} else {

		body.push ( digit_at ( 0 ) );
		put_fraction ( 1, 0 );

		if ( exponent ) {

			body.push ( L'e' );
			append_signed ( body, exponent );

		}

	}

	int32_t total = sign_length + body.count ( );

	if ( spec.left ) {

		append ( out, sign, sign_length );
		append ( out, body.data ( ), body.count ( ) );

		for ( int32_t i = total; i < width; i++ )
			out.push ( L' ' );

		return;

	}

	if ( spec.zero ) {

		append ( out, sign, sign_length );

		for ( int32_t i = total; i < width; i++ )
			out.push ( L'0' );

		append ( out, body.data ( ), body.count ( ) );

		return;

	}

	for ( int32_t i = total; i < width; i++ )
		out.push ( L' ' );

	append ( out, sign, sign_length );
	append ( out, body.data ( ), body.count ( ) );

}

void idc::engine::emit_text ( const wchar_t* chars, int32_t length ) {

	if ( current && length > 0 )
		current->print ( chars, length );

}

void idc::engine::address_text ( uint64_t address, base::list < wchar_t >& out ) {

	if ( current && current->ready ( ) && load_segments ( ) ) {

		int32_t index = segment_of ( address );

		if ( index >= 0 ) {

			const value& name = segments [ static_cast < size_t > ( index ) ].name;

			append ( out, name.chars ( ), name.length ( ) );
			out.push ( L':' );

		}

	}

	base::list < wchar_t > digits;

	append_unsigned ( digits, address, 16, true );

	for ( int32_t i = digits.count ( ); i < 16; i++ )
		out.push ( L'0' );

	append ( out, digits.data ( ), digits.count ( ) );

}

bool idc::engine::format ( builtin_call& call, int32_t first, base::list < wchar_t >& out ) {

	if ( first >= call.count )
		return true;

	value pattern = text_of ( call.args [ first ] );
	const wchar_t* chars = pattern.chars ( );
	int32_t length = pattern.length ( );
	int32_t next = first + 1;

	auto take = [ & ] ( ) {

		return next < call.count ? call.args [ next++ ] : make_long ( 0 );

	};

	for ( int32_t i = 0; i < length; i++ ) {

		if ( chars [ i ] != L'%' ) {

			out.push ( chars [ i ] );

			continue;

		}

		if ( i + 1 < length && chars [ i + 1 ] == L'%' ) {

			out.push ( L'%' );
			i++;

			continue;

		}

		int32_t start = i;
		format_spec spec;

		i++;

		for ( ; i < length; i++ ) {

			wchar_t c = chars [ i ];

			if ( c == L'-' )
				spec.left = true;
			else if ( c == L'+' )
				spec.plus = true;
			else if ( c == L' ' )
				spec.space = true;
			else if ( c == L'#' )
				spec.alternate = true;
			else if ( c == L'0' )
				spec.zero = true;
			else
				break;

		}

		if ( i < length && chars [ i ] == L'*' ) {

			int64_t given = to_long ( take ( ) );

			if ( given < 0 ) {

				spec.left = true;
				given = -given;

			}

			spec.width = static_cast < int32_t > ( given > 1000 ? 1000 : given );
			i++;

		} else {

			while ( i < length && chars [ i ] >= L'0' && chars [ i ] <= L'9' ) {

				spec.width = spec.width * 10 + ( chars [ i ] - L'0' );
				i++;

				if ( spec.width > 1000 )
					spec.width = 1000;

			}

		}

		if ( i < length && chars [ i ] == L'.' ) {

			i++;
			spec.precision = 0;

			if ( i < length && chars [ i ] == L'*' ) {

				int64_t given = to_long ( take ( ) );

				spec.precision = static_cast < int32_t > ( given < 0 ? -1 : ( given > 1000 ? 1000 : given ) );
				i++;

			} else {

				while ( i < length && chars [ i ] >= L'0' && chars [ i ] <= L'9' ) {

					spec.precision = spec.precision * 10 + ( chars [ i ] - L'0' );
					i++;

					if ( spec.precision > 1000 )
						spec.precision = 1000;

				}

			}

		}

		for ( ; i < length; ) {

			wchar_t c = chars [ i ];

			if ( ( c == L'i' || c == L'I' ) && i + 2 < length && chars [ i + 1 ] == L'6' && chars [ i + 2 ] == L'4' ) {

				i += 3;

				continue;

			}

			if ( c == L'I' && i + 2 < length && chars [ i + 1 ] == L'3' && chars [ i + 2 ] == L'2' ) {

				i += 3;

				continue;

			}

			if ( c == L'l' || c == L'h' || c == L'L' || c == L'z' || c == L'j' || c == L't' || c == L'q' ) {

				i++;

				continue;

			}

			break;

		}

		if ( i >= length ) {

			append ( out, chars + start, length - start );

			break;

		}

		spec.conversion = chars [ i ];

		switch ( spec.conversion ) {

			case L'd':
			case L'i':
			case L'u':
			case L'x':
			case L'X':
			case L'o':
			case L'b':
			case L'B':
			case L'p': {

				value item = take ( );

				if ( item.is_object ( ) ) {

					append ( out, L"<obj>" );

					break;

				}

				int64_t number = to_long ( item );

				if ( item.is_real ( ) && !base::extended_to_long ( item.real, number ) )
					return true;

				base::list < wchar_t > digits;
				const wchar_t* sign = L"";
				const wchar_t* prefix = L"";
				wchar_t c = spec.conversion;

				if ( c == L'd' || c == L'i' ) {

					uint64_t magnitude = number < 0 ? 0 - static_cast < uint64_t > ( number ) : static_cast < uint64_t > ( number );

					if ( spec.precision != 0 || number )
						append_unsigned ( digits, magnitude, 10, false );

					sign = number < 0 ? L"-" : ( spec.plus ? L"+" : ( spec.space ? L" " : L"" ) );

				} else {

					int32_t radix = c == L'o' ? 8 : ( c == L'b' || c == L'B' ? 2 : ( c == L'u' ? 10 : 16 ) );

					if ( spec.precision != 0 || number || c == L'p' )
						append_unsigned ( digits, static_cast < uint64_t > ( number ), radix, c == L'X' || c == L'p' );

					if ( c == L'p' ) {

						while ( digits.count ( ) < 16 )
							digits.insert ( 0, L'0' );

					}

					if ( spec.alternate && number ) {

						if ( c == L'x' )
							prefix = L"0x";
						else if ( c == L'X' )
							prefix = L"0X";
						else if ( c == L'o' )
							prefix = L"0";
						else if ( c == L'b' || c == L'B' )
							prefix = L"0b";

					}

				}

				put_number ( out, spec, sign, prefix, digits );

				break;

			}

			case L'c': {

				value item = take ( );
				base::list < wchar_t > part;

				if ( item.is_real ( ) ) {

					int64_t number = 0;

					if ( !base::extended_to_long ( item.real, number ) )
						return true;

					item = make_long ( number );

				}

				if ( item.is_long ( ) && ( item.number & 0xFF ) )
					part.push ( static_cast < wchar_t > ( item.number & 0xFF ) );

				append_padded ( out, part.data ( ), part.count ( ), spec.width, spec.left, L' ' );

				break;

			}

			case L's': {

				value item = take ( );
				base::list < wchar_t > part;

				append_text_of ( part, item );

				int32_t shown = spec.precision >= 0 && spec.precision < part.count ( ) ? spec.precision : part.count ( );

				append_padded ( out, part.data ( ), shown, spec.width, spec.left, L' ' );

				break;

			}

			case L'a': {

				value item = take ( );
				base::list < wchar_t > part;

				address_text ( static_cast < uint64_t > ( to_long ( item ) ), part );
				append_padded ( out, part.data ( ), part.count ( ), spec.width, spec.left, L' ' );

				break;

			}

			case L'f':
			case L'F':
			case L'e':
			case L'E':
			case L'g':
			case L'G': {

				value item = take ( );

				put_real ( out, spec, to_real ( item ) );

				break;

			}

			default:
				append ( out, chars + start, i - start + 1 );
				break;

		}

	}

	return true;

}

bool idc::engine::builtin_output ( builtin_call& call ) {

	switch ( call.id ) {

		case code::MSG:
		case code::WARNING:
		case code::FATAL:
		case code::SPRINTF: {

			base::list < wchar_t > out;

			if ( !format ( call, 0, out ) )
				return true;

			if ( call.id == code::SPRINTF ) {

				call.give_text ( out.data ( ), out.count ( ) );

				return true;

			}

			if ( call.id == code::FATAL ) {

				fail_text ( *call.at, out );
				fatal = true;
				stopped = true;

				return true;

			}

			if ( call.id == code::WARNING && ( out.empty ( ) || out.back ( ) != L'\n' ) )
				out.push ( L'\n' );

			emit_text ( out.data ( ), out.count ( ) );
			call.give_long ( 1 );

			return true;

		}

		case code::PRINT: {

			base::list < wchar_t > out;

			for ( int32_t i = 0; i < call.count; i++ ) {

				describe ( out, call.args [ i ], 0, 0 );
				out.push ( L'\n' );

			}

			emit_text ( out.data ( ), out.count ( ) );
			call.give_long ( 1 );

			return true;

		}

		default:
			return false;

	}

}
