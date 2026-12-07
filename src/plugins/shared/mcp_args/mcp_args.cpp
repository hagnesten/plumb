#include "plugins/shared/mcp_args/mcp_args.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

mcp_args::mcp_output& mcp_args::mcp_output::add ( const wchar_t* value ) {

	for ( const wchar_t* at = value; at && *at; at++ )
		chars.push ( *at );

	return *this;

}

mcp_args::mcp_output& mcp_args::mcp_output::add ( wchar_t value ) {

	chars.push ( value );

	return *this;

}

mcp_args::mcp_output& mcp_args::mcp_output::number ( int64_t value ) {

	if ( value < 0 )
		add ( L'-' );

	return add ( base::writer ( ).number ( value < 0 ? -value : value ).text ( ) );

}

mcp_args::mcp_output& mcp_args::mcp_output::fixed ( double value, int32_t decimals ) {

	if ( value < 0.0 )
		add ( L'-' );

	return add ( base::writer ( ).fixed ( value < 0.0 ? -value : value, decimals ).text ( ) );

}

const wchar_t* mcp_args::mcp_output::text ( ) {

	chars.push ( 0 );
	chars.pop ( );

	return chars.data ( ) ? chars.data ( ) : L"";

}

const wchar_t* mcp_args::mcp_text ( const plugin::mcp_argument* args, int32_t count, const wchar_t* key ) {

	for ( int32_t i = 0; i < count; i++ )
		if ( args [ i ].key && base::same_text ( args [ i ].key, key ) )
			return args [ i ].value ? args [ i ].value : L"";

	return nullptr;

}

double mcp_args::mcp_number ( const plugin::mcp_argument* args, int32_t count, const wchar_t* key, double fallback ) {

	const wchar_t* text = mcp_text ( args, count, key );
	double value = 0.0;

	return text && *text && base::parse_real ( text, value ) ? value : fallback;

}