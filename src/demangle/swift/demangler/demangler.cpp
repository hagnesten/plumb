#include "demangle/swift/demangler/demangler.h"
#include "demangle/swift/printer/printer.h"

bool demangle::swift::is_mangled ( const char* mangled ) {

	if ( !mangled )
		return false;

	if ( mangled [ 0 ] == '$' && ( mangled [ 1 ] == 's' || mangled [ 1 ] == 'S' ) )
		return true;

	if ( mangled [ 0 ] == '_' && mangled [ 1 ] == '$' && ( mangled [ 2 ] == 's' || mangled [ 2 ] == 'S' ) )
		return true;

	return mangled [ 0 ] == '_' && mangled [ 1 ] == 'T' && mangled [ 2 ] == '0';

}

bool demangle::swift::run ( const char* mangled, wchar_t* out, int32_t room, bool brief ) {

	if ( !is_mangled ( mangled ) )
		return false;

	int32_t length = 0;

	while ( mangled [ length ] && length < input_limit )
		length++;

	if ( mangled [ length ] )
		return false;

	parser tree ( mangled, length );

	if ( !tree.run ( ) )
		return false;

	printer text ( tree, brief );

	text.run ( );

	return text.out.position ( ) > 0 && text.out.copy ( out, room );

}

bool demangle::swift::demangle ( const char* mangled, wchar_t* out, int32_t room ) {

	return run ( mangled, out, room, false );

}

bool demangle::swift::short_name ( const char* mangled, wchar_t* out, int32_t room ) {

	return run ( mangled, out, room, true );

}