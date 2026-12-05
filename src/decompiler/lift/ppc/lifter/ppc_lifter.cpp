#include "decompiler/lift/ppc/lifter/ppc_lifter.h"
#include "decompiler/lift/ppc/machine/ppc_machine.h"
#include "decompiler/lift/ppc/callees/ppc_callees.h"
#include "decompiler/lift/ppc/effects/ppc_effects.h"
#include "decompiler/lift/constants/constants.h"
#include "decompiler/lift/flags/flags.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "analysis/machine/machine.h"
#include "base/strings/strings.h"

uint32_t decompiler::ppc_write_bits ( uint64_t def ) {

	return static_cast < uint32_t > ( def & 0x7FFFFFFFull ) | ( ( def & ppc_float_bits ) ? 0x80000000u : 0u );

}

bool decompiler::ppc_tail_branch ( const builder& b, const ppc::instruction& ins ) {

	if ( ( ins.code >> 26 ) != 18 || ins.control != ppc::flow::JUMP )
		return false;

	uint64_t target = ins.target ( );

	return target && ( b.db->function_starting ( target ) >= 0 || b.graph.block_at ( target ) < 0 );

}

uint64_t decompiler::ppc_call_uses ( builder& b, const ppc::instruction& ins, uint64_t written ) {

	bool wide = b.db->xlen == 64;
	uint64_t arguments = ppc_arguments ( wide );
	uint64_t direct = ins.direct ( ) ? ins.target ( ) : 0;

	if ( direct ) {

		analysis::machine_ins step;

		if ( analysis::machine_decode ( *b.db, ins.address, step ) && step.direct )
			direct = step.target;

	}

	if ( !direct )
		return written & arguments;

	direct = ppc_global_entry ( *b.db, direct );

	uint64_t slot = ppc_stub_slot ( *b.db, direct );
	wchar_t name [ 200 ];
	const wchar_t* declared = b.names->prototype ( slot ? slot : direct );
	int32_t count = -1;

	if ( b.names->name ( slot ? slot : direct, true, name, 200 ) ) {

		if ( !declared )
			declared = api_prototype ( name );

		count = import_arguments ( name );

	}

	if ( declared ) {

		c_prototype* shape = new c_prototype ( );
		base::writer problem;
		uint64_t mask = 0;
		bool parsed = parse_prototype ( declared, true, *shape, problem );

		if ( parsed ) {

			int32_t integers = 0;
			int32_t floats = 0;

			for ( int32_t p = 0; p < shape->count; p++ ) {

				if ( ( shape->params [ p ].bits & FLOATING ) && !shape->params [ p ].pointer )
					floats++;
				else
					integers++;

			}

			mask = ppc_argument_mask ( integers, floats );

			if ( shape->variadic )
				mask |= written & arguments;

		}

		delete shape;

		if ( parsed )
			return mask;

	}

	if ( count >= 0 )
		return ppc_argument_mask ( count, 0 ) | ( written & ppc_float_bits & arguments );

	int32_t callee = b.db->function_starting ( direct );

	if ( callee >= 0 && !slot ) {

		uint64_t entry = ~0ull;
		bool cached = false;

		for ( int32_t i = 0; i < b.callee_at.count ( ) && !cached; i++ ) {

			if ( b.callee_at [ static_cast < size_t > ( i ) ] == direct ) {

				entry = b.callee_mask [ static_cast < size_t > ( i ) ];
				cached = true;

			}

		}

		if ( !cached ) {

			entry = ppc_entry_live ( *b.db, direct );
			b.callee_at.push ( direct );
			b.callee_mask.push ( entry );

		}

		if ( entry != ~0ull ) {

			int32_t integers = 0;
			int32_t floats = 0;

			for ( int32_t p = 0; p < 8; p++ ) {

				if ( entry & ( 1ull << ( 3 + p ) ) )
					integers = p + 1;

			}

			for ( int32_t p = 0; p < 13; p++ ) {

				if ( entry & ppc_fpr_bit ( static_cast < uint32_t > ( 1 + p ) ) )
					floats = p + 1;

			}

			return ppc_argument_mask ( integers, floats );

		}

	}

	return written & arguments;

}

bool decompiler::builder::lift_ppc ( ) {

	for ( int32_t i = 0; i < 64; i++ )
		family_var [ i ] = -1;

	if ( !analysis::build_graph ( *db, function, graph ) )
		return false;

	bool wide = db->xlen == 64;
	int32_t original = graph.blocks.count ( );

	for ( int32_t i = 0; i < original; i++ ) {

		analysis::block item = graph.blocks [ static_cast < size_t > ( i ) ];
		ppc::instruction last;

		if ( !item.instructions || !ppc_decode_at ( *db, item.last, last ) || !ppc_is_return ( last ) || !last.conditional || ( last.code & 1 ) )
			continue;

		analysis::block made;

		made.start = item.last + 1;
		made.end = item.last + 1;
		made.last = item.last;
		made.returns = true;
		graph.blocks.push ( made );

		analysis::edge link;

		link.from = i;
		link.to = graph.blocks.count ( ) - 1;
		link.kind = analysis::edge_kind::TAKEN;
		graph.edges.push ( link );

	}

	if ( graph.blocks.count ( ) != original )
		reindex_edges ( );

	int32_t count = graph.blocks.count ( );
	base::list < base::list < ppc::instruction > > listings;
	base::list < base::list < uint64_t > > ins_uses;
	base::list < base::list < uint64_t > > ins_defs;
	base::list < uint64_t > uses;
	base::list < uint64_t > defs;
	base::list < uint64_t > live_in;
	base::list < uint64_t > live_out;
	base::list < ppc_fields > entry_fields;
	base::list < uint8_t > fields_known;

	listings.resize ( static_cast < size_t > ( count ) );
	ins_uses.resize ( static_cast < size_t > ( count ) );
	ins_defs.resize ( static_cast < size_t > ( count ) );
	uses.fill ( static_cast < size_t > ( count ), 0 );
	defs.fill ( static_cast < size_t > ( count ), 0 );
	live_in.fill ( static_cast < size_t > ( count ), 0 );
	live_out.fill ( static_cast < size_t > ( count ), 0 );
	entry_fields.resize ( static_cast < size_t > ( count ) );
	fields_known.fill ( static_cast < size_t > ( count ), 0 );
	code.resize ( static_cast < size_t > ( count ) );

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];

		for ( uint64_t at = item.start; at < item.end; ) {

			ppc::instruction ins;

			if ( !ppc_decode_at ( *db, at, ins ) )
				break;

			listings [ static_cast < size_t > ( i ) ].push ( ins );
			at += ins.length;

		}

	}

	int32_t produced = ppc_result ( *db, function );
	uint64_t returned = produced == 2 ? ppc_fpr_bit ( 1 ) : ( produced == 0 ? 0 : ( 1ull << 3 ) );
	uint64_t arguments = ppc_arguments ( wide );

	float_return = produced == 2;

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
		const base::list < ppc::instruction >& list = listings [ static_cast < size_t > ( i ) ];
		base::list < uint64_t >& step_use = ins_uses [ static_cast < size_t > ( i ) ];
		base::list < uint64_t >& step_def = ins_defs [ static_cast < size_t > ( i ) ];
		uint64_t written = 0;
		uint64_t use = 0;
		uint64_t def = 0;

		if ( list.empty ( ) && item.returns )
			use = returned;

		for ( int32_t k = 0; k < list.count ( ); k++ ) {

			const ppc::instruction& ins = list [ static_cast < size_t > ( k ) ];
			uint64_t u = 0;
			uint64_t d = 0;
			bool last = k + 1 == list.count ( );

			ppc_effects ( ins, wide, u, d );

			bool switching = graph.table >= 0 && item.out_count > 1;
			bool tail = last && !item.out_count && ( ppc_tail_branch ( *this, ins ) || ( ( ins.code >> 26 ) == 19 && ppc_xo ( ins.code ) == 528 && ins.control == ppc::flow::JUMP && !switching ) );

			if ( ppc_is_call ( ins ) || tail ) {

				u |= ppc_call_uses ( *this, ins, written );

				if ( !tail )
					d |= ppc_clobbered ( );

				written = 0;

			} else if ( ppc_is_return ( ins ) )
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

		if ( entry_live & ( 1ull << ( 3 + i ) ) )
			integers = i + 1;

	}

	for ( int32_t i = 0; i < 13; i++ ) {

		if ( entry_live & ppc_fpr_bit ( static_cast < uint32_t > ( 1 + i ) ) )
			floats = i + 1;

	}

	for ( int32_t i = 0; i < integers; i++ ) {

		int32_t var = register_var ( 3 + i );

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = i;
		vars [ static_cast < size_t > ( var ) ].size = wide ? 8 : 4;
		params = base::max ( params, i + 1 );

	}

	for ( int32_t i = 0; i < floats; i++ ) {

		int32_t var = register_var ( 33 + i );

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = integers + i;
		vars [ static_cast < size_t > ( var ) ].bits |= FLOATING;
		vars [ static_cast < size_t > ( var ) ].size = 8;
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

	base::list < int32_t > joined;
	base::list < uint32_t > joined_bit;

	joined.fill ( static_cast < size_t > ( count ), -1 );
	joined_bit.fill ( static_cast < size_t > ( count ), 32 );

	auto field_ready = [ & ] ( auto& self, int32_t block, uint32_t field, int32_t depth ) -> bool {

		const base::list < ppc::instruction >& list = listings [ static_cast < size_t > ( block ) ];

		for ( int32_t i = list.count ( ) - 1; i >= 0; i-- ) {

			int32_t writes = ppc_field_writer ( list [ static_cast < size_t > ( i ) ], field );

			if ( writes )
				return writes == 1;

		}

		if ( depth >= 4 || code [ static_cast < size_t > ( block ) ].preds != 1 )
			return false;

		for ( const analysis::edge& link : graph.edges ) {

			if ( link.to == block )
				return link.from != block && self ( self, link.from, field, depth + 1 );

		}

		return false;

	};

	for ( int32_t i = 1; i < count; i++ ) {

		const base::list < ppc::instruction >& list = listings [ static_cast < size_t > ( i ) ];

		if ( list.empty ( ) || code [ static_cast < size_t > ( i ) ].preds < 2 )
			continue;

		const ppc::instruction& last = list.back ( );
		uint32_t bo = ( last.code >> 21 ) & 31;
		uint32_t bi = ( last.code >> 16 ) & 31;

		if ( ( last.code >> 26 ) != 16 || !( bo & 4 ) || ( bo & 16 ) )
			continue;

		bool neutral = true;

		for ( int32_t k = 0; k + 1 < list.count ( ) && neutral; k++ )
			neutral = ppc_field_writer ( list [ static_cast < size_t > ( k ) ], bi >> 2 ) == 0;

		bool ready = neutral;

		for ( const analysis::edge& link : graph.edges ) {

			if ( ready && link.to == i )
				ready = link.from != i && field_ready ( field_ready, link.from, bi >> 2, 0 );

		}

		if ( !ready )
			continue;

		variable& made = vars.emplace ( );

		made.kind = var_kind::REGISTER;
		made.size = 1;
		made.flags = true;
		made.offset = 100 + ( bi >> 2 );
		joined [ static_cast < size_t > ( i ) ] = vars.count ( ) - 1;
		joined_bit [ static_cast < size_t > ( i ) ] = bi;

	}

	write_at.clear ( );
	write_regs.clear ( );

	for ( int32_t index = 0; index < count; index++ ) {

		const base::list < ppc::instruction >& list = listings [ static_cast < size_t > ( index ) ];
		block_code& entry = code [ static_cast < size_t > ( index ) ];

		entry.writes_first = write_at.count ( );

		for ( int32_t i = 0; i < list.count ( ); i++ ) {

			uint32_t d = ppc_write_bits ( ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

			if ( !d )
				continue;

			write_at.push ( list [ static_cast < size_t > ( i ) ].address );
			write_regs.push ( d );

		}

		entry.writes_count = write_at.count ( ) - entry.writes_first;

	}

	ppc_machine* state = new ppc_machine ( );

	state->b = this;
	state->wide = wide;
	state->big = db->big;
	state->toc = wide ? db->gp : 0;

	for ( int32_t i = 0; i < 32; i++ )
		state->vector_vars [ i ] = -1;

	for ( int32_t index : order ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( index ) ];
		block_code& out_block = code [ static_cast < size_t > ( index ) ];
		const base::list < ppc::instruction >& list = listings [ static_cast < size_t > ( index ) ];
		base::list < uint64_t > after;
		uint64_t running = live_out [ static_cast < size_t > ( index ) ];

		after.resize ( list.size ( ) );

		for ( int32_t i = list.count ( ) - 1; i >= 0; i-- ) {

			after [ static_cast < size_t > ( i ) ] = running;
			running = ins_uses [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] | ( running & ~ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

		}

		state->start_block ( );
		state->delta = out_block.delta;
		state->fields = fields_known [ static_cast < size_t > ( index ) ] ? entry_fields [ static_cast < size_t > ( index ) ] : ppc_fields ( );
		state->join_var = joined [ static_cast < size_t > ( index ) ];
		state->join_bit = joined_bit [ static_cast < size_t > ( index ) ];
		out_block.first = statements.count ( );
		out_block.reachable = true;

		const ppc::instruction* last = list.empty ( ) ? nullptr : &list.back ( );
		bool switching = last && graph.table >= 0 && item.out_count > 1 && ( last->code >> 26 ) == 19 && ppc_xo ( last->code ) == 528;
		int32_t table_at = -1;
		uint32_t table_reg = 32;
		int32_t table_selector = -1;

		if ( switching ) {

			for ( int32_t i = list.count ( ) - 1; i >= 0 && table_at < 0; i-- ) {

				const ppc::instruction& ins = list [ static_cast < size_t > ( i ) ];
				uint32_t xo = ppc_xo ( ins.code );

				if ( ( ins.code >> 26 ) == 31 && ( xo == 23 || xo == 341 || xo == 21 || xo == 279 || xo == 343 || xo == 87 ) ) {

					table_at = i;
					table_reg = ( ins.code >> 11 ) & 31;

				}

			}

		}

		for ( int32_t i = 0; i < list.count ( ); i++ ) {

			const ppc::instruction& ins = list [ static_cast < size_t > ( i ) ];
			bool terminal = i + 1 == list.count ( ) && ins.control != ppc::flow::NONE && ins.control != ppc::flow::CALL;

			if ( i == table_at && table_reg < 32 ) {

				int32_t index_value = state->gpr ( table_reg, 4 );
				const expr& held = exprs [ static_cast < size_t > ( index_value ) ];

				if ( held.kind == op::SHL && held.a >= 0 )
					index_value = held.a;

				table_selector = index_value;

			}

			state->call_mask = ins_uses [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ];

			if ( terminal && ins.control == ppc::flow::JUMP && ( ins.code >> 26 ) == 18 && !item.out_count ) {

				state->wide_live = after [ static_cast < size_t > ( i ) ];
				state->now = ins.address;

				continue;

			}

			if ( !terminal || ins.control == ppc::flow::STOP )
				state->step ( ins, after [ static_cast < size_t > ( i ) ], ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

			if ( state->delta < deepest )
				deepest = state->delta;

		}

		out_block.last = item.last;

		if ( list.empty ( ) && item.returns ) {

			out_block.end = term::RETURN;

			if ( produced == 2 ) {

				out_block.returned = state->family_value ( 33 );
				returns_float = true;

			} else if ( produced != 0 )
				out_block.returned = state->gpr ( 3, wide ? 8 : 4 );

		} else if ( last && last->control == ppc::flow::BRANCH && ( ( last->code >> 26 ) == 16 || ppc_is_return ( *last ) ) ) {

			uint32_t bo = ( last->code >> 21 ) & 31;
			uint32_t bi = ( last->code >> 16 ) & 31;

			state->now = last->address;
			out_block.condition = state->branch_test ( bo, bi );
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

		} else if ( last && ppc_is_return ( *last ) && !last->conditional ) {

			out_block.end = term::RETURN;

			if ( produced == 2 ) {

				out_block.returned = state->family_value ( 33 );
				returns_float = true;

			} else if ( produced != 0 )
				out_block.returned = state->gpr ( 3, wide ? 8 : 4 );

		} else if ( switching ) {

			out_block.end = term::SWITCH;
			out_block.selector = table_selector >= 0 ? table_selector : make ( op::INTRINSIC, 4, -1, -1, I_FLAGS );

		} else if ( last && ( last->control == ppc::flow::JUMP ) && item.out_count == 0 ) {

			out_block.end = term::TAIL;
			state->flush ( ~ppc_clobbered ( ) );
			state->call_mask = ins_uses [ static_cast < size_t > ( index ) ].back ( );
			out_block.returned = state->call ( *last, ( last->code >> 26 ) == 18 ? last->target ( ) : 0 );

		} else if ( !last || last->control == ppc::flow::STOP || item.out_count == 0 )
			out_block.end = term::STOP;
		else {

			out_block.end = term::FALL;
			out_block.taken = graph.edges [ static_cast < size_t > ( item.first_out ) ].to;

		}

		for ( int32_t e = 0; e < item.out_count; e++ ) {

			int32_t to = graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to;

			if ( to != index && joined [ static_cast < size_t > ( to ) ] >= 0 ) {

				int32_t saved = state->join_var;

				state->join_var = -1;
				state->emit ( stmt::ASSIGN, var_expr ( joined [ static_cast < size_t > ( to ) ], 1 ), state->field_test ( joined_bit [ static_cast < size_t > ( to ) ], true ), item.last );
				state->join_var = saved;

			}

		}

		uint64_t keep = live_out [ static_cast < size_t > ( index ) ];

		state->guard_a = out_block.condition;
		state->guard_b = out_block.selector;

		int32_t flush_order [ machine_slots ];

		for ( int32_t slot = 0; slot < machine_slots; slot++ )
			flush_order [ slot ] = slot;

		if ( flush_by_definition ) {

			for ( int32_t i = 1; i < machine_slots; i++ ) {

				int32_t moving = flush_order [ i ];
				int32_t j = i - 1;

				while ( j >= 0 && state->reg_at [ flush_order [ j ] ] > state->reg_at [ moving ] ) {

					flush_order [ j + 1 ] = flush_order [ j ];
					j--;

				}

				flush_order [ j + 1 ] = moving;

			}

		}

		for ( int32_t k = 0; k < machine_slots; k++ ) {

			int32_t slot = flush_order [ k ];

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

			if ( !fields_known [ static_cast < size_t > ( to ) ] && next.preds == 1 ) {

				entry_fields [ static_cast < size_t > ( to ) ] = state->fields;
				fields_known [ static_cast < size_t > ( to ) ] = 1;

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

	uint64_t result_mask = returns_float ? ppc_fpr_bit ( 1 ) : ( 1ull << 3 );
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