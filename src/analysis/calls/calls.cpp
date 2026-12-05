#include "analysis/calls/calls.h"
#include "x86/instruction/instruction.h"
#include "arm64/instruction/instruction.h"

void analysis::direct_callees ( const database& db, int32_t index, base::list < int32_t >& out ) {

	const function_info& item = db.functions [ static_cast < size_t > ( index ) ];
	uint64_t at = item.start;

	auto add = [ & ] ( uint64_t target ) {

		if ( target >= item.start && target < item.end )
			return;

		int32_t callee = db.function_starting ( target );

		if ( callee < 0 || callee == index )
			return;

		for ( int32_t known : out ) {

			if ( known == callee )
				return;

		}

		out.push ( callee );

	};

	if ( db.arm && db.cpu == isa::ARM64 ) {

		for ( at = item.start & ~3ull; at + 4 <= item.end; at += 4 ) {

			arm64::instruction ins;

			if ( db.decode_arm ( at, ins ) && ( ins.control == arm64::flow::CALL || ins.control == arm64::flow::JUMP ) && ins.direct ( ) )
				add ( ins.target ( ) );

		}

		return;

	}

	while ( at < item.end ) {

		x86::instruction ins;

		if ( !db.is_start ( at ) || !db.decode ( at, ins ) ) {

			at++;

			continue;

		}

		at += ins.length;

		if ( ( ins.control == x86::flow::CALL || ins.control == x86::flow::JUMP ) && ins.direct ( ) )
			add ( ins.target ( ) );

	}

}

void analysis::call_graph ( const database& db, base::list < base::list < int32_t > >& callees, base::list < base::list < int32_t > >& callers ) {

	int32_t total = db.functions.count ( );

	callees.clear ( );
	callers.clear ( );
	callees.resize ( static_cast < size_t > ( total ) );
	callers.resize ( static_cast < size_t > ( total ) );

	for ( int32_t i = 0; i < total; i++ ) {

		direct_callees ( db, i, callees [ static_cast < size_t > ( i ) ] );

		for ( int32_t callee : callees [ static_cast < size_t > ( i ) ] )
			callers [ static_cast < size_t > ( callee ) ].push ( i );

	}

}
