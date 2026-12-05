#include "decompiler/lift/arm32/callees/arm32_callees.h"
#include "decompiler/lift/arm32/effects/arm32_effects.h"
#include "analysis/machine/machine.h"
#include "analysis/graph/graph.h"
#include "base/list/list.h"

bool decompiler::arm32_hard_float ( const analysis::database& db ) {

	if ( !db.file )
		return true;

	return ( db.file->machine_flags & 0x200 ) == 0;

}

uint64_t decompiler::arm32_arguments ( bool hard ) {

	return 0xFull | ( hard ? 0xFFFFull << 32 : 0 );

}

uint64_t decompiler::arm32_clobbered ( ) {

	return 0xFull | ( 1ull << 12 ) | ( 1ull << 14 ) | ( 0xFFFFull << 32 );

}

uint64_t decompiler::arm32_argument_mask ( int32_t integers, int32_t singles ) {

	uint64_t mask = 0;

	for ( int32_t i = 0; i < integers && i < 4; i++ )
		mask |= 1ull << i;

	for ( int32_t i = 0; i < singles && i < 16; i++ )
		mask |= 1ull << ( 32 + i );

	return mask;

}

bool decompiler::arm32_decode_at ( const analysis::database& db, uint64_t address, arm32::instruction& out ) {

	analysis::machine_ins ins;

	if ( !analysis::machine_decode ( db, address, ins ) )
		return false;

	out = ins.body.as_arm;

	return out.valid ( );

}

uint64_t decompiler::arm32_entry_live ( const analysis::database& db, uint64_t function ) {

	analysis::function_graph graph;
	uint64_t arguments = arm32_arguments ( arm32_hard_float ( db ) );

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
		uint64_t at = item.start;
		uint64_t& used = uses [ static_cast < size_t > ( b ) ];
		uint64_t& made = defs [ static_cast < size_t > ( b ) ];

		if ( item.start == function )
			entry = b;

		while ( at < item.end && steps < 20000 ) {

			arm32::instruction ins;

			if ( !arm32_decode_at ( db, at, ins ) )
				break;

			a32 kind = arm32_kind ( ins );
			uint64_t use = 0;
			uint64_t def = 0;

			arm32_effects ( ins, kind, use, def );

			if ( kind == a32::PUSH || kind == a32::STM || kind == a32::VPUSH ) {

				use = 0;
				def &= ~( 1ull << 13 );

			}

			if ( arm32_is_call ( kind ) ) {

				use &= ~arguments;
				def |= arm32_clobbered ( );

			}

			used |= use & ~made;
			made |= def;
			at += ins.length;
			steps++;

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

int32_t decompiler::arm32_result ( const analysis::database& db, uint64_t function ) {

	analysis::function_graph graph;
	bool integer = false;
	bool real = false;
	bool wide = false;
	bool hard = arm32_hard_float ( db );

	if ( !analysis::build_graph ( db, function, graph ) )
		return 1;

	int32_t count = graph.blocks.count ( );
	base::list < int32_t > writer;

	writer.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t b = 0; b < count; b++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( b ) ];

		for ( uint64_t at = item.start; at < item.end; ) {

			arm32::instruction ins;

			if ( !arm32_decode_at ( db, at, ins ) )
				break;

			a32 kind = arm32_kind ( ins );
			uint64_t u = 0;
			uint64_t d = 0;

			arm32_effects ( ins, kind, u, d );

			if ( arm32_is_call ( kind ) || ( d & 1 ) )
				writer [ static_cast < size_t > ( b ) ] = 1;
			else if ( hard && ( d & ( 1ull << 32 ) ) )
				writer [ static_cast < size_t > ( b ) ] = ( d & ( 1ull << 33 ) ) ? 3 : 2;

			at += ins.length;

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

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( b ) ];

		if ( !item.returns || writer [ static_cast < size_t > ( b ) ] )
			continue;

		int32_t found = inherited ( inherited, b, 0 );

		if ( found >= 2 ) {

			real = true;
			wide = wide || found == 3;

		} else if ( found == 1 )
			integer = true;

	}

	for ( const analysis::block& item : graph.blocks ) {

		uint64_t at = item.start;
		bool returns = false;
		bool called = false;
		int32_t step = 0;
		int32_t integer_at = -1;
		int32_t real_at = -1;

		while ( at < item.end ) {

			arm32::instruction ins;

			if ( !arm32_decode_at ( db, at, ins ) )
				break;

			a32 kind = arm32_kind ( ins );
			uint64_t u = 0;
			uint64_t d = 0;

			arm32_effects ( ins, kind, u, d );

			if ( arm32_is_call ( kind ) ) {

				called = true;
				integer_at = step;

			}

			if ( d & 1 )
				integer_at = step;

			if ( hard && ( d & ( 1ull << 32 ) ) ) {

				real_at = step;
				wide = ( d & ( 1ull << 33 ) ) != 0;

			}

			returns = arm32_is_return ( ins, kind );
			at += ins.length;
			step++;

		}

		if ( !returns )
			continue;

		if ( real_at >= 0 && real_at > integer_at )
			real = true;
		else if ( integer_at >= 0 )
			integer = true;

		if ( called && real_at < 0 )
			integer = true;

	}

	if ( real && !integer )
		return wide ? 3 : 2;

	return integer ? 1 : 0;

}