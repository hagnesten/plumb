#include "wire/decode/tree/tree.h"

wire::node& wire::add_node ( decoded& out, int32_t depth, const wchar_t* label, const wchar_t* value, int32_t start, int32_t length ) {

	node& made = out.nodes.emplace ( );

	made.depth = depth;
	made.label.set ( label );
	made.value.set ( value );
	made.start = start;
	made.length = length;

	return made;

}

const wchar_t* wire::format_name ( format kind ) {

	static const wchar_t* const names [ static_cast < int32_t > ( format::COUNT ) ] = { L"Raw", L"Text", L"JSON", L"Protobuf", L"MessagePack", L"CBOR", L"BSON", L"Length-prefixed", L"HTTP/1.1", L"WebSocket" };
	int32_t index = static_cast < int32_t > ( kind );

	return index >= 0 && index < static_cast < int32_t > ( format::COUNT ) ? names [ index ] : L"?";

}

bool wire::mostly_text ( const uint8_t* data, int32_t length ) {

	if ( length <= 0 )
		return false;

	int32_t plain = 0;

	for ( int32_t i = 0; i < length; i++ ) {

		uint8_t c = data [ i ];

		if ( ( c >= 0x20 && c < 0x7F ) || c == '\r' || c == '\n' || c == '\t' || c >= 0xC2 )
			plain++;
		else if ( c == 0 && i == length - 1 )
			plain++;

	}

	return plain * 100 >= length * 95;

}

void wire::quote_bytes ( const uint8_t* data, int32_t length, base::writer& out ) {

	out.add ( L"\"" );

	for ( int32_t i = 0; i < length; i++ ) {

		if ( out.size ( ) > 200 ) {

			out.add ( L"..." );

			break;

		}

		uint8_t c = data [ i ];

		if ( c == '"' || c == '\\' )
			out.add ( L"\\" ).add ( static_cast < wchar_t > ( c ) );
		else if ( c == '\n' )
			out.add ( L"\\n" );
		else if ( c == '\r' )
			out.add ( L"\\r" );
		else if ( c == '\t' )
			out.add ( L"\\t" );
		else if ( c >= 0x20 && c < 0x7F )
			out.add ( static_cast < wchar_t > ( c ) );
		else
			out.add ( L"\\x" ).hex ( c, 2 );

	}

	out.add ( L"\"" );

}

void wire::hex_bytes ( const uint8_t* data, int32_t length, base::writer& out ) {

	for ( int32_t i = 0; i < length; i++ ) {

		if ( out.size ( ) > 200 ) {

			out.add ( L"..." );

			break;

		}

		if ( i )
			out.add ( L" " );

		out.hex ( data [ i ], 2 );

	}

}