#include "demangle/microsoft/demangler/demangler.h"
#include "demangle/common/common.h"
#include "demangle/microsoft/nodes/nodes.h"
#include "demangle/microsoft/parser/parser.h"
#include "demangle/microsoft/printer/printer.h"

int32_t demangle::microsoft::bounded_length ( const char* text ) {

	int32_t length = 0;

	while ( text [ length ] && length <= demangle::microsoft::input_limit )
		length++;

	return length;

}

bool demangle::microsoft::run ( const char* mangled, wchar_t* out, int32_t room, bool brief ) {

	if ( !mangled || !out || room <= 0 || !demangle::microsoft::is_mangled ( mangled ) )
		return false;

	int32_t length = bounded_length ( mangled );

	if ( length > demangle::microsoft::input_limit )
		return false;

	demangle::microsoft::tree nodes;
	demangle::microsoft::parser reader ( nodes, mangled, length );
	int32_t root = reader.parse ( );

	if ( root < 0 )
		return false;

	demangle::output text;
	demangle::microsoft::printer writer ( nodes, text );

	if ( !writer.run ( root, brief ) )
		return false;

	return text.copy ( out, room );

}

bool demangle::microsoft::is_mangled ( const char* mangled ) {

	if ( !mangled )
		return false;

	if ( mangled [ 0 ] == '?' )
		return true;

	return mangled [ 0 ] == '.' && mangled [ 1 ] == '?' && mangled [ 2 ] == 'A';

}

bool demangle::microsoft::demangle ( const char* mangled, wchar_t* out, int32_t room ) {

	return run ( mangled, out, room, false );

}

bool demangle::microsoft::short_name ( const char* mangled, wchar_t* out, int32_t room ) {

	return run ( mangled, out, room, true );

}
