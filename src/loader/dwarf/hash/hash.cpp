#include "loader/dwarf/hash/hash.h"

uint64_t loader::dwarf::mix_hash ( uint64_t value ) {

	value ^= value >> 33;
	value *= 0xFF51AFD7ED558CCDull;
	value ^= value >> 33;
	value *= 0xC4CEB9FE1A85EC53ull;
	value ^= value >> 33;

	return value;

}

uint64_t loader::dwarf::hash_bytes ( const void* data, uint64_t size, uint64_t seed ) {

	const uint8_t* bytes = static_cast < const uint8_t* > ( data );
	uint64_t value = 0xCBF29CE484222325ull ^ seed;

	for ( uint64_t i = 0; i < size; i++ ) {

		value ^= bytes [ i ];
		value *= 0x100000001B3ull;

	}

	return mix_hash ( value );

}

uint64_t loader::dwarf::hash_text ( const wchar_t* text, uint64_t seed ) {

	uint64_t value = 0xCBF29CE484222325ull ^ seed;

	for ( ; text && *text; text++ ) {

		value ^= static_cast < uint16_t > ( *text );
		value *= 0x100000001B3ull;

	}

	return mix_hash ( value );

}

void loader::dwarf::hash_table::clear ( ) {

	keys.clear ( );
	values.clear ( );
	used = 0;
	mask = 0;

}

void loader::dwarf::hash_table::grow ( ) {

	uint64_t room = mask ? ( mask + 1 ) * 2 : 64;
	base::list < uint64_t > old_keys = base::move ( keys );
	base::list < int32_t > old_values = base::move ( values );

	keys.clear ( );
	values.clear ( );
	keys.fill ( static_cast < size_t > ( room ), 0 );
	values.fill ( static_cast < size_t > ( room ), -1 );
	mask = room - 1;
	used = 0;

	for ( size_t i = 0; i < old_values.size ( ); i++ ) {

		if ( old_values [ i ] >= 0 )
			add ( old_keys [ i ], old_values [ i ] );

	}

}

void loader::dwarf::hash_table::add ( uint64_t key, int32_t value ) {

	if ( value < 0 )
		return;

	if ( !mask || ( used + 1 ) * 4 > ( mask + 1 ) * 3 )
		grow ( );

	uint64_t slot = mix_hash ( key ) & mask;

	while ( values [ static_cast < size_t > ( slot ) ] >= 0 )
		slot = ( slot + 1 ) & mask;

	keys [ static_cast < size_t > ( slot ) ] = key;
	values [ static_cast < size_t > ( slot ) ] = value;
	used++;

}

int32_t loader::dwarf::hash_table::find ( uint64_t key ) const {

	uint64_t slot = ~0ull;

	return next ( key, slot );

}

int32_t loader::dwarf::hash_table::next ( uint64_t key, uint64_t& slot ) const {

	if ( !mask )
		return -1;

	slot = slot == ~0ull ? mix_hash ( key ) & mask : ( slot + 1 ) & mask;

	for ( uint64_t probes = 0; probes <= mask; probes++ ) {

		int32_t value = values [ static_cast < size_t > ( slot ) ];

		if ( value < 0 )
			return -1;

		if ( keys [ static_cast < size_t > ( slot ) ] == key )
			return value;

		slot = ( slot + 1 ) & mask;

	}

	return -1;

}
