#include "demangle/common/common.h"

void demangle::output::add ( const char* text ) {

	for ( ; text && *text; text++ )
		add ( *text );

}

void demangle::output::add ( const char* text, int32_t length ) {

	for ( int32_t i = 0; text && i < length; i++ )
		add ( text [ i ] );

}

void demangle::output::add ( char value ) {

	if ( chars.count ( ) >= limit ) {

		overflow = true;

		return;

	}

	chars.push ( value );

}

void demangle::output::number ( uint64_t value ) {

	char digits [ 24 ];
	int32_t count = 0;

	do {

		digits [ count++ ] = static_cast < char > ( '0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		add ( digits [ --count ] );

}

char demangle::output::back ( ) const {

	return chars.empty ( ) ? 0 : chars.back ( );

}

int32_t demangle::output::position ( ) const {

	return chars.count ( );

}

void demangle::output::rewind ( int32_t to ) {

	if ( to >= 0 && to < chars.count ( ) )
		chars.resize ( static_cast < size_t > ( to ) );

}

void demangle::output::clear ( ) {

	chars.clear ( );
	overflow = false;

}

bool demangle::output::full ( ) const {

	return overflow;

}

const char* demangle::output::data ( ) const {

	return chars.data ( );

}

bool demangle::output::copy ( wchar_t* out, int32_t room ) const {

	if ( !out || room <= 0 || overflow )
		return false;

	int32_t i = 0;

	for ( ; i < chars.count ( ) && i < room - 1; i++ )
		out [ i ] = static_cast < wchar_t > ( static_cast < uint8_t > ( chars [ static_cast < size_t > ( i ) ] ) );

	out [ i ] = 0;

	return true;

}

bool demangle::same ( slice value, const char* text ) {

	int32_t i = 0;

	for ( ; i < value.length; i++ ) {

		if ( text [ i ] != value.text [ i ] )
			return false;

	}

	return text [ i ] == 0;

}

bool demangle::begins ( slice value, const char* text ) {

	for ( int32_t i = 0; text [ i ]; i++ ) {

		if ( i >= value.length || text [ i ] != value.text [ i ] )
			return false;

	}

	return true;

}

int32_t demangle::length_of ( const char* text ) {

	int32_t length = 0;

	while ( text && text [ length ] )
		length++;

	return length;

}
