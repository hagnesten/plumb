#include "decompiler/lift/arm32/lifter/arm32_lifter.h"
#include "decompiler/lift/arm32/machine/arm32_machine.h"
#include "decompiler/lift/arm32/callees/arm32_callees.h"
#include "decompiler/lift/constants/constants.h"
#include "decompiler/lift/flags/flags.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "analysis/machine/machine.h"
#include "base/strings/strings.h"

bool decompiler::arm32_tail_branch ( const builder& b, const arm32::instruction& ins, a32 kind ) {

	if ( kind != a32::B || ins.conditional ( ) || !ins.direct ( ) )
		return false;

	uint64_t target = ins.target ( ) & ~1ull;

	return target && ( b.db->function_starting ( target ) >= 0 || b.graph.block_at ( target ) < 0 );

}

bool decompiler::arm32_conditional_return ( const arm32::instruction& ins, a32 kind ) {

	return ins.conditional ( ) && arm32_is_return ( ins, kind );

}

void decompiler::arm32_split_predicated ( builder& b, a32_split& out ) {

	analysis::function_graph& graph = b.graph;
	base::list < analysis::block > old_blocks = graph.blocks;
	base::list < analysis::edge > old_edges = graph.edges;
	base::list < analysis::block > blocks;
	base::list < analysis::edge > edges;
	base::list < int32_t > first_of;
	base::list < int32_t > last_of;
	base::list < uint8_t > dropped;

	out.guard.clear ( );
	out.guarded.clear ( );
	out.flags_from.clear ( );

	auto add_block = [ & ] ( uint64_t start, uint64_t end, uint64_t last, int32_t instructions ) {

		analysis::block made;

		made.start = start;
		made.end = end;
		made.last = last;
		made.instructions = instructions;
		blocks.push ( made );
		out.guard.push ( -1 );
		out.guarded.push ( 0 );
		out.flags_from.push ( -1 );

		return blocks.count ( ) - 1;

	};

	auto link = [ & ] ( int32_t from, int32_t to, analysis::edge_kind kind ) {

		analysis::edge made;

		made.from = from;
		made.to = to;
		made.kind = kind;
		edges.push ( made );

	};

	for ( const analysis::block& item : old_blocks ) {

		base::list < arm32::instruction > list;

		for ( uint64_t at = item.start; at < item.end; ) {

			arm32::instruction ins;

			if ( !arm32_decode_at ( *b.db, at, ins ) )
				break;

			list.push ( ins );
			at += ins.length;

		}

		auto predicated = [ & ] ( int32_t j ) {

			const arm32::instruction& ins = list [ static_cast < size_t > ( j ) ];
			a32 kind = arm32_kind ( ins );
			bool terminal = j + 1 == list.count ( );

			if ( terminal && arm32_conditional_return ( ins, kind ) )
				return true;

			return ins.condition < 14 && ( ins.control == arm32::flow::NONE || ( ins.control == arm32::flow::CALL && !terminal ) ) && kind != a32::IT && !arm32_writes_flags ( ins, kind ) && !arm32_is_return ( ins, kind );

		};

		bool any = false;

		for ( int32_t j = 0; j < list.count ( ) && !any; j++ )
			any = predicated ( j );

		if ( !any ) {

			int32_t made = add_block ( item.start, item.end, item.last, item.instructions );

			blocks [ static_cast < size_t > ( made ) ].returns = item.returns;
			blocks [ static_cast < size_t > ( made ) ].leaves = item.leaves;
			first_of.push ( made );
			last_of.push ( made );
			dropped.push ( 0 );

			continue;

		}

		auto open_normal = [ & ] ( int32_t from_index, int32_t to_index ) {

			uint64_t start = from_index < list.count ( ) ? list [ static_cast < size_t > ( from_index ) ].address : item.end;
			uint64_t end = to_index < list.count ( ) ? list [ static_cast < size_t > ( to_index ) ].address : item.end;
			uint64_t last = to_index > from_index ? list [ static_cast < size_t > ( to_index - 1 ) ].address : start;

			return add_block ( start, end, last, to_index - from_index );

		};

		int32_t j = 0;
		bool absorbed = false;

		while ( j < list.count ( ) && !predicated ( j ) )
			j++;

		int32_t first = open_normal ( 0, j );
		int32_t current = first;

		while ( j < list.count ( ) ) {

			uint8_t cond = list [ static_cast < size_t > ( j ) ].condition;
			int32_t then_end = j;

			while ( then_end < list.count ( ) && predicated ( then_end ) && list [ static_cast < size_t > ( then_end ) ].condition == cond )
				then_end++;

			int32_t else_end = then_end;

			while ( else_end < list.count ( ) && predicated ( else_end ) && list [ static_cast < size_t > ( else_end ) ].condition == ( cond ^ 1 ) )
				else_end++;

			int32_t post_end = else_end;

			while ( post_end < list.count ( ) && !predicated ( post_end ) )
				post_end++;

			int32_t then_block = open_normal ( j, then_end );
			int32_t else_block = else_end > then_end ? open_normal ( then_end, else_end ) : -1;
			int32_t post = open_normal ( else_end, post_end );
			bool then_returns = then_end == list.count ( ) && else_block < 0;
			bool else_returns = else_block >= 0 && else_end == list.count ( );

			if ( then_returns ) {

				blocks [ static_cast < size_t > ( then_block ) ].returns = true;
				absorbed = true;

			}

			if ( else_returns ) {

				blocks [ static_cast < size_t > ( else_block ) ].returns = true;
				absorbed = true;

			}

			out.guard [ static_cast < size_t > ( current ) ] = cond;
			out.guarded [ static_cast < size_t > ( then_block ) ] = 1;

			if ( else_block >= 0 )
				out.guarded [ static_cast < size_t > ( else_block ) ] = 1;

			link ( current, then_block, analysis::edge_kind::TAKEN );
			link ( current, else_block >= 0 ? else_block : post, analysis::edge_kind::NOT_TAKEN );

			if ( !then_returns )
				link ( then_block, post, analysis::edge_kind::FALL );

			if ( else_block >= 0 && !else_returns )
				link ( else_block, post, analysis::edge_kind::FALL );

			out.flags_from [ static_cast < size_t > ( post ) ] = current;
			current = post;
			j = post_end;

		}

		blocks [ static_cast < size_t > ( current ) ].returns = item.returns && !absorbed;
		blocks [ static_cast < size_t > ( current ) ].leaves = item.leaves;
		first_of.push ( first );
		last_of.push ( current );
		dropped.push ( absorbed ? 1 : 0 );

	}

	for ( const analysis::edge& old : old_edges ) {

		if ( dropped [ static_cast < size_t > ( old.from ) ] && old.kind == analysis::edge_kind::TAKEN && old_blocks [ static_cast < size_t > ( old.to ) ].start == old_blocks [ static_cast < size_t > ( old.to ) ].end )
			continue;

		analysis::edge made = old;

		made.from = last_of [ static_cast < size_t > ( old.from ) ];
		made.to = first_of [ static_cast < size_t > ( old.to ) ];
		edges.push ( made );

	}

	graph.blocks = blocks;
	graph.edges = edges;
	b.reindex_edges ( );

}

uint64_t decompiler::arm32_call_uses ( builder& b, const arm32::instruction& ins, uint64_t written ) {

	bool hard = arm32_hard_float ( *b.db );
	uint64_t arguments = arm32_arguments ( hard );
	uint64_t direct = ins.direct ( ) ? ins.target ( ) & ~1ull : 0;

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
		bool parsed = parse_prototype ( declared, false, *shape, problem );

		if ( parsed ) {

			int32_t integers = 0;
			int32_t singles = 0;

			for ( int32_t p = 0; p < shape->count; p++ ) {

				bool real = ( shape->params [ p ].bits & FLOATING ) && !shape->params [ p ].pointer && hard;
				int32_t units = shape->params [ p ].size == 8 && !shape->params [ p ].pointer ? 2 : 1;

				if ( real )
					singles = ( units == 2 ? ( singles + 1 ) & ~1 : singles ) + units;
				else
					integers = ( units == 2 ? ( integers + 1 ) & ~1 : integers ) + units;

			}

			mask = arm32_argument_mask ( integers, singles );

			if ( shape->variadic )
				mask |= written & arguments;

		}

		delete shape;

		if ( parsed )
			return mask;

	}

	if ( count >= 0 )
		return arm32_argument_mask ( count, 0 ) | ( written & a32_float_bits & arguments );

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

			entry = arm32_entry_live ( *b.db, direct );
			b.callee_at.push ( direct );
			b.callee_mask.push ( entry );

		}

		if ( entry != ~0ull ) {

			int32_t integers = 0;
			int32_t singles = 0;

			for ( int32_t p = 0; p < 4; p++ ) {

				if ( entry & ( 1ull << p ) )
					integers = p + 1;

			}

			for ( int32_t p = 0; p < 16; p++ ) {

				if ( entry & ( 1ull << ( 32 + p ) ) )
					singles = p + 1;

			}

			return arm32_argument_mask ( integers, singles );

		}

	}

	return written & arguments;

}

bool decompiler::builder::lift_arm32 ( ) {

	for ( int32_t i = 0; i < 64; i++ )
		family_var [ i ] = -1;

	if ( !analysis::build_graph ( *db, function, graph ) )
		return false;

	int32_t original = graph.blocks.count ( );

	for ( int32_t i = 0; i < original; i++ ) {

		analysis::block item = graph.blocks [ static_cast < size_t > ( i ) ];
		arm32::instruction last;

		if ( !item.instructions || !arm32_decode_at ( *db, item.last, last ) || !arm32_conditional_return ( last, arm32_kind ( last ) ) )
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

	a32_split split;

	arm32_split_predicated ( *this, split );

	int32_t count = graph.blocks.count ( );
	bool hard = arm32_hard_float ( *db );
	base::list < base::list < arm32::instruction > > listings;
	base::list < base::list < a32 > > kinds;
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

			arm32::instruction ins;

			if ( !arm32_decode_at ( *db, at, ins ) )
				break;

			listings [ static_cast < size_t > ( i ) ].push ( ins );
			kinds [ static_cast < size_t > ( i ) ].push ( arm32_kind ( ins ) );
			at += ins.length;

		}

	}

	int32_t produced = arm32_result ( *db, function );
	uint64_t returned = produced == 3 ? 3ull << 32 : ( produced == 2 ? 1ull << 32 : ( produced == 0 ? 0 : 1ull ) );
	uint64_t arguments = arm32_arguments ( hard );

	float_return = produced >= 2;

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
		const base::list < arm32::instruction >& list = listings [ static_cast < size_t > ( i ) ];
		const base::list < a32 >& kind_list = kinds [ static_cast < size_t > ( i ) ];
		base::list < uint64_t >& step_use = ins_uses [ static_cast < size_t > ( i ) ];
		base::list < uint64_t >& step_def = ins_defs [ static_cast < size_t > ( i ) ];
		uint64_t written = 0;
		uint64_t use = 0;
		uint64_t def = 0;

		if ( list.empty ( ) && item.returns )
			use = returned;

		for ( int32_t k = 0; k < list.count ( ); k++ ) {

			const arm32::instruction& ins = list [ static_cast < size_t > ( k ) ];
			a32 kind = kind_list [ static_cast < size_t > ( k ) ];
			uint64_t u = 0;
			uint64_t d = 0;
			bool last = k + 1 == list.count ( );

			arm32_effects ( ins, kind, u, d );

			bool tail = last && !item.out_count && ( arm32_tail_branch ( *this, ins, kind ) || ( kind == a32::BX && !arm32_is_return ( ins, kind ) && graph.table < 0 ) );

			if ( arm32_is_call ( kind ) || tail ) {

				u |= arm32_call_uses ( *this, ins, written );

				if ( !tail )
					d |= arm32_clobbered ( );

				written = 0;

			} else if ( arm32_is_return ( ins, kind ) && !ins.conditional ( ) )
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
	int32_t singles = 0;

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( entry_live & ( 1ull << i ) )
			integers = i + 1;

	}

	for ( int32_t i = 0; i < 16; i++ ) {

		if ( entry_live & ( 1ull << ( 32 + i ) ) )
			singles = i + 1;

	}

	for ( int32_t i = 0; i < integers; i++ ) {

		int32_t var = register_var ( i );

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = i;
		vars [ static_cast < size_t > ( var ) ].size = 4;
		params = base::max ( params, i + 1 );

	}

	int32_t position = integers;
	uint32_t double_regs = 0;

	for ( const base::list < arm32::instruction >& list : listings ) {

		for ( const arm32::instruction& ins : list ) {

			for ( int32_t o = 0; o < ins.count; o++ ) {

				if ( ins.operands [ o ].type == arm32::kind::FP && ins.operands [ o ].size == arm32::bank::D && ins.operands [ o ].reg < 8 )
					double_regs |= 1u << ins.operands [ o ].reg;

			}

		}

	}

	for ( int32_t i = 0; i < singles; i++ ) {

		bool pair = i + 1 < singles + 1 && ( i & 1 ) == 0 && ( ( double_regs >> ( i / 2 ) ) & 1 );
		int32_t var = register_var ( 32 + i );

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = position;
		vars [ static_cast < size_t > ( var ) ].bits |= FLOATING;
		vars [ static_cast < size_t > ( var ) ].size = pair ? 8 : 4;
		params = base::max ( params, position + 1 );
		position++;

		if ( pair )
			i++;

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

	base::list < uint8_t > flags_known;
	base::list < block_code > end_flags;

	flags_known.fill ( static_cast < size_t > ( count ), 0 );
	end_flags.resize ( static_cast < size_t > ( count ) );

	arm32_machine* state = new arm32_machine ( );

	state->b = this;
	state->hard_float = hard;
	state->big = db->big;

	for ( int32_t i = 0; i < 16; i++ )
		state->high_vars [ i ] = -1;

	for ( int32_t index : order ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( index ) ];
		block_code& out_block = code [ static_cast < size_t > ( index ) ];
		const base::list < arm32::instruction >& list = listings [ static_cast < size_t > ( index ) ];
		const base::list < a32 >& kind_list = kinds [ static_cast < size_t > ( index ) ];
		base::list < uint64_t > after;
		uint64_t running = live_out [ static_cast < size_t > ( index ) ];

		after.resize ( list.size ( ) );

		for ( int32_t i = list.count ( ) - 1; i >= 0; i-- ) {

			after [ static_cast < size_t > ( i ) ] = running;
			running = ins_uses [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] | ( running & ~ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

		}

		state->start_block ( );
		state->delta = out_block.delta;
		state->guarded = split.guarded [ static_cast < size_t > ( index ) ] != 0;

		int32_t flag_origin = split.flags_from [ static_cast < size_t > ( index ) ];

		if ( flag_origin >= 0 ) {

			const block_code& origin = end_flags [ static_cast < size_t > ( flag_origin ) ];

			state->flag_kind = origin.flag_kind;
			state->flag_a = origin.flag_a;
			state->flag_b = origin.flag_b;
			state->flag_size = origin.flag_size;

		} else if ( flags_known [ static_cast < size_t > ( index ) ] ) {

			state->flag_kind = out_block.flag_kind;
			state->flag_a = out_block.flag_a;
			state->flag_b = out_block.flag_b;
			state->flag_size = out_block.flag_size;

		}

		out_block.first = statements.count ( );
		out_block.reachable = true;

		const arm32::instruction* last = list.empty ( ) ? nullptr : &list.back ( );
		a32 last_kind = list.empty ( ) ? a32::OTHER : kind_list.back ( );
		bool returning = last && arm32_is_return ( *last, last_kind ) && ( !last->conditional ( ) || state->guarded );

		for ( int32_t i = 0; i < list.count ( ); i++ ) {

			const arm32::instruction& ins = list [ static_cast < size_t > ( i ) ];
			a32 kind = kind_list [ static_cast < size_t > ( i ) ];
			bool terminal = i + 1 == list.count ( );

			state->call_mask = ins_uses [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ];

			if ( terminal && ins.control != arm32::flow::NONE && ins.control != arm32::flow::CALL && !( returning && ( kind == a32::POP || kind == a32::LDM || kind == a32::LOAD ) ) ) {

				state->wide_live = after [ static_cast < size_t > ( i ) ];
				state->now = ins.address;

				continue;

			}

			if ( terminal && arm32_conditional_return ( ins, kind ) && !state->guarded )
				continue;

			state->step ( ins, kind, after [ static_cast < size_t > ( i ) ], ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

			if ( state->delta < deepest )
				deepest = state->delta;

		}

		out_block.last = item.last;

		auto result_value = [ & ] ( ) {

			if ( produced >= 2 ) {

				arm32::operand reg;

				reg.type = arm32::kind::FP;
				reg.size = produced == 3 ? arm32::bank::D : arm32::bank::S;
				reg.reg = 0;
				returns_float = true;

				return state->fp_read ( reg );

			}

			return produced != 0 ? state->gpr ( 0 ) : -1;

		};

		int32_t guard = split.guard [ static_cast < size_t > ( index ) ];
		uint64_t running_live = live_out [ static_cast < size_t > ( index ) ];

		auto prefer_result = [ & ] ( int32_t cond, uint64_t at ) {

			if ( cond < 0 || cond > 5 || cond == 2 || cond == 3 || state->flag_c >= 0 || state->flag_kind != 1 || state->flag_a < 0 || state->flag_result < 0 )
				return;

			for ( int32_t slot = 0; slot < 15; slot++ ) {

				if ( state->regs [ slot ] < 0 || state->regs [ slot ] != state->flag_result || !( running_live & ( 1ull << slot ) ) )
					continue;

				state->materialize ( slot, at );
				state->set_flags ( 3, var_expr ( register_var ( slot ), 4 ), -1, 4 );

				break;

			}

		};

		if ( guard >= 0 ) {

			state->now = item.last;
			prefer_result ( guard, item.last );
			out_block.condition = state->test ( guard );
			out_block.end = term::BRANCH;

			for ( int32_t e = 0; e < item.out_count; e++ ) {

				const analysis::edge& link = graph.edges [ static_cast < size_t > ( item.first_out + e ) ];

				if ( link.kind == analysis::edge_kind::TAKEN )
					out_block.taken = link.to;
				else
					out_block.other = link.to;

			}

		} else if ( list.empty ( ) && item.returns ) {

			out_block.end = term::RETURN;
			out_block.returned = result_value ( );

		} else if ( returning ) {

			out_block.end = term::RETURN;
			out_block.returned = result_value ( );

		} else if ( last && ( ( last_kind == a32::B && last->conditional ( ) ) || last_kind == a32::CBZ || last_kind == a32::CBNZ || ( arm32_conditional_return ( *last, last_kind ) && !state->guarded ) ) ) {

			state->now = last->address;

			if ( last_kind == a32::CBZ || last_kind == a32::CBNZ ) {

				int32_t value = state->gpr ( last->operands [ 0 ].reg );

				out_block.condition = binary ( last_kind == a32::CBZ ? op::EQ : op::NE, value, constant ( 0, 4 ), 4 );

			} else {

				int32_t cond = last->condition;

				prefer_result ( cond, last->address );
				out_block.condition = state->test ( cond );

			}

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

		} else if ( last && ( last_kind == a32::TBB || last_kind == a32::TBH || ( graph.table >= 0 && item.out_count > 1 && last->control == arm32::flow::JUMP ) ) ) {

			int32_t selector = -1;

			for ( int32_t o = 0; o < last->count && selector < 0; o++ ) {

				const arm32::operand& m = last->operands [ o ];

				if ( m.type == arm32::kind::MEM && m.has_index )
					selector = state->gpr ( m.index );

			}

			out_block.end = term::SWITCH;
			out_block.selector = selector >= 0 ? selector : make ( op::INTRINSIC, 4, -1, -1, I_FLAGS );

		} else if ( last && last->control == arm32::flow::JUMP && item.out_count == 0 ) {

			out_block.end = term::TAIL;
			state->flush ( ~arm32_clobbered ( ) );
			state->call_mask = ins_uses [ static_cast < size_t > ( index ) ].back ( );
			out_block.returned = state->call ( *last, last->direct ( ) ? last->target ( ) : 0 );

		} else if ( ( !last && !item.out_count ) || ( last && last->control == arm32::flow::STOP ) || item.out_count == 0 )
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

		block_code& ended = end_flags [ static_cast < size_t > ( index ) ];

		ended.flag_kind = state->flag_c < 0 ? state->flag_kind : 0;
		ended.flag_a = state->flag_a;
		ended.flag_b = state->flag_b;
		ended.flag_size = state->flag_size;

		for ( int32_t e = 0; e < item.out_count; e++ ) {

			int32_t to = graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to;
			block_code& next = code [ static_cast < size_t > ( to ) ];

			if ( !next.delta_known ) {

				next.delta = state->delta;
				next.delta_known = true;

			}

			if ( !flags_known [ static_cast < size_t > ( to ) ] && next.preds == 1 && state->flag_c < 0 ) {

				next.flag_kind = state->flag_kind;
				next.flag_a = state->flag_a;
				next.flag_b = state->flag_b;
				next.flag_size = state->flag_size;
				flags_known [ static_cast < size_t > ( to ) ] = 1;

			}

		}

	}

	delete state;

	struct_slots ( );
	inner_addresses ( );

	for ( variable& item : vars ) {

		if ( ( item.kind == var_kind::STACK || item.kind == var_kind::PARAMETER ) && item.size == 0 )
			item.size = 4;

	}

	merge_stack_slots ( );
	propagate ( );

	uint64_t result_mask = returns_float ? ( 1ull << 32 ) : 1ull;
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