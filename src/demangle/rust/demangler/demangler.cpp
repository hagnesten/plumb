#include "demangle/rust/demangler/demangler.h"
#include "demangle/rust/parser/parser.h"

namespace {

	int32_t prefix ( const char* text ) {

		int32_t skip = 0;

		if ( text [ 0 ] == '_' && text [ 1 ] == 'R' )
			skip = 2;
		else if ( text [ 0 ] == '_' && text [ 1 ] == '_' && text [ 2 ] == 'R' )
			skip = 3;
		else
			return 0;

		char c = text [ skip ];

		return ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) ? skip : 0;

	}

	bool run ( const char* mangled, wchar_t* out, int32_t room, bool brief ) {

		if ( !mangled || !out || room <= 0 )
			return false;

		int32_t skip = prefix ( mangled );

		if ( !skip )
			return false;

		const char* body = mangled + skip;
		int32_t length = 0;

		while ( body [ length ] ) {

			if ( ++length > demangle::rust::input_limit )
				return false;

		}

		demangle::rust::parser reader ( body, length, brief );

		return reader.run ( ) && reader.copy ( out, room );

	}

}

bool demangle::rust::is_mangled ( const char* mangled ) {

	return mangled && prefix ( mangled ) > 0;

}

bool demangle::rust::demangle ( const char* mangled, wchar_t* out, int32_t room ) {

	return run ( mangled, out, room, false );

}

bool demangle::rust::short_name ( const char* mangled, wchar_t* out, int32_t room ) {

	return run ( mangled, out, room, true );

}
