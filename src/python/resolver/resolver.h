#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "python/tree/tree.h"

namespace python {

	class resolver {

	public:

		resolver ( program& target, problem& report ) : code ( target ), error ( report ) { }

		bool run ( );

	private:

		bool walk ( int32_t index, int32_t scope, bool binding_pass );

		bool walk_function ( int32_t function, int32_t scope, bool binding_pass );

		bool walk_items ( const node& item, int32_t scope, bool binding_pass );

		void add_local ( int32_t scope, int32_t name );

		int32_t find_local ( int32_t scope, int32_t name ) const;

		bool listed ( const base::list < int32_t >& names, int32_t name ) const;

		bool lexical ( int32_t scope, int32_t name, int32_t hops, node& item );

		void resolve_name ( int32_t index, int32_t scope );

		program& code;
		problem& error;

	};

}
