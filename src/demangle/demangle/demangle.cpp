#include "demangle/demangle/demangle.h"
#include "demangle/itanium/demangler/demangler.h"
#include "demangle/microsoft/demangler/demangler.h"
#include "demangle/rust/demangler/demangler.h"
#include "demangle/swift/demangler/demangler.h"

demangle::scheme demangle::detect ( const char* mangled ) {

	if ( !mangled || !mangled [ 0 ] )
		return scheme::none;

	if ( microsoft::is_mangled ( mangled ) )
		return scheme::microsoft;

	if ( rust::is_mangled ( mangled ) )
		return scheme::rust;

	if ( swift::is_mangled ( mangled ) )
		return scheme::swift;

	if ( itanium::is_mangled ( mangled ) )
		return scheme::itanium;

	return scheme::none;

}

bool demangle::demangle ( const char* mangled, wchar_t* out, int32_t room ) {

	switch ( detect ( mangled ) ) {

		case scheme::microsoft:
			return microsoft::demangle ( mangled, out, room );

		case scheme::itanium:
			return itanium::demangle ( mangled, out, room );

		case scheme::rust:
			return rust::demangle ( mangled, out, room );

		case scheme::swift:
			return swift::demangle ( mangled, out, room );

		default:
			return false;

	}

}

bool demangle::short_name ( const char* mangled, wchar_t* out, int32_t room ) {

	switch ( detect ( mangled ) ) {

		case scheme::microsoft:
			return microsoft::short_name ( mangled, out, room );

		case scheme::itanium:
			return itanium::short_name ( mangled, out, room );

		case scheme::rust:
			return rust::short_name ( mangled, out, room );

		case scheme::swift:
			return swift::short_name ( mangled, out, room );

		default:
			return false;

	}

}

bool demangle::display_name ( const char* mangled, wchar_t* out, int32_t room ) {

	if ( !short_name ( mangled, out, room ) )
		return false;

	int32_t length = 0;

	while ( out [ length ] )
		length++;

	if ( length > 19 && out [ length - 19 ] == L':' && out [ length - 18 ] == L':' && out [ length - 17 ] == L'h' ) {

		bool hash = true;

		for ( int32_t k = length - 16; k < length && hash; k++ )
			hash = ( out [ k ] >= L'0' && out [ k ] <= L'9' ) || ( out [ k ] >= L'a' && out [ k ] <= L'f' );

		if ( hash )
			out [ length - 19 ] = 0;

	}

	return true;

}