#include "decompiler/lift/riscv/lifter/riscv_lifter.h"
#include "decompiler/lift/riscv/machine/riscv_machine.h"
#include "decompiler/lift/riscv/callees/riscv_callees.h"
#include "decompiler/lift/constants/constants.h"
#include "decompiler/lift/flags/flags.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "analysis/machine/machine.h"
#include "base/strings/strings.h"

bool decompiler::riscv_tail_jump ( const builder& b, const riscv::instruction& ins, rv kind ) {

	rv_fields f = riscv_fields ( ins );

	if ( kind == rv::JAL && f.rd == 0 ) {

		uint64_t target = ins.target ( );

		return target && ( b.db->function_starting ( target ) >= 0 || b.graph.block_at ( target ) < 0 );

	}

	return kind == rv::JALR && f.rd == 0 && !riscv_is_return ( ins, kind ) && b.graph.table < 0;

}

uint64_t decompiler::riscv_call_uses ( builder& b, const riscv::instruction& ins, uint64_t written ) {

	uint64_t arguments = riscv_arguments ( );
	rv kind = riscv_kind ( ins );
	uint64_t direct = kind == rv::JAL ? ins.target ( ) : 0;

	if ( !direct ) {

		analysis::machine_ins step;
		riscv::instruction high;

		if ( analysis::machine_decode ( *b.db, ins.address, step ) && step.direct )
			direct = step.target;
		else if ( ins.address >= 4 && riscv_decode_at ( *b.db, ins.address - 4, high ) && high.length == 4 )
			riscv::pair_target ( high, ins, direct );

	}

	if ( !direct )
		return written & arguments;

	wchar_t name [ 200 ];
	const wchar_t* declared = b.names->prototype ( direct );
	int32_t count = -1;

	if ( b.names->name ( direct, true, name, 200 ) ) {

		if ( !declared )
			declared = api_prototype ( name );

		count = import_arguments ( name );

	}

	if ( declared ) {

		c_prototype* shape = new c_prototype ( );
		base::writer problem;
		uint64_t mask = 0;
		bool parsed = parse_prototype ( declared, b.db->xlen == 64, *shape, problem );

		if ( parsed ) {

			int32_t integers = 0;
			int32_t floats = 0;

			for ( int32_t p = 0; p < shape->count; p++ ) {

				if ( ( shape->params [ p ].bits & FLOATING ) && !shape->params [ p ].pointer )
					floats++;
				else
					integers++;

			}

			mask = riscv_argument_mask ( integers, floats );

			if ( shape->variadic )
				mask |= written & arguments;

		}

		delete shape;

		if ( parsed )
			return mask;

	}

	if ( count >= 0 )
		return riscv_argument_mask ( count, 0 ) | ( written & rv_float_bits & arguments );

	int32_t callee = b.db->function_starting ( direct );

	if ( callee >= 0 && !( b.db->functions [ static_cast < size_t > ( callee ) ].flags & analysis::THUNK ) ) {

		uint64_t entry = ~0ull;
		bool cached = false;

		for ( int32_t i = 0; i < b.callee_at.count ( ) && !cached; i++ ) {

			if ( b.callee_at [ static_cast < size_t > ( i ) ] == direct ) {

				entry = b.callee_mask [ static_cast < size_t > ( i ) ];
				cached = true;

			}

		}

		if ( !cached ) {

			entry = riscv_entry_live ( *b.db, direct );
			b.callee_at.push ( direct );
			b.callee_mask.push ( entry );

		}

		if ( entry != ~0ull ) {

			int32_t integers = 0;
			int32_t floats = 0;

			for ( int32_t p = 0; p < 8; p++ ) {

				if ( entry & ( 1ull << ( 10 + p ) ) )
					integers = p + 1;

				if ( entry & ( 1ull << ( 42 + p ) ) )
					floats = p + 1;

			}

			return riscv_argument_mask ( integers, floats );

		}

	}

	return written & arguments;

}

bool decompiler::builder::lift_riscv ( ) {

	for ( int32_t i = 0; i < 64; i++ )
		family_var [ i ] = -1;

	if ( !analysis::build_graph ( *db, function, graph ) )
		return false;

	bool wide = db->xlen == 64;
	int32_t count = graph.blocks.count ( );
	base::list < base::list < riscv::instruction > > listings;
	base::list < base::list < rv > > kinds;
	base::list < base::list < uint64_t > > ins_uses;
	base::list < base::list < uint64_t > > ins_defs;
	base::list < uint64_t > uses;
	base::list < uint64_t > defs;
	base::list < uint64_t > live_in;
	base::list < uint64_t > live_out;

	listings.resize ( static_cast < size_t > ( count ) );
	kinds.resize ( static_cast < size_t > ( count ) );
	ins_uses.resize ( static_cast < size_t > ( count ) );
	ins_defs.resize ( static_cast < size_t > ( count ) );
	uses.fill ( static_cast < size_t > ( count ), 0 );
	defs.fill ( static_cast < size_t > ( count ), 0 );
	live_in.fill ( static_cast < size_t > ( count ), 0 );
	live_out.fill ( static_cast < size_t > ( count ), 0 );
	code.resize ( static_cast < size_t > ( count ) );

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];

		for ( uint64_t at = item.start; at < item.end; ) {

			riscv::instruction ins;

			if ( !riscv_decode_at ( *db, at, ins ) )
				break;

			listings [ static_cast < size_t > ( i ) ].push ( ins );
			kinds [ static_cast < size_t > ( i ) ].push ( riscv_kind ( ins ) );
			at += ins.length ? ins.length : 2;

		}

	}

	int32_t produced = riscv_result ( *db, function );
	uint64_t returned = produced >= 2 ? 1ull << 42 : ( produced == 0 ? 0 : 1ull << 10 );
	uint64_t arguments = riscv_arguments ( );

	float_return = produced >= 2;

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
		const base::list < riscv::instruction >& list = listings [ static_cast < size_t > ( i ) ];
		const base::list < rv >& kind_list = kinds [ static_cast < size_t > ( i ) ];
		base::list < uint64_t >& step_use = ins_uses [ static_cast < size_t > ( i ) ];
		base::list < uint64_t >& step_def = ins_defs [ static_cast < size_t > ( i ) ];
		uint64_t written = 0;
		uint64_t use = 0;
		uint64_t def = 0;

		if ( list.empty ( ) && item.returns )
			use = returned;

		for ( int32_t k = 0; k < list.count ( ); k++ ) {

			const riscv::instruction& ins = list [ static_cast < size_t > ( k ) ];
			rv kind = kind_list [ static_cast < size_t > ( k ) ];
			uint64_t u = 0;
			uint64_t d = 0;
			bool last = k + 1 == list.count ( );

			riscv_effects ( ins, kind, u, d );

			bool tail = last && !item.out_count && riscv_tail_jump ( *this, ins, kind );

			if ( riscv_is_call ( ins, kind ) || tail ) {

				u |= riscv_call_uses ( *this, ins, written );

				if ( !tail )
					d |= riscv_clobbered ( );

				written = 0;

			} else if ( riscv_is_return ( ins, kind ) )
				u |= returned;
			else
				written |= d & arguments;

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

	int32_t integers = 0;
	int32_t floats = 0;

	for ( int32_t i = 0; i < 8; i++ ) {

		if ( entry_live & ( 1ull << ( 10 + i ) ) )
			integers = i + 1;

		if ( entry_live & ( 1ull << ( 42 + i ) ) )
			floats = i + 1;

	}

	for ( int32_t i = 0; i < integers; i++ ) {

		int32_t var = register_var ( 10 + i );

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = i;
		vars [ static_cast < size_t > ( var ) ].size = wide ? 8 : 4;
		params = base::max ( params, i + 1 );

	}

	for ( int32_t i = 0; i < floats; i++ ) {

		bool single = true;

		for ( const base::list < riscv::instruction >& list : listings ) {

			for ( const riscv::instruction& ins : list ) {

				rv_fields f = riscv_fields ( ins );

				if ( ( f.opcode == 0x53 || ( f.opcode & 0x73 ) == 0x43 ) && ( f.rs1 == static_cast < uint32_t > ( 10 + i ) || f.rs2 == static_cast < uint32_t > ( 10 + i ) ) && ( f.funct7 & 3 ) == 1 )
					single = false;

			}

		}

		int32_t var = register_var ( 42 + i );

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = integers + i;
		vars [ static_cast < size_t > ( var ) ].bits |= FLOATING;
		vars [ static_cast < size_t > ( var ) ].size = single ? 4 : 8;
		params = base::max ( params, integers + i + 1 );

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

	riscv_machine* state = new riscv_machine ( );

	state->b = this;
	state->wide = wide;

	for ( int32_t index : order ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( index ) ];
		block_code& out_block = code [ static_cast < size_t > ( index ) ];
		const base::list < riscv::instruction >& list = listings [ static_cast < size_t > ( index ) ];
		const base::list < rv >& kind_list = kinds [ static_cast < size_t > ( index ) ];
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

		const riscv::instruction* last = list.empty ( ) ? nullptr : &list.back ( );
		rv last_kind = list.empty ( ) ? rv::OTHER : kind_list.back ( );

		for ( int32_t i = 0; i < list.count ( ); i++ ) {

			const riscv::instruction& ins = list [ static_cast < size_t > ( i ) ];
			rv kind = kind_list [ static_cast < size_t > ( i ) ];
			bool terminal = i + 1 == list.count ( ) && ins.control != riscv::flow::NONE && ins.control != riscv::flow::CALL && !riscv_is_call ( ins, kind );

			state->call_mask = ins_uses [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ];

			if ( terminal ) {

				state->wide_live = after [ static_cast < size_t > ( i ) ];
				state->now = ins.address;

				continue;

			}

			state->step ( ins, kind, after [ static_cast < size_t > ( i ) ], ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

			if ( state->delta < deepest )
				deepest = state->delta;

		}

		out_block.last = item.last;

		auto result_value = [ & ] ( ) {

			if ( produced >= 2 ) {

				returns_float = true;

				return state->fpr ( 10, produced == 3 ? 8 : 4 );

			}

			return produced != 0 ? state->gpr ( 10 ) : -1;

		};

		if ( ( list.empty ( ) && item.returns ) || ( last && riscv_is_return ( *last, last_kind ) ) ) {

			out_block.end = term::RETURN;
			out_block.returned = result_value ( );

		} else if ( last && last_kind == rv::BRANCH ) {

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

		} else if ( last && last_kind == rv::JALR && graph.table >= 0 && item.out_count > 1 ) {

			int32_t selector = -1;
			rv_fields f = riscv_fields ( *last );
			int32_t value = state->gpr ( f.rs1 );

			for ( int32_t depth = 0; depth < 4 && value >= 0; depth++ ) {

				const expr& node = exprs [ static_cast < size_t > ( value ) ];

				if ( node.kind == op::SHL && node.a >= 0 ) {

					selector = node.a;

					break;

				}

				value = node.kind == op::ADD || node.kind == op::LOAD || node.kind == op::CAST ? node.a : -1;

			}

			out_block.end = term::SWITCH;
			out_block.selector = selector >= 0 ? selector : make ( op::INTRINSIC, 4, -1, -1, I_FLAGS );

		} else if ( last && ( last_kind == rv::JAL || last_kind == rv::JALR ) && item.out_count == 0 && riscv_tail_jump ( *this, *last, last_kind ) ) {

			out_block.end = term::TAIL;
			state->flush ( ~riscv_clobbered ( ) );
			state->call_mask = ins_uses [ static_cast < size_t > ( index ) ].back ( );
			out_block.returned = state->call ( *last, last_kind == rv::JAL ? last->target ( ) : 0 );

		} else if ( ( !last && !item.out_count ) || ( last && last->control == riscv::flow::STOP ) || item.out_count == 0 )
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
			item.size = wide ? 8 : 4;

	}

	merge_stack_slots ( );
	propagate ( );

	uint64_t result_mask = returns_float ? ( 1ull << 42 ) : ( 1ull << 10 );
	base::list < uint8_t > reaching;

	reaching.fill ( static_cast < size_t > ( count ), 0 );

	for ( bool moved = true; moved; ) {

		moved = false;

		for ( const analysis::edge& link : graph.edges ) {

			if ( link.from < 0 || link.from >= count || link.to < 0 || link.to >= count || reaching [ static_cast < size_t > ( link.to ) ] )
				continue;

			if ( reaching [ static_cast < size_t > ( link.from ) ] || ( defs [ static_cast < size_t > ( link.from ) ] & result_mask ) ) {

				reaching [ static_cast < size_t > ( link.to ) ] = 1;
				moved = true;

			}

		}

	}

	for ( int32_t i = 0; i < count; i++ ) {

		block_code& item = code [ static_cast < size_t > ( i ) ];

		if ( item.end == term::RETURN && item.returned < 0 && item.reachable )
			bare_return = true;

		if ( item.end != term::RETURN || item.returned < 0 )
			continue;

		bool defined = produced > 0 || ( defs [ static_cast < size_t > ( i ) ] & result_mask ) != 0 || reaching [ static_cast < size_t > ( i ) ];

		if ( !defined ) {

			if ( item.reachable )
				bare_return = true;

			item.returned = -1;

			continue;

		}

		returns_value = true;
		return_size = base::max ( return_size, exprs [ static_cast < size_t > ( item.returned ) ].size );

	}

	if ( produced == 0 && !has_prototype ) {

		returns_value = false;
		bare_return = true;

		for ( block_code& item : code ) {

			if ( item.end == term::RETURN )
				item.returned = -1;

		}

	}

	prune ( );
	fold_returns ( );
	split_webs ( );
	fold_constants ( );
	fold_constant_branches ( *this );

	if ( zero_paths )
		zero_edges ( );

	if ( global_calls )
		global_reloads ( );

	inline_temps ( );
	prune ( );

	if ( api_result_type ( ) )
		narrow_webs ( );

	if ( pure_reloads )
		reload_pure_loads ( );

	merge_conditions ( );
	fold_switches ( );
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