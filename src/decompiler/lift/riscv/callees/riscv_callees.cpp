#include "decompiler/lift/riscv/callees/riscv_callees.h"
#include "decompiler/lift/riscv/effects/riscv_effects.h"
#include "analysis/machine/machine.h"
#include "analysis/graph/graph.h"
#include "base/list/list.h"

uint64_t decompiler::riscv_arguments ( ) {

	return ( 0xFFull << 10 ) | ( 0xFFull << 42 );

}

uint64_t decompiler::riscv_clobbered ( ) {

	uint64_t integers = ( 1ull << 1 ) | ( 7ull << 5 ) | ( 0xFFull << 10 ) | ( 0xFull << 28 );
	uint64_t floats = ( 0xFFull << 32 ) | ( 0xFFull << 42 ) | ( 0xFull << 60 );

	return integers | floats;

}

uint64_t decompiler::riscv_argument_mask ( int32_t integers, int32_t floats ) {

	uint64_t mask = 0;

	for ( int32_t i = 0; i < integers && i < 8; i++ )
		mask |= 1ull << ( 10 + i );

	for ( int32_t i = 0; i < floats && i < 8; i++ )
		mask |= 1ull << ( 42 + i );

	return mask;

}

bool decompiler::riscv_decode_at ( const analysis::database& db, uint64_t address, riscv::instruction& out ) {

	analysis::machine_ins ins;

	if ( !analysis::machine_decode ( db, address, ins ) )
		return false;

	out = ins.body.as_risc;

	return out.valid ( );

}

uint64_t decompiler::riscv_entry_live ( const analysis::database& db, uint64_t function ) {

	analysis::function_graph graph;
	uint64_t arguments = riscv_arguments ( );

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

			riscv::instruction ins;

			if ( !riscv_decode_at ( db, at, ins ) )
				break;

			rv kind = riscv_kind ( ins );
			uint64_t use = 0;
			uint64_t def = 0;

			riscv_effects ( ins, kind, use, def );

			if ( riscv_is_call ( ins, kind ) ) {

				use &= ~arguments;
				def |= riscv_clobbered ( );

			}

			used |= use & ~made;
			made |= def;
			at += ins.length ? ins.length : 2;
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

int32_t decompiler::riscv_result ( const analysis::database& db, uint64_t function ) {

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

		for ( uint64_t at = item.start; at < item.end; ) {

			riscv::instruction ins;

			if ( !riscv_decode_at ( db, at, ins ) )
				break;

			rv kind = riscv_kind ( ins );
			uint64_t u = 0;
			uint64_t d = 0;

			riscv_effects ( ins, kind, u, d );

			if ( riscv_is_call ( ins, kind ) || ( d & ( 1ull << 10 ) ) )
				writer [ static_cast < size_t > ( b ) ] = 1;
			else if ( d & ( 1ull << 42 ) ) {

				rv_fields f = riscv_fields ( ins );

				writer [ static_cast < size_t > ( b ) ] = ( kind == rv::FP_LOAD ? f.funct3 == 3 : ( ( f.funct7 & 3 ) == 1 ) ) ? 3 : 2;

			}

			at += ins.length ? ins.length : 2;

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

			riscv::instruction ins;

			if ( !riscv_decode_at ( db, at, ins ) )
				break;

			rv kind = riscv_kind ( ins );
			uint64_t u = 0;
			uint64_t d = 0;

			riscv_effects ( ins, kind, u, d );

			if ( riscv_is_call ( ins, kind ) ) {

				called = true;
				integer_at = step;

			}

			if ( d & ( 1ull << 10 ) )
				integer_at = step;

			if ( d & ( 1ull << 42 ) ) {

				rv_fields f = riscv_fields ( ins );

				real_at = step;
				wide = kind == rv::FP_LOAD ? f.funct3 == 3 : ( ( f.funct7 & 3 ) == 1 );

			}

			returns = riscv_is_return ( ins, kind );
			at += ins.length ? ins.length : 2;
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