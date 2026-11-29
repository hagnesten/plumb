#include "demangle/demangle/demangle.h"
#include "demangle/itanium/demangler/demangler.h"
#include "demangle/microsoft/demangler/demangler.h"

demangle::scheme demangle::detect ( const char* mangled ) {

	if ( !mangled || !mangled [ 0 ] )
		return scheme::none;

	if ( microsoft::is_mangled ( mangled ) )
		return scheme::microsoft;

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

		default:
			return false;

	}

}
