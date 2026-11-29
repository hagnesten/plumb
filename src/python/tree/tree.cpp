#include "python/tree/tree.h"
#include "python/words/words.h"

uint64_t python::text_hash ( const wchar_t* chars, int32_t length ) {

	uint64_t hash = 0xCBF29CE484222325ull;

	for ( int32_t i = 0; i < length; i++ ) {

		hash ^= static_cast < uint16_t > ( chars [ i ] );
		hash *= 0x100000001B3ull;

	}

	return hash == static_cast < uint64_t > ( -1 ) ? 0x1234567ull : hash;

}

int32_t python::program::intern ( const wchar_t* chars, int32_t length ) {

	if ( length < 0 ) {

		length = 0;

		while ( chars [ length ] )
			length++;

	}

	if ( buckets.count ( ) < ( names.count ( ) + 1 ) * 2 ) {

		int32_t room = buckets.empty ( ) ? 1024 : buckets.count ( ) * 2;

		buckets.fill ( static_cast < size_t > ( room ), -1 );

		for ( int32_t i = 0; i < names.count ( ); i++ ) {

			str_object* known = as_str ( names [ static_cast < size_t > ( i ) ] );
			uint32_t at = static_cast < uint32_t > ( known->hash ) & static_cast < uint32_t > ( room - 1 );

			while ( buckets [ at ] >= 0 )
				at = ( at + 1 ) & static_cast < uint32_t > ( room - 1 );

			buckets [ at ] = i;

		}

	}

	uint64_t hash = text_hash ( chars, length );
	uint32_t mask = static_cast < uint32_t > ( buckets.count ( ) - 1 );
	uint32_t at = static_cast < uint32_t > ( hash ) & mask;

	while ( buckets [ at ] >= 0 ) {

		str_object* known = as_str ( names [ static_cast < size_t > ( buckets [ at ] ) ] );

		if ( known->hash == hash && known->size ( ) == length ) {

			bool same = true;

			for ( int32_t i = 0; i < length && same; i++ )
				same = known->chars [ static_cast < size_t > ( i ) ] == chars [ i ];

			if ( same )
				return buckets [ at ];

		}

		at = ( at + 1 ) & mask;

	}

	str_object* made = new_str ( *memory, chars, length );

	made->hash = hash;
	made->hashed = true;
	names.push ( value::adopt ( made ) );
	buckets [ at ] = names.count ( ) - 1;

	return names.count ( ) - 1;

}

int32_t python::program::intern_value ( const value& text ) {

	str_object* given = as_str ( text );

	return intern ( given->text ( ), given->size ( ) );

}

int32_t python::program::constant ( const value& item ) {

	constants.push ( item );

	return constants.count ( ) - 1;

}

const wchar_t* python::program::name_text ( int32_t name ) const {

	if ( name < 0 || name >= names.count ( ) )
		return L"?";

	return as_str ( names [ static_cast < size_t > ( name ) ] )->text ( );

}

void python::program::seed ( ) {

	for ( int32_t i = 0; i < W_COUNT_OF_WORDS; i++ )
		intern ( word_texts [ i ], -1 );

}

void python::program::reset ( ) {

	nodes.clear ( );
	items.clear ( );
	functions.clear ( );
	params.clear ( );
	scopes.clear ( );
	constants.clear ( );
	names.clear ( );
	buckets.clear ( );
	root = -1;

}
