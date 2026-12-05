#include "isa/words/words.h"
#include "isa/printer/printer.h"

int32_t isa::instruction_text ( const instruction& ins, char* out, int32_t room ) {

	wchar_t wide [ 160 ];
	int32_t n = 0;

	format_text ( ins, wide, 160 );

	for ( int32_t i = 0; wide [ i ] && n < room - 1 && i < 159; i++ )
		out [ n++ ] = wide [ i ] < 128 ? static_cast < char > ( wide [ i ] ) : '?';

	out [ n ] = 0;

	return n;

}

bool isa::take_text ( const char*& at, const char* text ) {

	const char* p = at;

	while ( *text ) {

		if ( *p != *text )
			return false;

		p++;
		text++;

	}

	at = p;

	return true;

}

bool isa::take_value ( const char*& at, int64_t& value ) {

	const char* p = at;
	bool negative = false;

	while ( *p == '#' )
		p++;

	if ( *p == '-' ) {

		negative = true;
		p++;

	}

	if ( *p < '0' || *p > '9' )
		return false;

	uint64_t number = 0;

	if ( p [ 0 ] == '0' && ( p [ 1 ] == 'x' || p [ 1 ] == 'X' ) ) {

		p += 2;

		const char* start = p;

		for ( ;; p++ ) {

			char c = *p;
			int32_t digit = c >= '0' && c <= '9' ? c - '0' : ( c >= 'a' && c <= 'f' ? c - 'a' + 10 : ( c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1 ) );

			if ( digit < 0 )
				break;

			number = ( number << 4 ) | static_cast < uint64_t > ( digit );

		}

		if ( p == start )
			return false;

	} else {

		while ( *p >= '0' && *p <= '9' )
			number = number * 10 + static_cast < uint64_t > ( *p++ - '0' );

	}

	value = negative ? -static_cast < int64_t > ( number ) : static_cast < int64_t > ( number );
	at = p;

	return true;

}

int32_t isa::take_reg ( const char*& at, const char* prefix, int32_t count ) {

	const char* p = at;

	if ( !take_text ( p, prefix ) || *p < '0' || *p > '9' )
		return -1;

	int32_t number = 0;

	while ( *p >= '0' && *p <= '9' )
		number = number * 10 + ( *p++ - '0' );

	if ( number >= count || ( *p >= 'a' && *p <= 'z' ) || *p == ':' )
		return -1;

	at = p;

	return number;

}