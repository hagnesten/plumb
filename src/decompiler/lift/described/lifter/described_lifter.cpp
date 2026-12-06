#include "decompiler/lift/described/lifter/described_lifter.h"
#include "decompiler/lift/described/machine/described_machine.h"
#include "decompiler/lift/described/effects/described_effects.h"
#include "decompiler/lift/described/callees/described_callees.h"
#include "decompiler/lift/constants/constants.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "analysis/described/described.h"
#include "analysis/graph/graph.h"

const decompiler::dcpu* decompiler::described_table ( const analysis::database& db ) {

	const ::isa::description* cpu = analysis::described_cpu ( db );

	return cpu ? described_rules_for ( cpu->name ) : nullptr;

}

uint64_t decompiler::described_call_uses ( builder& b, const dcpu& cpu, const dins& ins, uint64_t written ) {

	int32_t window = described_window ( cpu, ins );
	uint64_t all = cpu.register_count >= 64 ? ~0ull : ( 1ull << cpu.register_count ) - 1;

	return ( described_call_mask ( b, cpu, ins, written >> window ) << window ) & all;

}

uint64_t decompiler::described_call_mask ( builder& b, const dcpu& cpu, const dins& ins, uint64_t written ) {

	uint64_t arguments = described_arguments ( cpu );

	if ( !ins.direct && ins.count == 1 && ins.ops [ 0 ].kind == dkind::IMM ) {

		int32_t id = -1;
		const dhelper* helper = described_helper ( cpu, ins.ops [ 0 ].value, id );

		if ( helper && helper->count >= 0 )
			return described_argument_mask ( cpu, helper->count );

		return written & arguments;

	}

	if ( !ins.direct || !ins.target )
		return written & arguments;

	uint64_t direct = ins.target;

	for ( int32_t i = 0; i < b.callee_at.count ( ); i++ ) {

		if ( b.callee_at [ static_cast < size_t > ( i ) ] == direct ) {

			uint64_t cached = b.callee_mask [ static_cast < size_t > ( i ) ];

			return cached == ~0ull ? written & arguments : cached;

		}

	}

	uint64_t entry = direct == b.function ? b.entry_live : described_entry_live ( *b.db, cpu, direct );

	if ( entry != ~0ull )
		entry = described_used_arguments ( cpu, entry, 0 );

	if ( direct != b.function ) {

		b.callee_at.push ( direct );
		b.callee_mask.push ( entry );

	}

	return entry == ~0ull ? written & arguments : entry;

}

bool decompiler::builder::lift_described ( ) {

	const dcpu* table = described_table ( *db );

	for ( int32_t i = 0; i < 64; i++ )
		family_var [ i ] = -1;

	if ( !table || !analysis::build_graph ( *db, function, graph ) )
		return false;

	const dcpu& cpu = *table;
	int32_t count = graph.blocks.count ( );
	base::list < base::list < dins > > listings;
	base::list < base::list < uint64_t > > ins_uses;
	base::list < base::list < uint64_t > > ins_defs;
	base::list < uint64_t > uses;
	base::list < uint64_t > defs;
	base::list < uint64_t > live_in;
	base::list < uint64_t > live_out;
	const dcpu own = described_frame ( *db, cpu, function );
	uint64_t returned = described_bit ( own, own.result );
	uint64_t arguments = described_arguments ( own );
	bool produced = described_result ( *db, cpu, function );

	listings.resize ( static_cast < size_t > ( count ) );
	ins_uses.resize ( static_cast < size_t > ( count ) );
	ins_defs.resize ( static_cast < size_t > ( count ) );
	uses.fill ( static_cast < size_t > ( count ), 0 );
	defs.fill ( static_cast < size_t > ( count ), 0 );
	live_in.fill ( static_cast < size_t > ( count ), 0 );
	live_out.fill ( static_cast < size_t > ( count ), 0 );
	code.resize ( static_cast < size_t > ( count ) );

	if ( !produced )
		returned = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];

		for ( uint64_t at = item.start; at < item.end; ) {

			dins& ins = listings [ static_cast < size_t > ( i ) ].emplace ( );

			if ( !described_decode_at ( *db, cpu, at, ins ) ) {

				listings [ static_cast < size_t > ( i ) ].pop ( );

				break;

			}

			at += ins.length;

		}

		base::list < dins >& list = listings [ static_cast < size_t > ( i ) ];

		for ( int32_t k = 0; k + 1 < list.count ( ); k++ ) {

			if ( !list [ static_cast < size_t > ( k ) ].raw.delay || list [ static_cast < size_t > ( k ) ].control == ::isa::flow::NONE )
				continue;

			if ( list [ static_cast < size_t > ( k ) ].raw.annulled ) {

				list.remove_at ( static_cast < size_t > ( k + 1 ) );

				continue;

			}

			dins* held = new dins ( list [ static_cast < size_t > ( k ) ] );

			list [ static_cast < size_t > ( k ) ] = list [ static_cast < size_t > ( k + 1 ) ];
			list [ static_cast < size_t > ( k + 1 ) ] = *held;
			delete held;
			k++;

		}

	}

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t i = 0; i < count; i++ ) {

			const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
			const base::list < dins >& list = listings [ static_cast < size_t > ( i ) ];
			base::list < uint64_t >& step_use = ins_uses [ static_cast < size_t > ( i ) ];
			base::list < uint64_t >& step_def = ins_defs [ static_cast < size_t > ( i ) ];
			uint64_t written = 0;
			uint64_t use = 0;
			uint64_t def = 0;

			step_use.clear ( );
			step_def.clear ( );

			if ( list.empty ( ) && item.returns )
				use = returned;

			for ( int32_t k = 0; k < list.count ( ); k++ ) {

				const dins& ins = list [ static_cast < size_t > ( k ) ];
				uint64_t u = 0;
				uint64_t d = 0;

				described_effects ( cpu, ins, u, d );

				if ( described_is_call ( ins ) ) {

					u |= described_call_uses ( *this, cpu, ins, written );
					d |= described_call_clobbers ( cpu, ins );
					written = 0;

				} else if ( described_is_return ( ins ) )
					u |= returned;
				else
					written |= d;

				step_use.push ( u );
				step_def.push ( d );
				use |= u & ~def;
				def |= d;

			}

			uses [ static_cast < size_t > ( i ) ] = use;
			defs [ static_cast < size_t > ( i ) ] = def;

		}

		for ( int32_t round = 0; round < 64; round++ ) {

			bool changed = false;

			for ( int32_t i = count - 1; i >= 0; i-- ) {

				const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
				uint64_t out_mask = 0;

				for ( int32_t e = 0; e < item.out_count; e++ )
					out_mask |= live_in [ static_cast < size_t > ( graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to ) ];

				uint64_t in_mask = uses [ static_cast < size_t > ( i ) ] | ( out_mask & ~defs [ static_cast < size_t > ( i ) ] );

				if ( out_mask != live_out [ static_cast < size_t > ( i ) ] || in_mask != live_in [ static_cast < size_t > ( i ) ] ) {

					live_out [ static_cast < size_t > ( i ) ] = out_mask;
					live_in [ static_cast < size_t > ( i ) ] = in_mask;
					changed = true;

				}

			}

			if ( !changed )
				break;

		}

		entry_live = count ? live_in [ 0 ] & arguments : 0;

	}

	uint64_t taken = described_used_arguments ( own, entry_live, 0 );
	int32_t position = 0;

	for ( int32_t i = 0; i < own.arguments; i++ ) {

		if ( !( taken & described_bit ( own, described_argument ( own, i ) ) ) )
			continue;

		int32_t var = register_var ( described_argument ( own, i ) );

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = position;
		vars [ static_cast < size_t > ( var ) ].size = cpu.width;
		position++;
		params = base::max ( params, position );

	}

	base::list < int32_t > order;
	base::list < uint8_t > seen;

	seen.fill ( static_cast < size_t > ( count ), 0 );
	order.push ( 0 );
	seen [ 0 ] = 1;
	code [ 0 ].delta_known = true;

	for ( int32_t k = 0; k < order.count ( ); k++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( order [ static_cast < size_t > ( k ) ] ) ];

		for ( int32_t e = 0; e < item.out_count; e++ ) {

			int32_t to = graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to;

			if ( !seen [ static_cast < size_t > ( to ) ] ) {

				seen [ static_cast < size_t > ( to ) ] = 1;
				order.push ( to );

			}

		}

	}

	for ( const analysis::edge& link : graph.edges )
		code [ static_cast < size_t > ( link.to ) ].preds++;

	described_machine* state = new described_machine ( );

	state->b = this;
	state->cpu = &cpu;

	for ( int32_t index : order ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( index ) ];
		block_code& out_block = code [ static_cast < size_t > ( index ) ];
		const base::list < dins >& list = listings [ static_cast < size_t > ( index ) ];
		base::list < uint64_t > after;
		uint64_t running = live_out [ static_cast < size_t > ( index ) ];

		after.resize ( list.size ( ) );

		for ( int32_t i = list.count ( ) - 1; i >= 0; i-- ) {

			after [ static_cast < size_t > ( i ) ] = running;
			running = ins_uses [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] | ( running & ~ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

		}

		state->start_block ( );
		state->delta = out_block.delta;
		out_block.first = statements.count ( );
		out_block.reachable = true;

		const dins* last = list.empty ( ) ? nullptr : &list.back ( );

		for ( int32_t i = 0; i < list.count ( ); i++ ) {

			const dins& ins = list [ static_cast < size_t > ( i ) ];
			bool counting = ins.rule && ins.rule->form == dform::ZERO_BRANCH && ( ins.rule->kind == dop::ADD || ins.rule->kind == dop::SUB );
			bool terminal = i + 1 == list.count ( ) && ins.control != ::isa::flow::NONE && !described_is_call ( ins ) && !counting;

			state->call_mask = ins_uses [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ];

			if ( terminal ) {

				state->wide_live = after [ static_cast < size_t > ( i ) ];
				state->now = ins.address;

				continue;

			}

			state->step ( ins, after [ static_cast < size_t > ( i ) ], ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

			if ( state->delta < deepest )
				deepest = state->delta;

		}

		out_block.last = item.last;

		if ( ( list.empty ( ) && item.returns ) || ( last && described_is_return ( *last ) ) ) {

			out_block.end = term::RETURN;
			out_block.returned = produced ? state->gpr ( own.result ) : -1;

		} else if ( last && last->control == ::isa::flow::BRANCH ) {

			state->now = last->address;
			out_block.condition = state->branch_test ( *last );
			out_block.end = term::BRANCH;

			for ( int32_t e = 0; e < item.out_count; e++ ) {

				const analysis::edge& link = graph.edges [ static_cast < size_t > ( item.first_out + e ) ];

				if ( link.kind == analysis::edge_kind::TAKEN )
					out_block.taken = link.to;
				else
					out_block.other = link.to;

			}

			if ( out_block.taken < 0 || out_block.other < 0 || out_block.taken == out_block.other ) {

				out_block.end = term::FALL;
				out_block.condition = -1;
				out_block.taken = out_block.taken < 0 ? out_block.other : out_block.taken;

			}

		} else if ( ( !last && !item.out_count ) || ( last && last->control == ::isa::flow::STOP ) || item.out_count == 0 )
			out_block.end = term::STOP;
		else {

			out_block.end = term::FALL;
			out_block.taken = graph.edges [ static_cast < size_t > ( item.first_out ) ].to;

		}

		uint64_t keep = live_out [ static_cast < size_t > ( index ) ];

		state->guard_a = out_block.condition;
		state->guard_b = out_block.selector;

		for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

			if ( state->regs [ slot ] >= 0 && ( keep & ( 1ull << slot ) ) && out_block.end != term::RETURN && out_block.end != term::TAIL )
				state->materialize ( slot, item.last );

		}

		out_block.condition = state->guard_a;
		out_block.selector = state->guard_b;
		state->guard_a = -1;
		state->guard_b = -1;
		out_block.count = statements.count ( ) - out_block.first;

		for ( int32_t e = 0; e < item.out_count; e++ ) {

			int32_t to = graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to;
			block_code& next = code [ static_cast < size_t > ( to ) ];

			if ( !next.delta_known ) {

				next.delta = state->delta;
				next.delta_known = true;

			}

		}

	}

	delete state;

	struct_slots ( );
	inner_addresses ( );

	for ( variable& item : vars ) {

		if ( ( item.kind == var_kind::STACK || item.kind == var_kind::PARAMETER ) && item.size == 0 )
			item.size = cpu.width;

		if ( item.kind == var_kind::REGISTER && item.size > cpu.width )
			item.size = cpu.width;

	}

	merge_stack_slots ( );
	propagate ( );

	for ( int32_t i = 0; i < count; i++ ) {

		block_code& item = code [ static_cast < size_t > ( i ) ];

		if ( item.end != term::RETURN )
			continue;

		if ( item.returned < 0 ) {

			if ( item.reachable )
				bare_return = true;

			continue;

		}

		returns_value = true;
		return_size = base::max ( return_size, exprs [ static_cast < size_t > ( item.returned ) ].size );

	}

	prune ( );
	fold_returns ( );
	split_webs ( );
	fold_constants ( );
	fold_constant_branches ( *this );

	if ( zero_paths )
		zero_edges ( );

	inline_temps ( );
	prune ( );
	merge_conditions ( );
	scale_counters ( );
	fold_divisions ( );
	infer_signs ( );
	guard_expressions ( );
	fold_constant_trees ( *this );
	fold_constant_branches ( *this );

	if ( condition_loads )
		reuse_condition_loads ( );

	if ( store_loads )
		reuse_store_loads ( );

	if ( constants_right )
		order_compares ( );

	if ( tested_vars )
		reuse_tested ( );

	return true;

}