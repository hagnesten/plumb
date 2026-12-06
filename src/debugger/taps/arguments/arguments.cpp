#include "debugger/taps/arguments/arguments.h"
#include "debugger/taps/formats/formats.h"
#include "base/strings/strings.h"

bool debugger::split_call_line ( const wchar_t* text, call_line& out, base::text& why ) {

	const wchar_t* at = text;
	int32_t index = 0;

	out = call_line ( );

	while ( *at ) {

		while ( *at == L' ' )
			at++;

		if ( !*at )
			break;

		base::writer token;

		if ( *at == L'"' || ( at [ 0 ] == L'L' && at [ 1 ] == L'"' ) ) {

			if ( *at == L'L' ) {

				token.add ( L'L' );
				at++;

			}

			token.add ( L'"' );
			at++;

			while ( *at && *at != L'"' ) {

				if ( *at == L'\\' && at [ 1 ] ) {

					at++;
					token.add ( *at == L'n' ? L'\n' : ( *at == L't' ? L'\t' : ( *at == L'0' ? L' ' : *at ) ) );

				} else
					token.add ( *at );

				at++;

			}

			if ( *at != L'"' ) {

				why.set ( L"A quoted string is missing its closing quote." );

				return false;

			}

			token.add ( L'"' );
			at++;

		} else {

			while ( *at && *at != L' ' )
				token.add ( *at++ );

		}

		if ( index == 0 )
			out.function.set ( token.text ( ) );
		else if ( base::same_text ( token.text ( ), L"thread" ) && out.arguments.empty ( ) ) {

			while ( *at == L' ' )
				at++;

			int64_t id = 0;
			base::writer number;

			while ( *at && *at != L' ' )
				number.add ( *at++ );

			if ( !base::parse_integer ( number.text ( ), id ) || id <= 0 ) {

				why.set ( L"thread needs a thread id." );

				return false;

			}

			out.thread = static_cast < uint32_t > ( id );

		} else {

			if ( out.arguments.count ( ) >= call_argument_limit ) {

				why.set ( L"At most twelve arguments can be passed." );

				return false;

			}

			out.arguments.push ( base::text ( token.text ( ) ) );

		}

		index++;

	}

	return !out.function.empty ( );

}

bool debugger::split_prototype ( const wchar_t* prototype, prototype_parts& out ) {

	base::text name;
	base::text arguments;
	base::text result;

	out = prototype_parts ( );

	if ( !trace_from_prototype ( prototype, name, arguments, result ) )
		return false;

	out.name.set ( name.get ( ) );

	int32_t length = base::text_length ( prototype );
	int32_t open = 0;

	while ( open < length && prototype [ open ] != L'(' )
		open++;

	int32_t name_end = open;

	while ( name_end > 0 && prototype [ name_end - 1 ] == L' ' )
		name_end--;

	int32_t name_start = name_end;

	while ( name_start > 0 && prototype [ name_start - 1 ] != L' ' && prototype [ name_start - 1 ] != L'*' && prototype [ name_start - 1 ] != L'&' )
		name_start--;

	base::writer result_type;

	for ( int32_t i = 0; i < name_start; i++ )
		result_type.add ( prototype [ i ] );

	out.result.set ( result_type.text ( ) );

	int32_t depth = 0;
	int32_t piece = open + 1;

	for ( int32_t i = open + 1; i <= length && out.count < call_argument_limit; i++ ) {

		wchar_t c = i < length ? prototype [ i ] : L')';

		if ( c == L'(' )
			depth++;
		else if ( c == L')' && depth > 0 ) {

			depth--;

			continue;

		}

		if ( ( c != L',' && c != L')' ) || depth > 0 )
			continue;

		int32_t end = i;

		while ( piece < end && prototype [ piece ] == L' ' )
			piece++;

		while ( end > piece && prototype [ end - 1 ] == L' ' )
			end--;

		int32_t param_length = end - piece;
		bool is_void = param_length == 4 && base::starts_with ( prototype + piece, 4, L"void" );

		if ( param_length > 0 && !is_void ) {

			int32_t word_start = end;

			while ( word_start > piece && prototype [ word_start - 1 ] != L' ' && prototype [ word_start - 1 ] != L'*' && prototype [ word_start - 1 ] != L'&' )
				word_start--;

			bool named = word_start > piece && end - word_start > 0 && prototype [ word_start - 1 ] != L'*' && prototype [ word_start - 1 ] != L'&';
			base::writer type_text;
			base::writer name_text;

			for ( int32_t k = piece; k < ( named ? word_start : end ); k++ )
				type_text.add ( prototype [ k ] );

			if ( named ) {

				for ( int32_t k = word_start; k < end; k++ )
					name_text.add ( prototype [ k ] );

			} else
				name_text.add ( L"a" ).number ( out.count + 1 );

			out.types [ out.count ].set ( type_text.text ( ) );
			out.names [ out.count ].set ( name_text.text ( ) );
			out.count++;

		}

		piece = i + 1;

		if ( c == L')' )
			break;

	}

	return true;

}

bool debugger::build_argument ( const wchar_t* token, const wchar_t* type, call_argument& out, base::text& why ) {

	out = call_argument ( );

	int32_t length = base::text_length ( token );
	bool wide_literal = length >= 3 && token [ 0 ] == L'L' && token [ 1 ] == L'"';

	if ( ( length >= 2 && token [ 0 ] == L'"' ) || wide_literal ) {

		int32_t start = wide_literal ? 2 : 1;
		base::writer body;

		for ( int32_t i = start; i < length - 1; i++ )
			body.add ( token [ i ] );

		bool wide_type = base::contains_folded ( type, L"wchar" ) || base::contains_folded ( type, L"WSTR" ) || base::contains_folded ( type, L"char16" );

		out.kind = wide_literal || wide_type ? argument_kind::WIDE : argument_kind::ANSI;
		out.text.set ( body.text ( ) );

		return true;

	}

	int32_t type_length = base::text_length ( type );

	if ( is_float_type ( type, type_length ) ) {

		double value = 0.0;

		if ( !base::parse_real ( token, value ) ) {

			why.set ( base::writer ( ).add ( L"\"" ).add ( token ).add ( L"\" is not a number." ).text ( ) );

			return false;

		}

		bool single = !base::contains_folded ( type, L"double" );

		out.kind = single ? argument_kind::SINGLE : argument_kind::DOUBLE;

		if ( single ) {

			float narrow = static_cast < float > ( value );
			uint32_t bits = 0;

			for ( int32_t i = 0; i < 4; i++ )
				bits |= static_cast < uint32_t > ( reinterpret_cast < const uint8_t* > ( &narrow ) [ i ] ) << ( i * 8 );

			out.bits = bits;

		} else {

			for ( int32_t i = 0; i < 8; i++ )
				out.bits |= static_cast < uint64_t > ( reinterpret_cast < const uint8_t* > ( &value ) [ i ] ) << ( i * 8 );

		}

		return true;

	}

	if ( base::same_text ( token, L"null" ) || base::same_text ( token, L"false" ) ) {

		out.bits = 0;

		return true;

	}

	if ( base::same_text ( token, L"true" ) ) {

		out.bits = 1;

		return true;

	}

	int64_t number = 0;

	if ( !base::parse_integer ( token, number ) ) {

		uint64_t hex = 0;

		if ( !base::parse_hex ( token, hex ) ) {

			why.set ( base::writer ( ).add ( L"\"" ).add ( token ).add ( L"\" is not a number." ).text ( ) );

			return false;

		}

		number = static_cast < int64_t > ( hex );

	}

	out.bits = static_cast < uint64_t > ( number );

	return true;

}

bool debugger::real_result_type ( const wchar_t* result, bool& single ) {

	int32_t length = base::text_length ( result );

	single = !base::contains_folded ( result, L"double" );

	return is_float_type ( result, length );

}

void debugger::format_call_result ( const call_report& report, bool real, bool single, base::writer& out ) {

	if ( report.state == call_state::CRASHED ) {

		out.add ( L"crashed with exception 0x" ).hex ( report.code ).add ( L" at 0x" ).hex ( report.fault_at );

		if ( report.fault_address )
			out.add ( L", address 0x" ).hex ( report.fault_address );

		return;

	}

	if ( report.state != call_state::RETURNED ) {

		out.add ( report.note.get ( ) );

		return;

	}

	if ( real ) {

		double value = 0.0;

		if ( single ) {

			float narrow = 0.0f;
			uint32_t bits = static_cast < uint32_t > ( report.xmm0 );

			for ( int32_t i = 0; i < 4; i++ )
				reinterpret_cast < uint8_t* > ( &narrow ) [ i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

			value = narrow;

		} else {

			for ( int32_t i = 0; i < 8; i++ )
				reinterpret_cast < uint8_t* > ( &value ) [ i ] = static_cast < uint8_t > ( report.xmm0 >> ( i * 8 ) );

		}

		out.fixed ( value, 4 );

		return;

	}

	out.add ( L"0x" ).hex ( report.rax );

	if ( report.rax < 0x100000000ull )
		out.add ( L" (" ).number ( static_cast < int32_t > ( report.rax ) ).add ( L")" );
	else if ( ( report.rax >> 32 ) == 0xFFFFFFFFull )
		out.add ( L" (" ).number ( static_cast < int32_t > ( report.rax ) ).add ( L")" );

}

void debugger::format_call_arguments ( const call_request& request, const prototype_parts* parts, base::writer& out ) {

	for ( int32_t i = 0; i < request.count; i++ ) {

		const call_argument& item = request.arguments [ i ];

		if ( i )
			out.add ( L", " );

		if ( parts && i < parts->count )
			out.add ( parts->names [ i ].get ( ) ).add ( L"=" );

		if ( item.kind == argument_kind::ANSI || item.kind == argument_kind::WIDE )
			out.add ( item.kind == argument_kind::WIDE ? L"L\"" : L"\"" ).add ( item.text.get ( ) ).add ( L"\"" );
		else if ( item.kind == argument_kind::DOUBLE || item.kind == argument_kind::SINGLE )
			out.add ( L"0x" ).hex ( item.bits ).add ( item.kind == argument_kind::SINGLE ? L"f" : L"d" );
		else if ( item.bits < 10 )
			out.number ( static_cast < int32_t > ( item.bits ) );
		else
			out.add ( L"0x" ).hex ( item.bits );

	}

}