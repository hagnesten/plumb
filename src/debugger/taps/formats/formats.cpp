#include "debugger/taps/formats/formats.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const wchar_t* debugger::argument_register ( int32_t index ) {

	switch ( index ) {

	case 0:
		return L"rcx";

	case 1:
		return L"rdx";

	case 2:
		return L"r8";

	}

	return L"r9";

}

bool debugger::is_pointer_type ( const wchar_t* text, int32_t length ) {

	for ( int32_t i = 0; i < length; i++ ) {

		if ( text [ i ] == L'*' || text [ i ] == L'&' )
			return true;

	}

	return false;

}

bool debugger::is_float_type ( const wchar_t* text, int32_t length ) {

	if ( is_pointer_type ( text, length ) )
		return false;

	for ( int32_t i = 0; i + 4 < length + 1; i++ ) {

		if ( base::starts_with ( text + i, length - i, L"float" ) || base::starts_with ( text + i, length - i, L"double" ) )
			return true;

	}

	return false;

}

bool debugger::is_void_type ( const wchar_t* text, int32_t length ) {

	int32_t start = 0;

	while ( start < length && text [ start ] == L' ' )
		start++;

	return length - start >= 4 && base::starts_with ( text + start, length - start, L"void" ) && ( length - start == 4 || text [ start + 4 ] == L' ' ) && !is_pointer_type ( text, length );

}

bool debugger::trace_from_prototype ( const wchar_t* prototype, base::text& name, base::text& arguments, base::text& result ) {

	if ( !prototype )
		return false;

	int32_t length = base::text_length ( prototype );
	int32_t open = 0;

	while ( open < length && prototype [ open ] != L'(' )
		open++;

	if ( open >= length )
		return false;

	int32_t name_end = open;

	while ( name_end > 0 && prototype [ name_end - 1 ] == L' ' )
		name_end--;

	int32_t name_start = name_end;

	while ( name_start > 0 && prototype [ name_start - 1 ] != L' ' && prototype [ name_start - 1 ] != L'*' && prototype [ name_start - 1 ] != L'&' )
		name_start--;

	base::writer function_name;

	for ( int32_t i = name_start; i < name_end; i++ )
		function_name.add ( prototype [ i ] );

	name.set ( function_name.text ( ) );

	int32_t index = 0;
	int32_t depth = 0;
	int32_t piece = open + 1;
	base::writer list;

	for ( int32_t i = open + 1; i <= length && index < format_register_count; i++ ) {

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

		if ( param_length > 0 && !( param_length == 4 && base::starts_with ( prototype + piece, 4, L"void" ) ) && !( param_length == 3 && base::starts_with ( prototype + piece, 3, L"..." ) ) ) {

			bool pointer = is_pointer_type ( prototype + piece, param_length );
			bool floating = is_float_type ( prototype + piece, param_length );
			int32_t word_start = end;

			while ( word_start > piece && prototype [ word_start - 1 ] != L' ' && prototype [ word_start - 1 ] != L'*' && prototype [ word_start - 1 ] != L'&' )
				word_start--;

			bool named = word_start > piece && end - word_start > 0;
			base::writer label;

			if ( named ) {

				for ( int32_t k = word_start; k < end; k++ )
					label.add ( prototype [ k ] );

			} else
				label.add ( L"a" ).number ( index + 1 );

			if ( index )
				list.add ( L", " );

			list.add ( label.text ( ) ).add ( L"=" );

			if ( floating )
				list.add ( L"float" );
			else {

				list.add ( L"{" ).add ( argument_register ( index ) );

				if ( !pointer )
					list.add ( L":d" );

				list.add ( L"}" );

			}

			index++;

		}

		piece = i + 1;

		if ( c == L')' )
			break;

	}

	arguments.set ( list.text ( ) );

	if ( is_void_type ( prototype, name_start ) )
		result.set ( L"" );
	else
		result.set ( is_pointer_type ( prototype, name_start ) ? L"{rax}" : L"{rax:d}" );

	return true;

}