#include "python/dict/dict.h"
#include "python/operators/operators.h"

bool python::same_identity ( const value& a, const value& b ) {

	return a.tag == b.tag && a.bits == b.bits;

}

const python::entry* python::find_text ( const table& map, const str_object* key ) {

	if ( map.slots.empty ( ) )
		return nullptr;

	uint64_t hash = key->hashed ? key->hash : text_hash ( key->text ( ), key->size ( ) );
	uint32_t mask = static_cast < uint32_t > ( map.slots.count ( ) - 1 );
	uint32_t at = static_cast < uint32_t > ( hash ) & mask;

	for ( ;; ) {

		int32_t slot = map.slots [ at ];

		if ( slot < 0 )
			return nullptr;

		const entry& item = map.entries [ static_cast < size_t > ( slot ) ];

		if ( item.hash == hash && item.key.is ( shape::STR ) && text_equal ( as_str ( item.key ), key ) )
			return &item;

		at = ( at + 1 ) & mask;

	}

}

bool python::interpreter::table_find ( const table& map, const value& key, uint64_t hash, int32_t& index ) {

	index = -1;

	if ( map.slots.empty ( ) )
		return true;

	uint32_t mask = static_cast < uint32_t > ( map.slots.count ( ) - 1 );
	uint32_t at = static_cast < uint32_t > ( hash ) & mask;

	for ( ;; ) {

		int32_t slot = map.slots [ at ];

		if ( slot < 0 )
			return true;

		const entry& item = map.entries [ static_cast < size_t > ( slot ) ];

		if ( item.hash == hash && !item.key.empty ( ) ) {

			if ( same_identity ( item.key, key ) ) {

				index = slot;

				return true;

			}

			value probe = item.key;
			bool same = false;

			if ( !equal ( probe, key, same ) )
				return false;

			if ( same ) {

				index = slot;

				return true;

			}

		}

		at = ( at + 1 ) & mask;

	}

}

void python::interpreter::table_rebuild ( table& map ) {

	if ( map.live != map.entries.count ( ) ) {

		base::list < entry > kept;

		kept.reserve ( static_cast < size_t > ( map.live ) );

		for ( entry& item : map.entries ) {

			if ( !item.key.empty ( ) )
				kept.push ( base::move ( item ) );

		}

		map.entries = base::move ( kept );

	}

	int32_t room = 8;

	while ( room < ( map.entries.count ( ) + 1 ) * 2 )
		room *= 2;

	map.slots.fill ( static_cast < size_t > ( room ), -1 );

	uint32_t mask = static_cast < uint32_t > ( room - 1 );

	for ( int32_t i = 0; i < map.entries.count ( ); i++ ) {

		uint32_t at = static_cast < uint32_t > ( map.entries [ static_cast < size_t > ( i ) ].hash ) & mask;

		while ( map.slots [ at ] >= 0 )
			at = ( at + 1 ) & mask;

		map.slots [ at ] = i;

	}

}

void python::interpreter::table_insert_new ( table& map, uint64_t hash, const value& key, const value& item ) {

	entry& made = map.entries.emplace ( );

	made.hash = hash;
	made.key = key;
	made.item = item;
	map.live++;

	if ( map.slots.count ( ) < map.entries.count ( ) * 2 ) {

		table_rebuild ( map );

		return;

	}

	uint32_t mask = static_cast < uint32_t > ( map.slots.count ( ) - 1 );
	uint32_t at = static_cast < uint32_t > ( hash ) & mask;

	while ( map.slots [ at ] >= 0 )
		at = ( at + 1 ) & mask;

	map.slots [ at ] = map.entries.count ( ) - 1;

}

bool python::interpreter::table_get ( const table& map, const value& key, value& out, bool& found ) {

	uint64_t hash = 0;
	int32_t index = -1;

	found = false;

	if ( !hash_of ( key, hash ) || !table_find ( map, key, hash, index ) )
		return false;

	if ( index >= 0 ) {

		out = map.entries [ static_cast < size_t > ( index ) ].item;
		found = true;

	}

	return true;

}

bool python::interpreter::table_has ( const table& map, const value& key, bool& found ) {

	uint64_t hash = 0;
	int32_t index = -1;

	found = false;

	if ( !hash_of ( key, hash ) || !table_find ( map, key, hash, index ) )
		return false;

	found = index >= 0;

	return true;

}

bool python::interpreter::table_set ( table& map, const value& key, const value& item ) {

	uint64_t hash = 0;
	int32_t index = -1;

	if ( !hash_of ( key, hash ) || !table_find ( map, key, hash, index ) )
		return false;

	if ( index >= 0 ) {

		map.entries [ static_cast < size_t > ( index ) ].item = item;

		return true;

	}

	table_insert_new ( map, hash, key, item );

	return true;

}

bool python::interpreter::table_remove ( table& map, const value& key, bool& found, value& removed ) {

	uint64_t hash = 0;
	int32_t index = -1;

	found = false;

	if ( !hash_of ( key, hash ) || !table_find ( map, key, hash, index ) )
		return false;

	if ( index < 0 )
		return true;

	entry& item = map.entries [ static_cast < size_t > ( index ) ];

	removed = base::move ( item.item );
	item.key.clear ( );
	item.item.clear ( );
	map.live--;
	found = true;

	if ( map.entries.count ( ) > map.live * 2 + 8 )
		table_rebuild ( map );

	return true;

}
