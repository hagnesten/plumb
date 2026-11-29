#include "typelib/pool/pool.h"

uint32_t typelib::hash_text ( const char* text, int32_t length ) {

	uint32_t hash = 2166136261u;

	for ( int32_t i = 0; i < length; i++ ) {

		hash ^= static_cast < uint8_t > ( text [ i ] );
		hash *= 16777619u;

	}

	return hash;

}

bool typelib::same_chars ( const char* a, int32_t a_length, const char* b, int32_t b_length ) {

	if ( a_length != b_length )
		return false;

	for ( int32_t i = 0; i < a_length; i++ ) {

		if ( a [ i ] != b [ i ] )
			return false;

	}

	return true;

}

typelib::pool::pool ( ) {

	reset ( );

}

typelib::pool::~pool ( ) {

	release ( );

}

void typelib::pool::release ( ) {

	for ( char* block : blocks )
		runtime_release ( block );

	blocks.clear ( );
	current = nullptr;
	block_used = 0;
	block_room = 0;

}

void typelib::pool::reset ( ) {

	release ( );
	texts.clear ( );
	lengths.clear ( );
	hashes.clear ( );
	slots.fill ( 1024, -1 );
	intern ( "", 0 );

}

char* typelib::pool::place ( int32_t length ) {

	int32_t wanted = length + 1;

	if ( wanted > block_size / 4 ) {

		char* own = static_cast < char* > ( runtime_allocate ( static_cast < size_t > ( wanted ) ) );

		blocks.push ( own );

		return own;

	}

	if ( block_used + wanted > block_room ) {

		current = static_cast < char* > ( runtime_allocate ( block_size ) );
		blocks.push ( current );
		block_used = wanted;
		block_room = block_size;

		return current;

	}

	char* at = current + block_used;

	block_used += wanted;

	return at;

}

void typelib::pool::grow ( ) {

	int32_t room = slots.count ( ) * 2;

	slots.fill ( static_cast < size_t > ( room ), -1 );

	uint32_t mask = static_cast < uint32_t > ( room - 1 );

	for ( int32_t id = 0; id < texts.count ( ); id++ ) {

		uint32_t slot = hashes [ static_cast < size_t > ( id ) ] & mask;

		while ( slots [ slot ] >= 0 )
			slot = ( slot + 1 ) & mask;

		slots [ slot ] = id;

	}

}

int32_t typelib::pool::find ( const char* text, int32_t length ) const {

	uint32_t hash = hash_text ( text, length );
	uint32_t mask = static_cast < uint32_t > ( slots.count ( ) - 1 );
	uint32_t slot = hash & mask;

	while ( true ) {

		int32_t id = slots [ slot ];

		if ( id < 0 )
			return -1;

		if ( hashes [ static_cast < size_t > ( id ) ] == hash && same_chars ( texts [ static_cast < size_t > ( id ) ], lengths [ static_cast < size_t > ( id ) ], text, length ) )
			return id;

		slot = ( slot + 1 ) & mask;

	}

}

int32_t typelib::pool::find ( const char* text ) const {

	int32_t length = 0;

	while ( text [ length ] )
		length++;

	return find ( text, length );

}

uint32_t typelib::pool::intern ( const char* text, int32_t length ) {

	if ( length < 0 )
		length = 0;

	uint32_t hash = hash_text ( text, length );
	uint32_t mask = static_cast < uint32_t > ( slots.count ( ) - 1 );
	uint32_t slot = hash & mask;

	while ( true ) {

		int32_t id = slots [ slot ];

		if ( id < 0 )
			break;

		if ( hashes [ static_cast < size_t > ( id ) ] == hash && same_chars ( texts [ static_cast < size_t > ( id ) ], lengths [ static_cast < size_t > ( id ) ], text, length ) )
			return static_cast < uint32_t > ( id );

		slot = ( slot + 1 ) & mask;

	}

	char* stored = place ( length );

	for ( int32_t i = 0; i < length; i++ )
		stored [ i ] = text [ i ];

	stored [ length ] = 0;

	int32_t id = texts.count ( );

	texts.push ( stored );
	lengths.push ( length );
	hashes.push ( hash );
	slots [ slot ] = id;

	if ( texts.count ( ) * 2 > slots.count ( ) )
		grow ( );

	return static_cast < uint32_t > ( id );

}

uint32_t typelib::pool::intern ( const char* text ) {

	int32_t length = 0;

	while ( text [ length ] )
		length++;

	return intern ( text, length );

}

const char* typelib::pool::text ( uint32_t id ) const {

	return id < static_cast < uint32_t > ( texts.count ( ) ) ? texts [ id ] : "";

}

int32_t typelib::pool::length ( uint32_t id ) const {

	return id < static_cast < uint32_t > ( lengths.count ( ) ) ? lengths [ id ] : 0;

}

int32_t typelib::pool::count ( ) const {

	return texts.count ( );

}

bool typelib::pool::is ( uint32_t id, const char* value ) const {

	const char* mine = text ( id );
	int32_t i = 0;

	for ( ; value [ i ]; i++ ) {

		if ( mine [ i ] != value [ i ] )
			return false;

	}

	return mine [ i ] == 0;

}
