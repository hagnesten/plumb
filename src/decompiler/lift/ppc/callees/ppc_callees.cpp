#include "decompiler/lift/ppc/callees/ppc_callees.h"
#include "decompiler/lift/ppc/effects/ppc_effects.h"
#include "analysis/machine/machine.h"
#include "analysis/graph/graph.h"

uint8_t decompiler::ppc_convention ( const analysis::database& db ) {

	if ( db.xlen != 64 || !db.file )
		return 0;

	uint32_t flags = db.file->machine_flags & 3;

	if ( flags == 2 || ( !flags && !db.big ) )
		return 2;

	return 1;

}

uint64_t decompiler::ppc_gpr_bit ( uint32_t reg, bool wide ) {

	if ( reg >= 32 || reg == 1 || reg == 13 || ( wide && reg == 2 ) )
		return 0;

	return 1ull << reg;

}

uint64_t decompiler::ppc_fpr_bit ( uint32_t reg ) {

	return reg < 32 ? 1ull << ( 32 + reg ) : 0;

}

uint64_t decompiler::ppc_arguments ( bool wide ) {

	uint64_t mask = 0;

	for ( uint32_t r = 3; r <= 10; r++ )
		mask |= 1ull << r;

	for ( uint32_t f = 1; f <= ( wide ? 13u : 8u ); f++ )
		mask |= ppc_fpr_bit ( f );

	return mask;

}

uint64_t decompiler::ppc_clobbered ( ) {

	uint64_t mask = 1ull | ppc_ctr;

	for ( uint32_t r = 3; r <= 12; r++ )
		mask |= 1ull << r;

	for ( uint32_t f = 0; f <= 13; f++ )
		mask |= ppc_fpr_bit ( f );

	return mask;

}

uint64_t decompiler::ppc_argument_mask ( int32_t integers, int32_t floats ) {

	uint64_t mask = 0;

	for ( int32_t i = 0; i < integers && i < 8; i++ )
		mask |= 1ull << ( 3 + i );

	for ( int32_t i = 0; i < floats && i < 13; i++ )
		mask |= ppc_fpr_bit ( static_cast < uint32_t > ( 1 + i ) );

	return mask;

}

bool decompiler::ppc_decode_at ( const analysis::database& db, uint64_t address, ppc::instruction& out ) {

	analysis::machine_ins ins;

	if ( !analysis::machine_decode ( db, address, ins ) )
		return false;

	out = ins.body.as_ppc;

	return true;

}

uint64_t decompiler::ppc_global_entry ( const analysis::database& db, uint64_t address ) {

	ppc::instruction setup;

	if ( !address || db.xlen != 64 || db.function_starting ( address ) >= 0 || db.function_starting ( address - 8 ) < 0 )
		return address;

	return ppc_decode_at ( db, address - 8, setup ) && ( setup.code >> 16 ) == 0x3C4C ? address - 8 : address;

}

uint64_t decompiler::ppc_entry_live ( const analysis::database& db, uint64_t function ) {

	analysis::function_graph graph;
	bool wide = db.xlen == 64;
	uint64_t arguments = ppc_arguments ( wide );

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

			ppc::instruction ins;

			if ( !ppc_decode_at ( db, at, ins ) )
				break;

			uint64_t use = 0;
			uint64_t def = 0;

			ppc_effects ( ins, wide, use, def );

			if ( ppc_is_call ( ins ) ) {

				use &= ~arguments;
				def |= arguments;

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

int32_t decompiler::ppc_result ( const analysis::database& db, uint64_t function ) {

	analysis::function_graph graph;
	bool wide = db.xlen == 64;
	bool integer = false;
	bool real = false;

	if ( !analysis::build_graph ( db, function, graph ) )
		return 1;

	for ( const analysis::block& item : graph.blocks ) {

		uint64_t at = item.start;
		uint64_t def = 0;
		bool returns = false;
		bool called = false;
		int32_t step = 0;
		int32_t integer_at = -1;
		int32_t real_at = -1;

		while ( at < item.end ) {

			ppc::instruction ins;

			if ( !ppc_decode_at ( db, at, ins ) )
				break;

			uint64_t u = 0;
			uint64_t d = 0;

			ppc_effects ( ins, wide, u, d );
			def |= d;

			if ( ppc_is_call ( ins ) ) {

				called = true;
				integer_at = step;

			}

			if ( d & ( 1ull << 3 ) )
				integer_at = step;

			if ( d & ppc_fpr_bit ( 1 ) )
				real_at = step;

			returns = ppc_is_return ( ins );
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

		if ( !( def & ( ( 1ull << 3 ) | ppc_fpr_bit ( 1 ) ) ) && item.start != function ) {

			for ( const analysis::edge& link : graph.edges ) {

				if ( graph.blocks [ static_cast < size_t > ( link.to ) ].start != item.start )
					continue;

				const analysis::block& prior = graph.blocks [ static_cast < size_t > ( link.from ) ];
				uint64_t p = prior.start;

				while ( p < prior.end ) {

					ppc::instruction ins;

					if ( !ppc_decode_at ( db, p, ins ) )
						break;

					uint64_t u = 0;
					uint64_t d = 0;

					ppc_effects ( ins, wide, u, d );

					if ( d & ( 1ull << 3 ) )
						integer = true;

					if ( d & ppc_fpr_bit ( 1 ) )
						real = true;

					p += ins.length;

				}

			}

		}

	}

	if ( real && !integer )
		return 2;

	return integer ? 1 : 0;

}

uint64_t decompiler::ppc_stub_slot ( const analysis::database& db, uint64_t address ) {

	int32_t index = db.function_starting ( address );

	if ( index < 0 || !db.file )
		return 0;

	const analysis::function_info& item = db.functions [ static_cast < size_t > ( index ) ];

	if ( !( item.flags & analysis::THUNK ) || item.import < 0 )
		return 0;

	return db.file->imports [ static_cast < size_t > ( item.import ) ].slot;

}