#include "decompiler/lift/arm64/lifter/arm64_lifter.h"
#include "decompiler/lift/arm64/machine/arm64_machine.h"
#include "decompiler/lift/arm64/callees/arm64_callees.h"
#include "decompiler/lift/arm64/neon/arm64_neon.h"
#include "decompiler/lift/arm64/joins/arm64_joins.h"
#include "decompiler/lift/arm64/canary/arm64_canary.h"
#include "decompiler/lift/arm64/abi/arm64_abi.h"
#include "decompiler/lift/constants/constants.h"
#include "decompiler/lift/flags/flags.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/lift/divisions/divisions.h"
#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "base/strings/strings.h"

uint32_t decompiler::arm64_write_bits ( uint64_t def ) {

	return static_cast < uint32_t > ( def & 0x7FFFFFFFull ) | ( ( def & a64_vectors ) ? 0x80000000u : 0u );

}

void decompiler::arm64_fold_quotients ( builder& b ) {

	int32_t total = b.exprs.count ( );

	for ( int32_t e = 0; e < total; e++ ) {

		const expr node = b.exprs [ static_cast < size_t > ( e ) ];

		if ( node.kind != op::SHR || node.size != 8 || node.a < 0 || node.b < 0 || b.exprs [ static_cast < size_t > ( node.b ) ].kind != op::CONST )
			continue;

		int32_t subject = -1;
		int64_t magic = 0;
		int64_t shift = 0;
		uint8_t bits = 0;

		if ( !a64_shifted_product ( b, e, subject, magic, shift, bits ) || bits != UNSIGNED || shift < 33 || magic <= 0 || magic > 0xFFFFFFFFll )
			continue;

		uint64_t divisor = magic_divisor32 ( static_cast < uint64_t > ( magic ), static_cast < int32_t > ( shift ) );

		if ( !divisor || !a64_unsigned_quotient ( static_cast < uint64_t > ( magic ), static_cast < int32_t > ( shift ), divisor, false ) )
			continue;

		int32_t quotient = b.make ( op::DIV, 4, subject, b.constant ( static_cast < int64_t > ( divisor ), 4 ), 0, UNSIGNED );
		expr& target = b.exprs [ static_cast < size_t > ( e ) ];

		target.kind = op::CAST;
		target.a = quotient;
		target.b = -1;
		target.bits = UNSIGNED;

	}

}

uint64_t decompiler::arm64_register_target ( const base::list < arm64::instruction >& list, int32_t at, uint8_t reg, bool& slot ) {

	slot = false;

	for ( int32_t i = at - 1; i >= 0; i-- ) {

		const arm64::instruction& ins = list [ static_cast < size_t > ( i ) ];
		a64 kind = a64_kind ( ins );
		uint64_t use = 0;
		uint64_t def = 0;

		a64_effects ( ins, kind, use, def );

		if ( kind == a64::BL || kind == a64::BLR )
			return 0;

		if ( !( def & ( 1ull << reg ) ) )
			continue;

		if ( ( kind == a64::ADRP || kind == a64::ADR ) && ins.count >= 2 )
			return slot ? 0 : static_cast < uint64_t > ( ins.operands [ 1 ].value );

		if ( kind == a64::ADD && ins.count >= 3 && ins.operands [ 2 ].type == arm64::kind::IMM && ins.operands [ 1 ].type == arm64::kind::REG ) {

			bool inner = false;
			uint64_t page = arm64_register_target ( list, i, ins.operands [ 1 ].reg, inner );
			uint64_t amount = static_cast < uint64_t > ( ins.operands [ 2 ].value ) << ( ins.operands [ 2 ].modifier == arm64::shift::LSL ? ins.operands [ 2 ].amount : 0 );

			return page && !inner ? page + amount : 0;

		}

		if ( kind == a64::LOAD && ins.count >= 2 && !slot ) {

			int32_t where = a64_memory_index ( ins );

			if ( where < 0 ) {

				slot = true;

				return ins.operands [ ins.count - 1 ].type == arm64::kind::LABEL ? static_cast < uint64_t > ( ins.operands [ ins.count - 1 ].value ) : 0;

			}

			const arm64::operand& m = ins.operands [ where ];

			if ( m.mode != arm64::addressing::OFFSET || m.reg == 31 )
				return 0;

			bool inner = false;
			uint64_t page = arm64_register_target ( list, i, m.reg, inner );

			if ( !page || inner )
				return 0;

			slot = true;

			return page + static_cast < uint64_t > ( m.value );

		}

		return 0;

	}

	return 0;

}

uint64_t decompiler::arm64_call_uses ( builder& b, const base::list < arm64::instruction >& list, int32_t at, a64 kind, uint64_t written ) {

	const arm64::instruction& ins = list [ static_cast < size_t > ( at ) ];
	uint64_t direct = 0;

	if ( kind == a64::BL )
		direct = ins.target ( );
	else if ( kind == a64::B )
		direct = arm64_tail_target ( *b.db, ins );
	else if ( ins.count && ins.operands [ 0 ].type == arm64::kind::REG ) {

		bool slot = false;

		written &= ~( 1ull << ( ins.operands [ 0 ].reg & 31 ) );
		direct = arm64_register_target ( list, at, ins.operands [ 0 ].reg, slot );

	}

	if ( !direct )
		return written & a64_arguments;

	if ( b.db->function_starting ( direct ) < 0 ) {

		uint64_t slot = arm64_stub_slot ( *b.db, direct );

		if ( slot )
			direct = slot;

	}

	wchar_t name [ 200 ];
	const wchar_t* declared = b.names->prototype ( direct );
	int32_t count = -1;

	if ( b.names->name ( direct, true, name, 200 ) ) {

		if ( base::same_text ( name, L"__chkstk" ) || base::same_text ( name, L"__chkstk_arm64" ) )
			return 0;

		if ( !declared )
			declared = api_prototype ( name );

		count = import_arguments ( name );

	}

	int32_t callee = b.db->function_starting ( direct );
	bool thunk = callee >= 0 && ( b.db->functions [ static_cast < size_t > ( callee ) ].flags & analysis::THUNK );

	if ( thunk && b.db->functions [ static_cast < size_t > ( callee ) ].import >= 0 ) {

		const wchar_t* imported = b.file->imports [ static_cast < size_t > ( b.db->functions [ static_cast < size_t > ( callee ) ].import ) ].name.get ( );

		if ( !declared )
			declared = api_prototype ( imported );

		if ( count < 0 )
			count = import_arguments ( imported );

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

			mask = arm64_argument_mask ( integers, floats );

			bool apple = b.file && ( b.file->type == loader::format::MACHO64 || b.file->type == loader::format::MACHO32 );
			int32_t listed = -1;

			if ( shape->variadic && integers > 0 && integers <= 8 && !apple ) {

				bool slot = false;
				uint8_t kinds [ 32 ];
				uint64_t text = arm64_register_target ( list, at, static_cast < uint8_t > ( integers - 1 ), slot );

				listed = !slot && text ? arm64_format_kinds ( *b.file, text, kinds, 32 ) : -1;

				int32_t more_integers = integers;
				int32_t more_floats = floats;

				for ( int32_t i = 0; i < listed; i++ ) {

					if ( kinds [ i ] )
						more_floats++;
					else
						more_integers++;

				}

				if ( listed >= 0 )
					mask = arm64_argument_mask ( more_integers, more_floats );

			}

			if ( shape->variadic && listed < 0 && !apple )
				mask |= written & a64_arguments;

		}

		delete shape;

		if ( parsed )
			return mask;

	}

	if ( count >= 0 )
		return arm64_argument_mask ( count, 0 ) | ( written & ( 0xFFull << 32 ) );

	if ( callee >= 0 && !thunk ) {

		uint64_t entry = ~0ull;
		bool cached = false;

		for ( int32_t i = 0; i < b.callee_at.count ( ) && !cached; i++ ) {

			if ( b.callee_at [ static_cast < size_t > ( i ) ] == direct ) {

				entry = b.callee_mask [ static_cast < size_t > ( i ) ];
				cached = true;

			}

		}

		if ( !cached ) {

			entry = arm64_entry ( *b.db, direct, 0 );
			b.callee_at.push ( direct );
			b.callee_mask.push ( entry );

		}

		if ( entry != ~0ull ) {

			int32_t integers = 0;
			int32_t floats = 0;

			for ( int32_t p = 0; p < 8; p++ ) {

				if ( entry & ( 1ull << p ) )
					integers = p + 1;

				if ( entry & ( 1ull << ( 32 + p ) ) )
					floats = p + 1;

			}

			return arm64_argument_mask ( integers, floats ) | ( entry & ( 1ull << 8 ) );

		}

	}

	return written & a64_arguments;

}

bool decompiler::builder::lift_arm64 ( ) {

	for ( int32_t i = 0; i < 64; i++ )
		family_var [ i ] = -1;

	if ( !analysis::build_graph ( *db, function, graph ) )
		return false;

	if ( exprs.empty ( ) )
		constant ( 0, 8 );

	int32_t count = graph.blocks.count ( );
	base::list < base::list < arm64::instruction > > listings;
	base::list < base::list < a64 > > kinds;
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

		for ( uint64_t at = item.start; at < item.end; at += 4 ) {

			arm64::instruction ins;

			if ( !db->decode_arm ( at, ins ) )
				break;

			listings [ static_cast < size_t > ( i ) ].push ( ins );
			kinds [ static_cast < size_t > ( i ) ].push ( a64_kind ( ins ) );

		}

	}

	int32_t produced = arm64_result ( *db, function, 0 );
	uint64_t returned = produced == 2 ? ( 1ull << 32 ) : ( produced == 0 ? 0 : 1ull );
	int32_t extra_width = 0;
	int32_t result_parts = produced == 1 || produced == 2 ? arm64_result_registers ( *db, function, produced == 2, extra_width ) : 1;

	if ( produced == 0 && !has_prototype ) {

		result_parts = arm64_result_registers ( *db, function, true, extra_width );

		if ( result_parts > 1 ) {

			produced = 2;
			returned = 1ull << 32;

		}

	}

	for ( int32_t i = 1; i < result_parts; i++ )
		returned |= 1ull << ( produced == 2 ? 32 + i : i );

	float_return = produced == 2;

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
		const base::list < arm64::instruction >& list = listings [ static_cast < size_t > ( i ) ];
		base::list < uint64_t >& step_use = ins_uses [ static_cast < size_t > ( i ) ];
		base::list < uint64_t >& step_def = ins_defs [ static_cast < size_t > ( i ) ];
		uint64_t written = 0;
		uint64_t use = 0;
		uint64_t def = 0;

		for ( int32_t k = 0; k < list.count ( ); k++ ) {

			const arm64::instruction& ins = list [ static_cast < size_t > ( k ) ];
			a64 kind = kinds [ static_cast < size_t > ( i ) ] [ static_cast < size_t > ( k ) ];
			uint64_t u = 0;
			uint64_t d = 0;
			bool last = k + 1 == list.count ( );

			a64_effects ( ins, kind, u, d );

			bool table = graph.table >= 0 && item.out_count > 1;
			bool tail = last && !item.out_count && ( ( kind == a64::B && arm64_tail_target ( *db, ins ) ) || ( kind == a64::BR && !table ) );

			if ( kind == a64::BL || kind == a64::BLR || tail ) {

				uint64_t passed = arm64_call_uses ( *this, list, k, kind, written );

				u |= passed;

				if ( !tail )
					d |= a64_clobbered;

				written = 0;

			} else if ( kind == a64::RET )
				u |= returned;
			else
				written |= d & a64_arguments;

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

	entry_live = count ? live_in [ 0 ] & ( a64_arguments | ( 1ull << 8 ) ) : 0;

	int32_t integers = 0;
	int32_t floats = 0;
	int32_t hidden = ( entry_live & ( 1ull << 8 ) ) ? 1 : 0;

	if ( hidden ) {

		int32_t var = register_var ( 8 );

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = 0;
		vars [ static_cast < size_t > ( var ) ].bits |= POINTER;
		params = 1;

	}

	for ( int32_t i = 0; i < 8; i++ ) {

		if ( entry_live & ( 1ull << i ) )
			integers = i + 1;

		if ( entry_live & ( 1ull << ( 32 + i ) ) )
			floats = i + 1;

	}

	for ( int32_t i = 0; i < integers; i++ ) {

		int32_t var = register_var ( i );

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = hidden + i;
		params = base::max ( params, hidden + i + 1 );

	}

	for ( int32_t i = 0; i < floats; i++ ) {

		int32_t var = register_var ( 32 + i );
		bool single = false;
		bool wide = false;

		for ( const base::list < arm64::instruction >& list : listings ) {

			for ( const arm64::instruction& ins : list ) {

				for ( int32_t o = 0; o < ins.count; o++ ) {

					const arm64::operand& item = ins.operands [ o ];

					if ( item.type == arm64::kind::REG && item.reg == i && item.size == arm64::bank::S )
						single = true;
					else if ( ( item.type == arm64::kind::REG && item.reg == i && ( item.size == arm64::bank::D || item.size == arm64::bank::Q ) ) || ( ( item.type == arm64::kind::VECTOR || item.type == arm64::kind::ELEMENT ) && item.reg == i ) )
						wide = true;

				}

			}

		}

		vars [ static_cast < size_t > ( var ) ].kind = var_kind::PARAMETER;
		vars [ static_cast < size_t > ( var ) ].position = hidden + integers + i;
		vars [ static_cast < size_t > ( var ) ].bits |= FLOATING;

		if ( single && !wide )
			vars [ static_cast < size_t > ( var ) ].size = 4;

		params = base::max ( params, hidden + integers + i + 1 );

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
	base::list < int32_t > set_joined;
	base::list < int32_t > set_cond;

	arm64_flag_joins ( *this, listings, kinds, joined, set_joined, set_cond );

	write_at.clear ( );
	write_regs.clear ( );

	for ( int32_t index = 0; index < count; index++ ) {

		const base::list < arm64::instruction >& list = listings [ static_cast < size_t > ( index ) ];
		block_code& entry = code [ static_cast < size_t > ( index ) ];

		entry.writes_first = write_at.count ( );

		for ( int32_t i = 0; i < list.count ( ); i++ ) {

			uint32_t d = arm64_write_bits ( ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

			if ( !d )
				continue;

			write_at.push ( list [ static_cast < size_t > ( i ) ].address );
			write_regs.push ( d );

		}

		entry.writes_count = write_at.count ( ) - entry.writes_first;

	}

	arm64_machine state;

	state.b = this;

	for ( int32_t i = 0; i < count && !state.cookie_check; i++ ) {

		const base::list < arm64::instruction >& list = listings [ static_cast < size_t > ( i ) ];

		for ( int32_t k = 0; k < list.count ( ) && !state.cookie_check; k++ ) {

			if ( kinds [ static_cast < size_t > ( i ) ] [ static_cast < size_t > ( k ) ] != a64::BL )
				continue;

			uint64_t target = list [ static_cast < size_t > ( k ) ].target ( );
			uint64_t cookie = arm64_check_cookie ( *db, target );

			if ( cookie ) {

				state.cookie_global = cookie;
				state.cookie_check = target;

			}

		}

	}

	for ( int32_t index : order ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( index ) ];
		block_code& out_block = code [ static_cast < size_t > ( index ) ];
		const base::list < arm64::instruction >& list = listings [ static_cast < size_t > ( index ) ];
		const base::list < a64 >& kind_list = kinds [ static_cast < size_t > ( index ) ];
		base::list < uint64_t > after;
		uint64_t running = live_out [ static_cast < size_t > ( index ) ];

		after.resize ( list.size ( ) );

		for ( int32_t i = list.count ( ) - 1; i >= 0; i-- ) {

			after [ static_cast < size_t > ( i ) ] = running;
			running = ins_uses [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] | ( running & ~ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

		}

		state.reset ( );
		state.delta = out_block.delta;

		if ( out_block.preds == 1 && out_block.flag_kind ) {

			state.flag_kind = out_block.flag_kind;
			state.flag_a = out_block.flag_a;
			state.flag_b = out_block.flag_b;
			state.flag_c = out_block.flag_c;
			state.flag_size = out_block.flag_size;
			state.flag_nzcv = out_block.flag_nzcv;

		}

		if ( set_joined [ static_cast < size_t > ( index ) ] >= 0 ) {

			state.entry_flag_var = set_joined [ static_cast < size_t > ( index ) ];
			state.entry_flag_code = static_cast < uint8_t > ( a64_x86_codes [ set_cond [ static_cast < size_t > ( index ) ] ] );

		}

		out_block.first = statements.count ( );
		out_block.reachable = true;

		int32_t table_at = -1;
		arm64::operand table_index;
		int32_t table_selector = -1;
		a64 final_kind = list.empty ( ) ? a64::OTHER : kind_list.back ( );

		if ( final_kind == a64::BR && graph.table >= 0 && item.out_count > 1 ) {

			for ( int32_t i = list.count ( ) - 1; i >= 0 && table_at < 0; i-- ) {

				const arm64::instruction& ins = list [ static_cast < size_t > ( i ) ];
				int32_t where = a64_memory_index ( ins );

				if ( kind_list [ static_cast < size_t > ( i ) ] != a64::LOAD || where < 0 || ins.operands [ where ].mode != arm64::addressing::REGISTER )
					continue;

				table_at = i;
				table_index.type = arm64::kind::REG;
				table_index.size = arm64::bank::W;
				table_index.reg = ins.operands [ where ].index;

			}

		}

		for ( int32_t i = 0; i < list.count ( ); i++ ) {

			const arm64::instruction& ins = list [ static_cast < size_t > ( i ) ];

			if ( i == table_at )
				table_selector = state.reg_read ( table_index, 4 );

			state.call_mask = ins_uses [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ];
			state.step ( ins, kind_list [ static_cast < size_t > ( i ) ], after [ static_cast < size_t > ( i ) ], ins_defs [ static_cast < size_t > ( index ) ] [ static_cast < size_t > ( i ) ] );

			if ( state.delta < deepest )
				deepest = state.delta;

		}

		for ( int32_t e = 0; e < item.out_count; e++ ) {

			int32_t to = graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to;

			if ( to != index && set_joined [ static_cast < size_t > ( to ) ] >= 0 )
				state.emit ( stmt::ASSIGN, var_expr ( set_joined [ static_cast < size_t > ( to ) ], 1 ), state.test ( set_cond [ static_cast < size_t > ( to ) ] ), item.last );

		}

		if ( joined [ static_cast < size_t > ( index ) ] < 0 ) {

			base::list < int32_t > pending;
			base::list < uint8_t > done;

			done.fill ( static_cast < size_t > ( count ), 0 );

			for ( int32_t e = 0; e < item.out_count; e++ )
				pending.push ( graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to );

			for ( int32_t q = 0; q < pending.count ( ); q++ ) {

				int32_t to = pending [ static_cast < size_t > ( q ) ];

				if ( to == index || done [ static_cast < size_t > ( to ) ] || joined [ static_cast < size_t > ( to ) ] < 0 )
					continue;

				done [ static_cast < size_t > ( to ) ] = 1;
				state.emit ( stmt::ASSIGN, var_expr ( joined [ static_cast < size_t > ( to ) ], 1 ), state.test ( listings [ static_cast < size_t > ( to ) ].back ( ).condition ), item.last );

				const analysis::block& next = graph.blocks [ static_cast < size_t > ( to ) ];

				for ( int32_t e = 0; e < next.out_count; e++ )
					pending.push ( graph.edges [ static_cast < size_t > ( next.first_out + e ) ].to );

			}

		}

		const arm64::instruction* last = list.empty ( ) ? nullptr : &list.back ( );
		bool conditional = final_kind == a64::BCOND || final_kind == a64::CBZ || final_kind == a64::CBNZ || final_kind == a64::TBZ || final_kind == a64::TBNZ;

		out_block.last = item.last;

		if ( last && conditional && !( final_kind == a64::BCOND && last->control != arm64::flow::BRANCH ) ) {

			int32_t cond = last->condition;
			bool fused = final_kind == a64::BCOND && joined [ static_cast < size_t > ( index ) ] >= 0;

			state.fail_dies = false;

			for ( int32_t e = 0; e < item.out_count && final_kind == a64::BCOND && ( cond == 0 || cond == 1 ); e++ ) {

				const analysis::edge& link = graph.edges [ static_cast < size_t > ( item.first_out + e ) ];
				bool taken = link.kind == analysis::edge_kind::TAKEN;

				if ( taken == ( cond == 1 ) && link.to >= 0 && link.to < count )
					state.fail_dies = arm64_block_dies ( *db, listings [ static_cast < size_t > ( link.to ) ] );

			}
			int32_t cookie = final_kind == a64::BCOND ? ( fused ? var_expr ( joined [ static_cast < size_t > ( index ) ], 1 ) : state.cookie_test ( cond ) ) : -1;

			if ( cookie < 0 && final_kind == a64::BCOND && state.flag_kind == 1 && state.flag_a >= 0 && state.flag_b >= 0 && state.flag_result >= 0 && ( cond == 0 || cond == 1 ) ) {

				for ( int32_t slot = 0; slot < 31; slot++ ) {

					if ( state.regs [ slot ] < 0 || state.regs [ slot ] != state.flag_result || !( live_out [ static_cast < size_t > ( index ) ] & ( 1ull << slot ) ) )
						continue;

					uint8_t size = state.flag_size;

					state.materialize ( slot, last->address );
					state.set_flags ( 3, var_expr ( register_var ( slot ), size ), -1, size );

					break;

				}

			}

			if ( cookie < 0 && final_kind == a64::BCOND && state.flag_kind == 3 && state.flag_a >= 0 && ( cond == 0 || cond == 1 ) ) {

				for ( int32_t slot = 0; slot < 31; slot++ ) {

					if ( state.regs [ slot ] == state.flag_a && exprs [ static_cast < size_t > ( state.flag_a ) ].kind != op::VAR && exprs [ static_cast < size_t > ( state.flag_a ) ].kind != op::CONST ) {

						state.materialize ( slot, last->address );

						break;

					}

				}

			}

			int32_t made = -1;

			if ( final_kind == a64::BCOND ) {

				made = cookie;

				if ( made < 0 )
					made = state.test ( cond );

			} else {

				const arm64::operand& tested = last->operands [ 0 ];
				uint8_t width = a64_width ( tested.size );
				int32_t value = state.reg_read ( tested, width );

				if ( final_kind == a64::CBZ || final_kind == a64::CBNZ )
					made = binary ( final_kind == a64::CBZ ? op::EQ : op::NE, value, constant ( 0, width ), width );
				else {

					int64_t bit = last->count >= 2 ? last->operands [ 1 ].value : 0;

					if ( bit == width * 8 - 1 )
						made = binary ( final_kind == a64::TBNZ ? op::LT : op::GE, value, constant ( 0, width ), width, SIGNED );
					else {

						int32_t masked = binary ( op::AND, value, constant ( 1ll << bit, width ), width );

						made = binary ( final_kind == a64::TBZ ? op::EQ : op::NE, masked, constant ( 0, width ), width );

					}

				}

			}

			out_block.end = term::BRANCH;
			out_block.condition = made;

			for ( int32_t e = 0; e < item.out_count; e++ ) {

				const analysis::edge& link = graph.edges [ static_cast < size_t > ( item.first_out + e ) ];

				if ( link.kind == analysis::edge_kind::TAKEN )
					out_block.taken = link.to;
				else
					out_block.other = link.to;

			}

			if ( out_block.taken < 0 || out_block.other < 0 ) {

				out_block.end = term::FALL;
				out_block.taken = out_block.taken < 0 ? out_block.other : out_block.taken;

			}

		} else if ( last && final_kind == a64::RET ) {

			out_block.end = term::RETURN;

			if ( produced == 2 ) {

				out_block.returned = state.regs [ 32 ] >= 0 ? state.regs [ 32 ] : var_expr ( register_var ( 32 ), 0 );
				returns_float = true;

				if ( result_parts > 1 ) {

					int32_t parts [ 4 ] = { };
					bool lanes = ( extra_width & 0x100 ) != 0;
					int32_t bytes = extra_width & 0xFF;
					int32_t shape = lanes ? ( bytes == 16 ? 5 : 4 ) : ( bytes == 8 ? 6 : ( bytes == 2 ? 2 : 4 ) );

					for ( int32_t i = 0; i < result_parts; i++ ) {

						parts [ i ] = state.regs [ 32 + i ] >= 0 ? state.regs [ 32 + i ] : var_expr ( register_var ( 32 + i ), 0 );

						if ( exprs [ static_cast < size_t > ( parts [ i ] ) ].size != bytes )
							parts [ i ] = cast ( parts [ i ], static_cast < uint8_t > ( bytes ), FLOATING );

					}

					out_block.returned = a64_intrinsic ( *this, a64_memory_id ( lanes ? a64_op_pack : a64_op_hfa, result_parts, 2, shape ), 16, parts, result_parts );

				}

			} else if ( produced != 0 ) {

				out_block.returned = state.regs [ 0 ] >= 0 ? state.regs [ 0 ] : var_expr ( register_var ( 0 ), 0 );

				if ( result_parts == 2 ) {

					int32_t parts [ 2 ] = { state.regs [ 1 ] >= 0 ? state.regs [ 1 ] : var_expr ( register_var ( 1 ), 0 ), out_block.returned };

					out_block.returned = a64_intrinsic ( *this, a64_memory_id ( a64_op_pair, 1, 0, 0 ), 16, parts, 2 );
					exprs [ static_cast < size_t > ( out_block.returned ) ].bits = 0;

				}

			}

		} else if ( last && final_kind == a64::BR && graph.table >= 0 && item.out_count > 1 ) {

			out_block.end = term::SWITCH;
			out_block.selector = table_selector >= 0 ? table_selector : make ( op::INTRINSIC, 4, -1, -1, I_FLAGS );

		} else if ( last && ( final_kind == a64::B || final_kind == a64::BR || final_kind == a64::BCOND ) && item.out_count == 0 ) {

			out_block.end = term::TAIL;
			state.flush ( ~a64_clobbered );
			state.call_mask = ins_uses [ static_cast < size_t > ( index ) ].back ( );
			out_block.returned = state.call ( *last, final_kind == a64::BR ? 0 : last->target ( ) );

			if ( produced == 2 && out_block.returned >= 0 ) {

				exprs [ static_cast < size_t > ( out_block.returned ) ].bits |= FLOATING;
				returns_float = true;

			}

		} else if ( !last || last->control == arm64::flow::STOP || item.out_count == 0 )
			out_block.end = term::STOP;
		else {

			out_block.end = term::FALL;
			out_block.taken = graph.edges [ static_cast < size_t > ( item.first_out ) ].to;

		}

		uint64_t keep = live_out [ static_cast < size_t > ( index ) ];
		int32_t flag_a = state.flag_a;
		int32_t flag_b = state.flag_b;
		int32_t flag_a_slot = -1;
		int32_t flag_b_slot = -1;
		bool flags_read = false;

		state.guard_a = out_block.condition;
		state.guard_b = out_block.selector;

		for ( int32_t e = 0; e < item.out_count && carried_flags; e++ ) {

			int32_t to = graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to;

			if ( to >= 0 && to < count && !kinds [ static_cast < size_t > ( to ) ].empty ( ) && kinds [ static_cast < size_t > ( to ) ] [ 0 ] == a64::BCOND && code [ static_cast < size_t > ( to ) ].preds == 1 )
				flags_read = true;

		}

		for ( int32_t slot = 0; slot < 31 && flags_read; slot++ ) {

			int32_t held = state.regs [ slot ];

			if ( held < 0 || ( held != flag_a && held != flag_b ) )
				continue;

			op shape = exprs [ static_cast < size_t > ( held ) ].kind;

			if ( shape != op::VAR && shape != op::CONST )
				keep |= 1ull << slot;

		}

		for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

			if ( slot == 31 )
				continue;

			if ( state.regs [ slot ] >= 0 && state.regs [ slot ] == flag_a && ( keep & ( 1ull << slot ) ) )
				flag_a_slot = slot;

			if ( state.regs [ slot ] >= 0 && state.regs [ slot ] == flag_b && ( keep & ( 1ull << slot ) ) )
				flag_b_slot = slot;

		}

		int32_t flush_order [ machine_slots ];

		for ( int32_t slot = 0; slot < machine_slots; slot++ )
			flush_order [ slot ] = slot;

		if ( flush_by_definition ) {

			for ( int32_t i = 1; i < machine_slots; i++ ) {

				int32_t moving = flush_order [ i ];
				int32_t j = i - 1;

				while ( j >= 0 && state.reg_at [ flush_order [ j ] ] > state.reg_at [ moving ] ) {

					flush_order [ j + 1 ] = flush_order [ j ];
					j--;

				}

				flush_order [ j + 1 ] = moving;

			}

		}

		for ( int32_t k = 0; k < machine_slots; k++ ) {

			int32_t slot = flush_order [ k ];

			if ( slot == 31 )
				continue;

			if ( state.regs [ slot ] >= 0 && ( keep & ( 1ull << slot ) ) && out_block.end != term::RETURN && out_block.end != term::TAIL )
				state.materialize ( slot, item.last );

		}

		out_block.condition = state.guard_a;
		out_block.selector = state.guard_b;
		state.guard_a = -1;
		state.guard_b = -1;
		out_block.count = statements.count ( ) - out_block.first;

		if ( flag_a_slot >= 0 && flag_a >= 0 )
			flag_a = var_expr ( register_var ( flag_a_slot ), exprs [ static_cast < size_t > ( flag_a ) ].size );

		if ( flag_b_slot >= 0 && flag_b >= 0 )
			flag_b = var_expr ( register_var ( flag_b_slot ), exprs [ static_cast < size_t > ( flag_b ) ].size );

		for ( int32_t e = 0; e < item.out_count; e++ ) {

			block_code& next = code [ static_cast < size_t > ( graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to ) ];

			if ( !next.delta_known ) {

				next.delta = state.delta;
				next.delta_known = true;

			}

			next.flag_kind = state.flag_kind;
			next.flag_a = flag_a;
			next.flag_b = flag_b;
			next.flag_c = state.flag_c;
			next.flag_size = state.flag_size;
			next.flag_nzcv = state.flag_nzcv;

		}

	}

	if ( hidden + integers + floats != 8 ) {

		params = 0;

		for ( variable& item : vars ) {

			if ( item.kind != var_kind::PARAMETER )
				continue;

			if ( item.family < 0 && item.offset >= 0 )
				item.position = hidden + integers + floats + static_cast < int32_t > ( item.offset / 8 );

			params = base::max ( params, item.position + 1 );

		}

	}

	struct_slots ( );
	inner_addresses ( );

	for ( variable& item : vars ) {

		if ( ( item.kind == var_kind::STACK || item.kind == var_kind::PARAMETER ) && item.size == 0 )
			item.size = 8;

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

	if ( returns_value && filled_returns ) {

		int32_t family = returns_float ? 32 : 0;

		for ( block_code& item : code ) {

			if ( item.end == term::RETURN && item.reachable && item.returned < 0 && family_var [ family ] >= 0 )
				item.returned = var_expr ( family_var [ family ], 0 );

		}

	}

	if ( returns_value && !returns_float && result_numbers ) {

		base::list < uint8_t > visited;
		base::list < int32_t > pending;

		visited.fill ( static_cast < size_t > ( count ), 0 );

		for ( int32_t i = 0; i < count; i++ ) {

			const base::list < a64 >& kind_list = kinds [ static_cast < size_t > ( i ) ];

			if ( code [ static_cast < size_t > ( i ) ].reachable && !kind_list.empty ( ) && kind_list.back ( ) == a64::RET ) {

				visited [ static_cast < size_t > ( i ) ] = 1;
				pending.push ( i );
				return_points++;

			}

		}

		for ( int32_t q = 0; q < pending.count ( ); q++ ) {

			int32_t at = pending [ static_cast < size_t > ( q ) ];
			const base::list < arm64::instruction >& list = listings [ static_cast < size_t > ( at ) ];
			bool found = false;

			for ( int32_t k = list.count ( ) - 1; k >= 0 && !found; k-- ) {

				a64 kind = kinds [ static_cast < size_t > ( at ) ] [ static_cast < size_t > ( k ) ];

				if ( kind == a64::RET )
					continue;

				if ( kind == a64::BL || kind == a64::BLR || ( ins_defs [ static_cast < size_t > ( at ) ] [ static_cast < size_t > ( k ) ] & 1ull ) ) {

					found = true;

					if ( !result_at || list [ static_cast < size_t > ( k ) ].address < result_at )
						result_at = list [ static_cast < size_t > ( k ) ].address;

				}

			}

			if ( found )
				continue;

			for ( const analysis::edge& link : graph.edges ) {

				if ( link.to != at || link.from < 0 || link.from >= count || visited [ static_cast < size_t > ( link.from ) ] )
					continue;

				visited [ static_cast < size_t > ( link.from ) ] = 1;
				pending.push ( link.from );

			}

		}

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
	arm64_fold_quotients ( *this );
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

	if ( byte_params ) {

		narrow_byte_params ( 1 );
		narrow_byte_params ( 2 );

	}

	if ( condition_loads )
		reuse_condition_loads ( );

	if ( store_loads )
		reuse_store_loads ( );

	if ( retested_loads )
		retest_loads ( );

	if ( global_pre_increments )
		inline_pre_increments ( );

	if ( shared_result_exit )
		shared_exit ( );

	if ( constants_right )
		order_compares ( );

	if ( tested_vars )
		reuse_tested ( );

	if ( returns_value && !returns_float && !has_prototype && !result_width ) {

		bool boolean = true;
		bool compared = false;

		for ( const block_code& item : code ) {

			if ( !item.reachable || ( item.end != term::RETURN && item.end != term::TAIL ) || item.returned < 0 )
				continue;

			if ( item.end == term::TAIL ) {

				boolean = false;

				continue;

			}

			int32_t e = item.returned;

			while ( e >= 0 && exprs [ static_cast < size_t > ( e ) ].kind == op::CAST && !( exprs [ static_cast < size_t > ( e ) ].bits & FLOATING ) )
				e = exprs [ static_cast < size_t > ( e ) ].a;

			const expr& node = exprs [ static_cast < size_t > ( e ) ];

			if ( node.kind == op::CONST && ( node.value == 0 || node.value == 1 ) )
				continue;

			if ( ( node.kind >= op::EQ && node.kind <= op::LOR ) || node.kind == op::LNOT || ( node.kind == op::VAR && vars [ static_cast < size_t > ( node.value ) ].flags ) ) {

				compared = true;

				continue;

			}

			boolean = false;

		}

		if ( boolean && compared )
			result_width = 2;

	}

	if ( returns_value && result_parts > 1 && !has_prototype ) {

		wchar_t text [ 48 ];

		result_width = 0;

		if ( !returns_float )
			result_text.set ( L"__int128" );
		else if ( !( extra_width & 0x100 ) ) {

			a64_hfa_name ( extra_width & 0xFF, result_parts, text, 48 );
			result_text.set ( text );

		}

	}

	arm64_vector_types ( *this );

	return true;

}
