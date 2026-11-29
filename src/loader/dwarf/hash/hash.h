#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace loader::dwarf {

	struct hash_table {

		base::list < uint64_t > keys;
		base::list < int32_t > values;
		uint64_t used = 0;
		uint64_t mask = 0;

		void clear ( );

		void add ( uint64_t key, int32_t value );

		int32_t find ( uint64_t key ) const;

		int32_t next ( uint64_t key, uint64_t& slot ) const;

		void grow ( );

	};

	uint64_t mix_hash ( uint64_t value );

	uint64_t hash_bytes ( const void* data, uint64_t size, uint64_t seed );

	uint64_t hash_text ( const wchar_t* text, uint64_t seed );

}
