#include "decompiler/lift/mips/lifter/mips_lifter.h"
#include "decompiler/lift/mips/machine/mips_machine.h"
#include "decompiler/lift/mips/callees/mips_callees.h"
#include "decompiler/lift/mips/effects/mips_effects.h"
#include "decompiler/lift/constants/constants.h"
#include "decompiler/lift/flags/flags.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "analysis/machine/machine.h"
#include "base/strings/strings.h"

bool decompiler::mips_tail_jump ( const builder& b, const mips::instruction& ins ) {

	if ( ins.control != mips::flow::JUMP || mips_is_return ( ins ) )
		return false;

	if ( ins.direct ( ) ) {

		uint64_t target = ins.target ( );

		return target && ( b.db->function_starting ( target ) >= 0 || b.graph.block_at ( target ) < 0 );

	}

	return b.graph.table < 0;

}

int32_t decompiler::mips_branch_index ( const base::list < mips::instruction >& list ) {

	for ( int32_t i = list.count ( ) - 1; i >= 0 && i >= list.count ( ) - 2; i-- ) {

		if ( list [ static_cast < size_t > ( i ) ].control == mips::flow::BRANCH )
			return i;

	}

	return -1;

}

uint64_t decompiler::mips_call_uses ( builder& b, const mips::instruction& ins, uint64_t written ) {

	bool wide_abi = mips_wide_abi ( *b.db );
	uint64_t arguments = mips_arguments ( wide_abi );
	uint64_t direct = ins.direct ( ) ? ins.target ( ) : 0;

	if ( !direct ) {

		analysis::machine_ins step;

		if ( analysis::machine_decode ( *b.db, ins.address, step ) && step.direct )
			direct = step.target;

	}

	if ( !direct && ( ins.code >> 26 ) == 0 && b.pinned [ ( ins.code >> 21 ) & 31 ] )
		direct = b.pinned [ ( ins.code >> 21 ) & 31 ];

	if ( !direct && b.db->gp && ( ins.code >> 26 ) == 0 ) {

		uint32_t reg = ( ins.code >> 21 ) & 31;

		for ( uint64_t at = ins.address - 4; at + 40 > ins.address && at >= 4; at -= 4 ) {

			mips::instruction prior;

			if ( !mips_decode_at ( *b.db, at, prior ) )
				break;

			mips_fields f = mips_split ( prior );
			uint64_t use = 0;
			uint64_t def = 0;

			mips_effects ( prior, use, def );

			if ( !( def & mips_gpr_bit ( reg ) ) )
				continue;

			uint32_t copied = !f.rt ? f.rs : ( !f.rs ? f.rt : 0 );

			if ( f.opcode == 0 && ( f.funct == 33 || f.funct == 37 || f.funct == 45 ) && f.rd == reg && copied && b.pinned [ copied ] ) {

				direct = b.pinned [ copied ];

				break;

			}

			uint32_t width = f.opcode == 55 ? 8 : 4;
			uint64_t offset = 0;

			if ( ( f.opcode == 35 || f.opcode == 55 ) && f.rs == 29 && f.rt == reg ) {

				int64_t slot = f.imm;
				uint32_t source = 32;

				for ( uint64_t back = at - 4; back + 800 > at && back >= 4 && !direct; back -= 4 ) {

					mips::instruction earlier;

					if ( !mips_decode_at ( *b.db, back, earlier ) )
						break;

					mips_fields g = mips_split ( earlier );

					if ( source == 32 ) {

						if ( ( g.opcode == 43 || g.opcode == 63 ) && g.rs == 29 && g.imm == slot )
							source = g.rt;

						continue;

					}

					uint64_t u = 0;
					uint64_t d = 0;

					mips_effects ( earlier, u, d );

					if ( !( d & mips_gpr_bit ( source ) ) )
						continue;

					if ( ( g.opcode == 35 || g.opcode == 55 ) && g.rs == 28 && g.rt == source && b.file->offset_of ( b.db->gp + static_cast < uint64_t > ( g.imm ), offset ) && offset + width <= b.file->size ) {

						uint64_t value = 0;

						for ( uint32_t i = 0; i < width; i++ )
							value |= static_cast < uint64_t > ( b.file->data [ offset + i ] ) << ( b.db->big ? ( width - 1 - i ) * 8 : i * 8 );

						direct = value;

					}

					break;

				}

				break;

			}

			if ( ( f.opcode == 35 || f.opcode == 55 ) && f.rs == 28 && f.rt == reg && b.file->offset_of ( b.db->gp + static_cast < uint64_t > ( f.imm ), offset ) && offset + width <= b.file->size ) {

				uint64_t value = 0;

				for ( uint32_t i = 0; i < width; i++ )
					value |= static_cast < uint64_t > ( b.file->data [ offset + i ] ) << ( b.db->big ? ( width - 1 - i ) * 8 : i * 8 );

				direct = value;

			}

			break;

		}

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

			mask = mips_argument_mask ( integers, floats, wide_abi );

			if ( shape->variadic )
				mask |= written & arguments;

		}

		delete shape;

		if ( parsed )
			return mask;

	}

	if ( count >= 0 )
		return mips_argument_mask ( count, 0, wide_abi ) | ( written & mips_float_bits & arguments );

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

			entry = mips_entry_live ( *b.db, direct );
			b.callee_at.push ( direct );
			b.callee_mask.push ( entry );

		}

		if ( entry != ~0ull )
			return entry & arguments;

	}

	return written & arguments;

}

bool decompiler::builder::lift_mips ( ) {

	for ( int32_t i = 0; i < 64; i++ )
		family_var [ i ] = -1;

	if ( !analysis::build_graph ( *db, function, graph ) )
		return false;

	bool wide = db->xlen == 64;
	bool wide_abi = mips_wide_abi ( *db );
	int32_t count = graph.blocks.count ( );
	base::list < base::list < mips::instruction > > listings;
	base::list < base::list < uint64_t > > ins_uses;
	base::list < base::list < uint64_t > > ins_defs;
	base::list < uint64_t > uses;
	base::list < uint64_t > defs;
	base::list < uint64_t > live_in;
	base::list < uint64_t > live_out;

	listings.resize ( static_cast < size_t > ( count ) );
	ins_uses.resize ( static_cast < size_t > ( count ) );
	ins_defs.resize ( static_cast < size_t > ( count ) );
	uses.fill ( static_cast < size_t > ( count ), 0 );
	defs.fill ( static_cast < size_t > ( count ), 0 );
	live_in.fill ( static_cast < size_t > ( count ), 0 );
	live_out.fill ( static_cast < size_t > ( count ), 0 );
	code.resize ( static_cast < size_t > ( count ) );

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];

		for ( uint64_t at = item.start; at < item.end; at += 4 ) {

			mips::instruction ins;

			if ( !mips_decode_at ( *db, at, ins ) )
				break;

			listings [ static_cast < size_t > ( i ) ].push ( ins );

		}

		mips_order ( listings [ static_cast < size_t > ( i ) ] );

	}

	for ( int32_t r = 0; r < 32; r++ )
		pinned [ r ] = 0;

	if ( db->gp ) {

		int32_t writes [ 32 ] = { };
		uint64_t loaded [ 32 ] = { };

		for ( const base::list < mips::instruction >& list : listings ) {

			for ( const mips::instruction& ins : list ) {

				uint64_t use = 0;
				uint64_t def = 0;

				mips_effects ( ins, use, def );

				if ( mips_is_call ( ins ) )
					def |= mips_clobbered ( );

				for ( int32_t r = 1; r < 32; r++ ) {

					if ( !( def & ( 1ull << r ) ) )
						continue;

					mips_fields f = mips_split ( ins );
					bool restore = ( f.opcode == 35 || f.opcode == 55 ) && f.rs == 29 && ( ( r >= 16 && r <= 23 ) || r == 30 );

					if ( restore )
						continue;

					writes [ r ]++;
					uint32_t width = f.opcode == 55 ? 8 : 4;
					uint64_t offset = 0;

					if ( ( f.opcode == 35 || f.opcode == 55 ) && f.rs == 28 && f.rt == static_cast < uint32_t > ( r ) && file->offset_of ( db->gp + static_cast < uint64_t > ( f.imm ), offset ) && offset + width <= file->size ) {

						uint64_t value = 0;

						for ( uint32_t i = 0; i < width; i++ )
							value |= static_cast < uint64_t > ( file->data [ offset + i ] ) << ( db->big ? ( width - 1 - i ) * 8 : i * 8 );

						loaded [ r ] = value >= 0x1000 && file->section_at ( value ) >= 0 ? value : 0;

					}

				}

			}

		}

		for ( int32_t r = 1; r < 32; r++ ) {

			if ( writes [ r ] == 1 && loaded [ r ] && r != 28 && r != 29 )
				pinned [ r ] = loaded [ r ];

		}

	}

	int32_t produced = mips_result ( *db, function );
	uint64_t returned = produced >= 2 ? 1ull << 32 : ( produced == 0 ? 0 : 1ull << 2 );
	uint64_t arguments = mips_arguments ( wide_abi );

	float_return = produced >= 2;

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
		const base::list < mips::instruction >& list = listings [ static_cast < size_t > ( i ) ];
		base::list < uint64_t >& step_use = ins_uses [ static_cast < size_t > ( i ) ];
		base::list < uint64_t >& step_def = ins_defs [ static_cast < size_t > ( i ) ];
		uint64_t written = 0;
		uint64_t use = 0;
		uint64_t def = 0;

		if ( list.empty ( ) && item.returns )
			use = returned;

		for ( int32_t k = 0; k < list.count ( ); k++ ) {

			const mips::instruction& ins = list [ static_cast < size_t > ( k ) ];
			uint64_t u = 0;
			uint64_t d = 0;
			bool last = k + 1 == list.count ( );

			mips_effects ( ins, u, d );

			bool tail = last && !item.out_count && mips_tail_jump ( *this, ins );

			if ( mips_is_call ( ins ) || tail ) {

				u |= mips_call_uses ( *this, ins, written );

				if ( !tail )
					d |= mips_clobbered ( );

				written = 0;

			} else if ( mips_is_return ( ins ) )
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
	int32_t limit = wide_abi ? 8 : 4;

	for ( int32_t i = 0; i < limit; i++ ) {

		if ( entry_live & ( 1ull << ( 4 + i ) ) )
			integers = i + 1;

	}

	for ( int32_t i = 0; i < integers; i++ ) {

		int32_t var = register_var ( 4 + i );

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = i;
		vars [ static_cast < size_t > ( var ) ].size = wide ? 8 : 4;
		params = base::max ( params, i + 1 );

	}

	int32_t position = integers;

	for ( int32_t i = 0; i < ( wide_abi ? 8 : 2 ); i++ ) {

		uint32_t reg = static_cast < uint32_t > ( 12 + ( wide_abi ? i : i * 2 ) );

		if ( !( entry_live & ( 1ull << ( 32 + reg ) ) ) )
			continue;

		int32_t var = register_var ( static_cast < int32_t > ( 32 + reg ) );

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = position;
		vars [ static_cast < size_t > ( var ) ].bits |= FLOATING;
		vars [ static_cast < size_t > ( var ) ].size = 8;
		params = base::max ( params, position + 1 );
		position++;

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

	mips_machine* state = new mips_machine ( );

	state->b = this;
	state->wide = wide;
	state->wide_abi = wide_abi;
	state->big = db->big;
	state->pointer = db->gp;

	for ( int32_t index : order ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( index ) ];
		block_code& out_block = code [ static_cast < size_t > ( index ) ];
		const base::list < mips::instruction >& list = listings [ static_cast < size_t > ( index ) ];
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

		int32_t branch_at = mips_branch_index ( list );
		int32_t pending = -1;
		const mips::instruction* last = list.empty ( ) ? nullptr : &list.back ( );

		for ( int32_t i = 0; i < list.count ( ); i++ ) {

			const mips::instruction& ins = list [ static_cast < size_t > ( i ) ];

			state->call_mask = ins_uses [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ];
			state->now = ins.address;

			if ( i == branch_at ) {

				pending = state->branch_test ( ins );

				continue;

			}

			if ( i + 1 == list.count ( ) && ( ins.control == mips::flow::JUMP || ins.control == mips::flow::RETURN || ins.control == mips::flow::STOP ) ) {

				state->wide_live = after [ static_cast < size_t > ( i ) ];

				continue;

			}

			state->step ( ins, after [ static_cast < size_t > ( i ) ], ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

			if ( state->delta < deepest )
				deepest = state->delta;

		}

		out_block.last = item.last;

		auto result_value = [ & ] ( ) {

			if ( produced >= 2 ) {

				returns_float = true;

				return state->fpr ( 0, produced == 3 ? 8 : 4 );

			}

			return produced != 0 ? state->gpr ( 2 ) : -1;

		};

		if ( ( list.empty ( ) && item.returns ) || ( last && mips_is_return ( *last ) ) ) {

			out_block.end = term::RETURN;
			out_block.returned = result_value ( );

		} else if ( branch_at >= 0 && pending >= 0 ) {

			out_block.condition = pending;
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

		} else if ( last && last->control == mips::flow::JUMP && !last->direct ( ) && graph.table >= 0 && item.out_count > 1 ) {

			int32_t selector = -1;
			int32_t value = state->gpr ( ( last->code >> 21 ) & 31 );

			for ( int32_t depth = 0; depth < 5 && value >= 0; depth++ ) {

				const expr& node = exprs [ static_cast < size_t > ( value ) ];

				if ( node.kind == op::SHL && node.a >= 0 ) {

					selector = node.a;

					break;

				}

				value = node.kind == op::ADD || node.kind == op::LOAD || node.kind == op::CAST ? node.a : -1;

			}

			out_block.end = term::SWITCH;
			out_block.selector = selector >= 0 ? selector : make ( op::INTRINSIC, 4, -1, -1, I_FLAGS );

		} else if ( last && item.out_count == 0 && mips_tail_jump ( *this, *last ) ) {

			out_block.end = term::TAIL;
			state->flush ( ~mips_clobbered ( ) );
			state->call_mask = ins_uses [ static_cast < size_t > ( index ) ].back ( );
			out_block.returned = state->call ( *last, last->direct ( ) ? last->target ( ) : 0 );

		} else if ( ( !last && !item.out_count ) || ( last && last->control == mips::flow::STOP ) || item.out_count == 0 )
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
	mips_direct_calls ( *this );

	uint64_t result_mask = returns_float ? ( 1ull << 32 ) : ( 1ull << 2 );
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

	mips_direct_calls ( *this );

	return true;

}

void decompiler::mips_direct_calls ( builder& b ) {

	bool wide = b.db->xlen == 64;
	uint32_t unit = wide ? 8 : 4;

	for ( expr& node : b.exprs ) {

		if ( node.kind != op::CALL || node.value || node.a < 0 )
			continue;

		const expr& callee = b.exprs [ static_cast < size_t > ( node.a ) ];
		uint64_t address = static_cast < uint64_t > ( callee.value ) & ( wide ? ~0ull : 0xFFFFFFFFull );
		uint64_t offset = 0;

		if ( callee.kind == op::GLOBAL && b.file->offset_of ( address, offset ) && offset + unit <= b.file->size ) {

			uint64_t held = 0;

			for ( uint32_t i = 0; i < unit; i++ )
				held |= static_cast < uint64_t > ( b.file->data [ offset + i ] ) << ( b.db->big ? ( unit - 1 - i ) * 8 : i * 8 );

			if ( b.db->function_starting ( held ) >= 0 ) {

				node.value = static_cast < int64_t > ( held );
				node.a = -1;

			}

			continue;

		}

		if ( callee.kind == op::CONST && b.db->function_starting ( address ) >= 0 ) {

			node.value = static_cast < int64_t > ( address );
			node.a = -1;

		}

	}

}