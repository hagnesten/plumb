#include "decompiler/lift/described/callees/described_callees.h"
#include "decompiler/lift/described/effects/described_effects.h"
#include "analysis/machine/machine.h"
#include "analysis/graph/graph.h"
#include "base/list/list.h"

bool decompiler::described_decode_at ( const analysis::database& db, const dcpu& cpu, uint64_t address, dins& out ) {

	analysis::machine_ins ins;

	if ( !analysis::machine_decode ( db, address, ins ) || ins.cpu != analysis::isa::DESCRIBED )
		return false;

	if ( !ins.body.as_table.valid ( ) )
		return false;

	described_parse ( cpu, ins.body.as_table, out );
	out.length = ins.length ? static_cast < uint8_t > ( ins.length ) : out.length;
	out.direct = ins.direct;
	out.target = ins.target;

	return out.length != 0;

}

decompiler::dcpu decompiler::described_frame ( const analysis::database& db, const dcpu& cpu, uint64_t function ) {

	dcpu own = cpu;

	if ( !cpu.window_save )
		return own;

	uint64_t at = function;

	for ( int32_t i = 0; i < 6; i++ ) {

		dins* ins = new dins ( );

		if ( !described_decode_at ( db, cpu, at, *ins ) ) {

			delete ins;

			break;

		}

		bool saves = ins->rule && ins->rule->kind == dop::SAVE;
		bool stops = ins->control != ::isa::flow::NONE;

		at += ins->length;
		delete ins;

		if ( saves ) {

			own.first_argument = static_cast < int8_t > ( own.first_argument + 16 );
			own.result = static_cast < int8_t > ( own.result + 16 );

			break;

		}

		if ( stops )
			break;

	}

	return own;

}

uint64_t decompiler::described_entry_live ( const analysis::database& db, const dcpu& base_cpu, uint64_t function ) {

	analysis::function_graph graph;
	const dcpu cpu = described_frame ( db, base_cpu, function );
	uint64_t arguments = described_arguments ( cpu );
	int32_t shift = cpu.first_argument - base_cpu.first_argument;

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

			dins* ins = new dins ( );
			uint64_t use = 0;
			uint64_t def = 0;

			if ( !described_decode_at ( db, cpu, at, *ins ) ) {

				delete ins;

				break;

			}

			described_effects ( cpu, *ins, use, def );

			if ( described_is_call ( *ins ) ) {

				use &= ~arguments;
				def |= described_call_clobbers ( cpu, *ins );

			}

			used |= use & ~made;
			made |= def;
			at += ins->length;
			steps++;
			delete ins;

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

	return ( live_in [ static_cast < size_t > ( entry ) ] & arguments ) >> shift;

}

bool decompiler::described_result ( const analysis::database& db, const dcpu& cpu, uint64_t function ) {

	analysis::function_graph graph;
	const dcpu own = described_frame ( db, cpu, function );
	uint64_t result = described_bit ( cpu, own.result );

	if ( !analysis::build_graph ( db, function, graph ) )
		return true;

	int32_t count = graph.blocks.count ( );
	base::list < uint8_t > writer;

	writer.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t b = 0; b < count; b++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( b ) ];

		for ( uint64_t at = item.start; at < item.end; ) {

			dins* ins = new dins ( );
			uint64_t u = 0;
			uint64_t d = 0;

			if ( !described_decode_at ( db, cpu, at, *ins ) ) {

				delete ins;

				break;

			}

			described_effects ( cpu, *ins, u, d );

			if ( described_is_call ( *ins ) || ( d & result ) )
				writer [ static_cast < size_t > ( b ) ] = 1;

			at += ins->length;
			delete ins;

		}

	}

	for ( int32_t b = 0; b < count; b++ ) {

		if ( graph.blocks [ static_cast < size_t > ( b ) ].returns && writer [ static_cast < size_t > ( b ) ] )
			return true;

	}

	for ( bool moved = true; moved; ) {

		moved = false;

		for ( const analysis::edge& link : graph.edges ) {

			if ( link.from >= 0 && link.from < count && link.to >= 0 && link.to < count && writer [ static_cast < size_t > ( link.from ) ] && !writer [ static_cast < size_t > ( link.to ) ] ) {

				writer [ static_cast < size_t > ( link.to ) ] = 1;
				moved = true;

			}

		}

	}

	for ( int32_t b = 0; b < count; b++ ) {

		if ( graph.blocks [ static_cast < size_t > ( b ) ].returns && writer [ static_cast < size_t > ( b ) ] )
			return true;

	}

	return false;

}