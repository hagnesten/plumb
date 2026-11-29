#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace python {

	struct arena_block {

		uint8_t* start = nullptr;
		size_t size = 0;
		size_t used = 0;

	};

	class jit_arena {

	public:

		jit_arena ( ) = default;

		jit_arena ( const jit_arena& ) = delete;

		jit_arena& operator= ( const jit_arena& ) = delete;

		~jit_arena ( );

		void* place ( const uint8_t* bytes, int32_t size );

		void release ( );

		size_t total ( ) const;

	private:

		base::list < arena_block > blocks;

	};

}
