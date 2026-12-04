#include "fitting/address/address.h"
#include "base/strings/strings.h"

uint64_t fitting::address_term ( address_reader& reader ) {

	while ( *reader.at == L' ' )
		reader.at++;

	if ( *reader.at == L'[' ) {

		reader.at++;

		uint64_t inner = address_sum ( reader );

		while ( *reader.at == L' ' )
			reader.at++;

		if ( *reader.at != L']' ) {

			reader.failed = true;

			return 0;

		}

		reader.at++;

		uint64_t value = 0;

		if ( !gauge::read_pointer ( *reader.from, inner, value ) )
			reader.failed = true;

		return value;

	}

	if ( *reader.at == L'"' || *reader.at == L'<' ) {

		wchar_t close = *reader.at == L'"' ? L'"' : L'>';
		wchar_t name [ 260 ];
		int32_t length = 0;

		reader.at++;

		while ( *reader.at && *reader.at != close && length < 259 )
			name [ length++ ] = *reader.at++;

		name [ length ] = 0;

		if ( *reader.at == close )
			reader.at++;

		int32_t found = reader.modules ? gauge::module_named ( *reader.modules, name ) : -1;

		if ( found < 0 ) {

			reader.failed = true;

			return 0;

		}

		return ( *reader.modules ) [ static_cast < size_t > ( found ) ].base;

	}

	const wchar_t* start = reader.at;
	bool word = false;

	while ( *reader.at && *reader.at != L'+' && *reader.at != L'-' && *reader.at != L']' && *reader.at != L' ' ) {

		wchar_t c = *reader.at;

		if ( !( ( c >= L'0' && c <= L'9' ) || ( c >= L'a' && c <= L'f' ) || ( c >= L'A' && c <= L'F' ) || c == L'x' || c == L'X' ) )
			word = true;

		reader.at++;

	}

	int32_t length = static_cast < int32_t > ( reader.at - start );

	if ( !length ) {

		reader.failed = true;

		return 0;

	}

	if ( length > 2 && start [ 0 ] == L'0' && ( start [ 1 ] == L'x' || start [ 1 ] == L'X' ) ) {

		start += 2;
		length -= 2;

	} else if ( word ) {

		wchar_t name [ 260 ];
		int32_t k = 0;

		for ( ; k < length && k < 259; k++ )
			name [ k ] = start [ k ];

		name [ k ] = 0;

		int32_t found = reader.modules ? gauge::module_named ( *reader.modules, name ) : -1;

		if ( found < 0 ) {

			reader.failed = true;

			return 0;

		}

		return ( *reader.modules ) [ static_cast < size_t > ( found ) ].base;

	}

	uint64_t value = 0;

	for ( int32_t i = 0; i < length; i++ ) {

		wchar_t c = start [ i ];
		int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) );

		if ( digit < 0 ) {

			reader.failed = true;

			return 0;

		}

		value = ( value << 4 ) | static_cast < uint64_t > ( digit );

	}

	return value;

}

uint64_t fitting::address_sum ( address_reader& reader ) {

	uint64_t total = address_term ( reader );

	for ( ;; ) {

		while ( *reader.at == L' ' )
			reader.at++;

		wchar_t op = *reader.at;

		if ( ( op != L'+' && op != L'-' ) || reader.failed )
			return total;

		reader.at++;

		uint64_t next = address_term ( reader );

		total = op == L'+' ? total + next : total - next;

	}

}

bool fitting::evaluate_address ( const wchar_t* text, const gauge::source& from, const base::list < gauge::module_span >& modules, uint64_t& out ) {

	out = 0;

	if ( !text || !*text )
		return false;

	address_reader reader;

	reader.at = text;
	reader.from = &from;
	reader.modules = &modules;
	out = address_sum ( reader );

	while ( *reader.at == L' ' )
		reader.at++;

	return !reader.failed && !*reader.at;

}
