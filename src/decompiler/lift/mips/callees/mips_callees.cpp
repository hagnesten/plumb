#include "decompiler/lift/mips/callees/mips_callees.h"
#include "decompiler/lift/mips/effects/mips_effects.h"
#include "analysis/machine/machine.h"
#include "analysis/graph/graph.h"
#include "base/list/list.h"

bool decompiler::mips_wide_abi ( const analysis::database& db ) {

	if ( db.xlen == 64 )
		return true;

	return db.file && ( db.file->machine_flags & 0x20 ) != 0;

}

uint64_t decompiler::mips_arguments ( bool wide_abi ) {

	return wide_abi ? ( 0xFFull << 4 ) | ( 0xFFull << 44 ) : ( 0xFull << 4 ) | ( 1ull << 44 ) | ( 1ull << 46 );

}

uint64_t decompiler::mips_clobbered ( ) {

	return ( 1ull << 1 ) | ( 0x7FFFull << 1 ) | ( 3ull << 24 ) | ( 1ull << 31 ) | ( 0xFFFFFull << 32 );

}

uint64_t decompiler::mips_argument_mask ( int32_t integers, int32_t floats, bool wide_abi ) {

	uint64_t mask = 0;
	int32_t limit = wide_abi ? 8 : 4;

	for ( int32_t i = 0; i < integers && i < limit; i++ )
		mask |= 1ull << ( 4 + i );

	for ( int32_t i = 0; i < floats && i < ( wide_abi ? 8 : 2 ); i++ )
		mask |= 1ull << ( 44 + ( wide_abi ? i : i * 2 ) );

	return mask;

}

bool decompiler::mips_decode_at ( const analysis::database& db, uint64_t address, mips::instruction& out ) {

	analysis::machine_ins ins;

	if ( !analysis::machine_decode ( db, address, ins ) )
		return false;

	out = ins.body.as_mips;

	return out.valid ( );

}

void decompiler::mips_order ( base::list < mips::instruction >& list ) {

	for ( int32_t i = 0; i + 1 < list.count ( ); i++ ) {

		mips::instruction& control = list [ static_cast < size_t > ( i ) ];

		if ( !control.delay || control.control == mips::flow::BRANCH )
			continue;

		mips::instruction slot = list [ static_cast < size_t > ( i + 1 ) ];

		list [ static_cast < size_t > ( i + 1 ) ] = control;
		list [ static_cast < size_t > ( i ) ] = slot;
		i++;

	}

}

uint64_t decompiler::mips_entry_live ( const analysis::database& db, uint64_t function ) {

	analysis::function_graph graph;
	uint64_t arguments = mips_arguments ( mips_wide_abi ( db ) );

	if ( !analysis::build_graph ( db, function, graph ) || graph.blocks.empty ( ) )
		return ~0ull;

	int32_t count = graph.blocks.count ( );
	base::list < uint64_t > uses;
	base::list < uint64_t > defs;
	base::list < uint64_t > live_in;
	int32_t steps = 0;
	int32_t entry = -1;

	uses.fill ( static_cast < size_t > ( count ), 0 );
	defs.fill ( static_cast < size_t > ( count ), 0 );
	live_in.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t b = 0; b < count; b++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( b ) ];
		base::list < mips::instruction > list;
		uint64_t& used = uses [ static_cast < size_t > ( b ) ];
		uint64_t& made = defs [ static_cast < size_t > ( b ) ];

		if ( item.start == function )
			entry = b;

		for ( uint64_t at = item.start; at < item.end && steps < 20000; at += 4, steps++ ) {

			mips::instruction ins;

			if ( !mips_decode_at ( db, at, ins ) )
				break;

			list.push ( ins );

		}

		mips_order ( list );

		for ( const mips::instruction& ins : list ) {

			uint64_t use = 0;
			uint64_t def = 0;

			mips_effects ( ins, use, def );

			if ( mips_is_call ( ins ) ) {

				use &= ~arguments;
				def |= mips_clobbered ( );

			}

			used |= use & ~made;
			made |= def;

		}

	}

	if ( entry < 0 )
		return ~0ull;

	for ( bool changed = true; changed; ) {

		changed = false;

		for ( int32_t b = count - 1; b >= 0; b-- ) {

			const analysis::block& item = graph.blocks [ static_cast < size_t > ( b ) ];
			uint64_t out = 0;

			for ( int32_t e = 0; e < item.out_count; e++ )
				out |= live_in [ static_cast < size_t > ( graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to ) ];

			uint64_t in = uses [ static_cast < size_t > ( b ) ] | ( out & ~defs [ static_cast < size_t > ( b ) ] );

			if ( in != live_in [ static_cast < size_t > ( b ) ] ) {

				live_in [ static_cast < size_t > ( b ) ] = in;
				changed = true;

			}

		}

	}

	return live_in [ static_cast < size_t > ( entry ) ] & arguments;

}

int32_t decompiler::mips_result ( const analysis::database& db, uint64_t function ) {

	analysis::function_graph graph;
	bool integer = false;
	bool real = false;
	bool wide = false;

	if ( !analysis::build_graph ( db, function, graph ) )
		return 1;

	int32_t count = graph.blocks.count ( );
	base::list < int32_t > writer;

	writer.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t b = 0; b < count; b++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( b ) ];
		base::list < mips::instruction > list;

		for ( uint64_t at = item.start; at < item.end; at += 4 ) {

			mips::instruction ins;

			if ( !mips_decode_at ( db, at, ins ) )
				break;

			list.push ( ins );

		}

		mips_order ( list );

		for ( const mips::instruction& ins : list ) {

			uint64_t u = 0;
			uint64_t d = 0;

			mips_effects ( ins, u, d );

			if ( mips_is_call ( ins ) || ( d & ( 1ull << 2 ) ) )
				writer [ static_cast < size_t > ( b ) ] = 1;
			else if ( d & ( 1ull << 32 ) )
				writer [ static_cast < size_t > ( b ) ] = ( ( ins.code >> 21 ) & 31 ) == 17 || ( ins.code >> 26 ) == 53 ? 3 : 2;

		}

	}

	auto inherited = [ & ] ( auto& self, int32_t block, int32_t depth ) -> int32_t {

		if ( writer [ static_cast < size_t > ( block ) ] || depth > 6 )
			return writer [ static_cast < size_t > ( block ) ];

		int32_t found = 0;

		for ( const analysis::edge& link : graph.edges ) {

			if ( link.to == block && link.from != block && !found )
				found = self ( self, link.from, depth + 1 );

		}

		return found;

	};

	for ( int32_t b = 0; b < count; b++ ) {

		if ( !graph.blocks [ static_cast < size_t > ( b ) ].returns )
			continue;

		int32_t found = inherited ( inherited, b, 0 );

		if ( found >= 2 ) {

			real = true;
			wide = wide || found == 3;

		} else if ( found == 1 )
			integer = true;

	}

	if ( real && !integer )
		return wide ? 3 : 2;

	return integer ? 1 : 0;

}