#include "demangle/itanium/demangler/demangler.h"
#include "demangle/common/common.h"
#include "demangle/itanium/nodes/nodes.h"
#include "demangle/itanium/parser/parser.h"
#include "demangle/itanium/printer/printer.h"

namespace {

	int32_t bounded_length ( const char* text ) {

		int32_t length = 0;

		while ( text [ length ] && length <= demangle::itanium::input_limit )
			length++;

		return length;

	}

	bool has_prefix ( const char* text, int32_t length ) {

		int32_t i = 0;

		while ( i < length && i < 5 && text [ i ] == '_' )
			i++;

		return i > 0 && i <= 4 && i < length && text [ i ] == 'Z';

	}

	bool render ( const char* text, int32_t length, demangle::output& into, bool brief ) {

		demangle::itanium::tree nodes;
		demangle::itanium::parser reader ( nodes, text, length );
		int32_t root = reader.parse ( );

		if ( root < 0 )
			return false;

		demangle::itanium::printer writer ( nodes, into );

		return writer.run ( root, brief );

	}

	int32_t global_prefix ( const char* text, int32_t length, bool& constructor ) {

		const char* forms [ ] = { "_GLOBAL__sub_I_", "_GLOBAL__sub_D_" };

		for ( int32_t f = 0; f < 2; f++ ) {

			int32_t size = demangle::length_of ( forms [ f ] );
			bool match = length > size;

			for ( int32_t i = 0; match && i < size; i++ )
				match = text [ i ] == forms [ f ] [ i ];

			if ( match ) {

				constructor = f == 0;

				return size;

			}

		}

		if ( length > 11 ) {

			bool match = true;
			const char* head = "_GLOBAL_";

			for ( int32_t i = 0; i < 8; i++ )
				match = match && text [ i ] == head [ i ];

			char separator = text [ 8 ];
			char which = text [ 9 ];

			if ( match && ( separator == '.' || separator == '_' || separator == '$' ) && ( which == 'I' || which == 'D' ) && text [ 10 ] == separator ) {

				constructor = which == 'I';

				return 11;

			}

		}

		return 0;

	}

	bool run ( const char* mangled, wchar_t* out, int32_t room, bool brief ) {

		if ( !mangled || !out || room <= 0 )
			return false;

		int32_t length = bounded_length ( mangled );

		if ( length > demangle::itanium::input_limit )
			return false;

		demangle::output text;
		bool constructor = false;
		int32_t skip = global_prefix ( mangled, length, constructor );

		if ( skip ) {

			text.add ( constructor ? "global constructors keyed to " : "global destructors keyed to " );

			const char* rest = mangled + skip;
			int32_t rest_length = length - skip;

			if ( !has_prefix ( rest, rest_length ) || !render ( rest, rest_length, text, brief ) ) {

				text.clear ( );
				text.add ( constructor ? "global constructors keyed to " : "global destructors keyed to " );
				text.add ( rest, rest_length );

			}

			return text.copy ( out, room );

		}

		const char* start = mangled;

		if ( length > 1 && start [ 0 ] == '.' && has_prefix ( start + 1, length - 1 ) ) {

			text.add ( '.' );
			start++;
			length--;

		}

		if ( !has_prefix ( start, length ) )
			return false;

		if ( !render ( start, length, text, brief ) )
			return false;

		return text.copy ( out, room );

	}

}

bool demangle::itanium::is_mangled ( const char* mangled ) {

	if ( !mangled )
		return false;

	int32_t length = bounded_length ( mangled );
	bool constructor = false;

	if ( global_prefix ( mangled, length, constructor ) )
		return true;

	if ( length > 1 && mangled [ 0 ] == '.' )
		return has_prefix ( mangled + 1, length - 1 );

	return has_prefix ( mangled, length );

}

bool demangle::itanium::demangle ( const char* mangled, wchar_t* out, int32_t room ) {

	return run ( mangled, out, room, false );

}

bool demangle::itanium::short_name ( const char* mangled, wchar_t* out, int32_t room ) {

	return run ( mangled, out, room, true );

}
