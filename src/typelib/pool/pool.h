#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace typelib {

	uint32_t hash_text ( const char* text, int32_t length );

	bool same_chars ( const char* a, int32_t a_length, const char* b, int32_t b_length );

	class pool {

	public:

		pool ( );

		~pool ( );

		pool ( const pool& ) = delete;

		pool& operator= ( const pool& ) = delete;

		uint32_t intern ( const char* text, int32_t length );

		uint32_t intern ( const char* text );

		int32_t find ( const char* text, int32_t length ) const;

		int32_t find ( const char* text ) const;

		const char* text ( uint32_t id ) const;

		int32_t length ( uint32_t id ) const;

		int32_t count ( ) const;

		bool is ( uint32_t id, const char* value ) const;

		void reset ( );

		static constexpr int32_t block_size = 1 << 16;

	private:

		base::list < char* > blocks;
		char* current = nullptr;
		int32_t block_used = 0;
		int32_t block_room = 0;
		base::list < const char* > texts;
		base::list < int32_t > lengths;
		base::list < uint32_t > hashes;
		base::list < int32_t > slots;

		char* place ( int32_t length );

		void grow ( );

		void release ( );

	};

}
