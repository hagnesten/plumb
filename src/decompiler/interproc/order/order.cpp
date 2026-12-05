#include "decompiler/interproc/order/order.h"
#include "analysis/calls/calls.h"

void decompiler::callee_order ( const analysis::database& db, base::list < int32_t >& out ) {

	int32_t total = db.functions.count ( );
	base::list < uint8_t > state;

	out.clear ( );
	state.fill ( static_cast < size_t > ( total ), 0 );

	for ( int32_t root = 0; root < total; root++ ) {

		if ( state [ static_cast < size_t > ( root ) ] )
			continue;

		base::list < int32_t > stack;
		base::list < int32_t > cursor;
		base::list < base::list < int32_t > > lists;
		base::list < int32_t > first;

		analysis::direct_callees ( db, root, first );
		stack.push ( root );
		cursor.push ( 0 );
		lists.push ( first );
		state [ static_cast < size_t > ( root ) ] = 1;

		while ( stack.count ( ) ) {

			size_t top = static_cast < size_t > ( stack.count ( ) - 1 );
			int32_t& position = cursor [ top ];

			if ( position < lists [ top ].count ( ) ) {

				int32_t callee = lists [ top ] [ static_cast < size_t > ( position ) ];

				position++;

				if ( state [ static_cast < size_t > ( callee ) ] )
					continue;

				state [ static_cast < size_t > ( callee ) ] = 1;

				base::list < int32_t > found;

				analysis::direct_callees ( db, callee, found );
				stack.push ( callee );
				cursor.push ( 0 );
				lists.push ( found );

				continue;

			}

			out.push ( stack.back ( ) );
			state [ static_cast < size_t > ( stack.back ( ) ) ] = 2;
			stack.remove_at ( top );
			cursor.remove_at ( top );
			lists.remove_at ( top );

		}

	}

}
