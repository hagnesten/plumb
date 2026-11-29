#include "decompiler/lift/x86_16/lifter/real16_lifter.h"
#include "decompiler/lift/x86_16/services/real16_services.h"
#include "analysis/graph/graph.h"
#include "analysis/real/state/state.h"
#include "analysis/real/lookup/lookup.h"

int32_t decompiler::real16_callee_pops ( const analysis::database& db, uint64_t target ) {

	if ( !target || db.function_starting ( target ) < 0 )
		return 0;

	analysis::function_graph graph;

	if ( !analysis::build_graph ( db, target, graph ) )
		return 0;

	for ( const analysis::block& item : graph.blocks ) {

		x86::instruction ins;

		if ( !db.decode ( item.last, ins ) )
			continue;

		if ( ( ins.name == mnemonic::ret || ins.name == mnemonic::retf ) && ins.count && ins.operands [ 0 ].type == x86::kind::IMM )
			return static_cast < int32_t > ( ins.operands [ 0 ].value & 0xFFFF );

	}

	return 0;

}

bool decompiler::real16_touches_result ( const x86::instruction& ins, bool& reads, bool& writes ) {

	reads = false;
	writes = false;

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const x86::operand& item = ins.operands [ i ];

		if ( item.type == x86::kind::MEM && ( item.base == x86::AX || item.index == x86::AX ) )
			reads = true;

		if ( item.type != x86::kind::REG || real16_slot ( item.reg ) != 0 )
			continue;

		bool idiom = ins.count == 2 && ins.operands [ 1 ].type == x86::kind::REG && ins.operands [ 1 ].reg == item.reg && ( ins.name == mnemonic::xor_ || ins.name == mnemonic::sub );

		if ( ( item.access & x86::READ ) && !idiom )
			reads = true;

		if ( item.access & x86::WRITE )
			writes = true;

	}

	switch ( ins.name ) {

		case mnemonic::cbw:
		case mnemonic::cwd:
		case mnemonic::stosb:
		case mnemonic::stosw:
		case mnemonic::scasb:
		case mnemonic::scasw:
		case mnemonic::xlatb:
		case mnemonic::div:
		case mnemonic::idiv:
			reads = true;
			break;

		case mnemonic::mul:
		case mnemonic::imul:

			if ( ins.count == 1 )
				reads = true;

			break;

		default:
			break;

	}

	return reads || writes;

}

bool decompiler::real16_result_used ( const base::list < x86::instruction >& list, int32_t at ) {

	for ( int32_t k = at + 1; k < list.count ( ); k++ ) {

		const x86::instruction& ins = list [ static_cast < size_t > ( k ) ];
		bool reads = false;
		bool writes = false;

		if ( ins.control == x86::flow::RETURN )
			return true;

		if ( ins.control == x86::flow::CALL || ins.name == mnemonic::int_ )
			return false;

		if ( real16_touches_result ( ins, reads, writes ) ) {

			if ( reads )
				return true;

			if ( writes )
				return false;

		}

	}

	return false;

}

int32_t decompiler::real16_cleanup ( const base::list < x86::instruction >& list, int32_t at, int32_t& pops ) {

	pops = 0;

	if ( at + 1 >= list.count ( ) )
		return 0;

	const x86::instruction& next = list [ static_cast < size_t > ( at + 1 ) ];

	if ( next.name == mnemonic::add && next.count == 2 && next.operands [ 0 ].type == x86::kind::REG && ( next.operands [ 0 ].reg == x86::SP || next.operands [ 0 ].reg == x86::ESP ) && next.operands [ 1 ].type == x86::kind::IMM )
		return static_cast < int32_t > ( ( next.operands [ 1 ].value & 0xFFFF ) / 2 );

	int32_t count = 0;

	for ( int32_t k = at + 1; k < list.count ( ); k++ ) {

		const x86::instruction& ins = list [ static_cast < size_t > ( k ) ];

		if ( ins.name != mnemonic::pop || !ins.count || ins.operands [ 0 ].type != x86::kind::REG || ( ins.operands [ 0 ].reg != x86::CX && ins.operands [ 0 ].reg != x86::BX && ins.operands [ 0 ].reg != x86::DX ) )
			break;

		count++;

	}

	pops = count;

	return count;

}

bool decompiler::real16_defines_result ( const x86::instruction& ins ) {

	if ( ins.control == x86::flow::CALL )
		return true;

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const x86::operand& item = ins.operands [ i ];

		if ( item.type == x86::kind::REG && ( item.access & x86::WRITE ) && real16_slot ( item.reg ) == 0 && item.reg != x86::AH )
			return true;

	}

	switch ( ins.name ) {

		case mnemonic::cbw:
		case mnemonic::lodsb:
		case mnemonic::lodsw:
		case mnemonic::div:
		case mnemonic::idiv:
		case mnemonic::xlatb:
			return true;

		case mnemonic::mul:
		case mnemonic::imul:
			return ins.count == 1;

		default:
			return false;

	}

}

int32_t decompiler::real16_selector ( real16_machine& state, const x86::instruction& jump ) {

	const x86::operand& item = jump.operands [ 0 ];
	uint8_t reg = item.index != x86::NONE ? item.index : item.base;

	if ( item.type == x86::kind::REG )
		reg = item.reg;

	if ( reg == x86::NONE )
		return state.intrinsic ( R16_FLAGS, 2, state.b->constant ( 0, 1 ) );

	int32_t value = state.read_reg ( reg );
	int32_t shift = item.size >= 4 || jump.name == mnemonic::jmpf ? 2 : 1;

	if ( item.type == x86::kind::MEM && item.scale > 1 )
		return value;

	return state.b->binary ( op::SHR, value, state.b->constant ( shift, 2 ), 2, UNSIGNED );

}

void decompiler::real16_spill_pushes ( real16_machine& state ) {

	builder& b = *state.b;

	for ( real16_push& item : state.pushes ) {

		if ( item.value < 0 )
			continue;

		if ( item.family >= 0 ) {

			item.value = -1;

			continue;

		}

		int32_t var = state.stack_var ( item.offset, 2 );

		b.vars [ static_cast < size_t > ( var ) ].assigned = true;
		state.emit ( stmt::ASSIGN, b.make ( op::VAR, b.vars [ static_cast < size_t > ( var ) ].size, -1, -1, var ), item.value );
		item.value = -1;
		item.family = -1;

	}

}

void decompiler::real16_parameters ( builder& b ) {

	int64_t first = b.far_function ? 4 : 2;
	int32_t slots = b.pops / 2;

	for ( variable& item : b.vars ) {

		if ( item.kind != var_kind::STACK || item.family >= 0 || item.offset < first )
			continue;

		int32_t position = static_cast < int32_t > ( ( item.offset - first ) / 2 );

		if ( b.pascal && slots > 0 ) {

			position = slots - 1 - position - ( item.size == 4 ? 1 : 0 );

			if ( position < 0 )
				position = 0;

		}

		item.kind = var_kind::PARAMETER;
		item.position = position;
		b.params = base::max ( b.params, position + 1 );

	}

	for ( int32_t position = 0; position < b.params; position++ ) {

		bool found = false;

		for ( const variable& item : b.vars ) {

			if ( item.kind == var_kind::PARAMETER && item.position == position )
				found = true;

		}

		if ( found )
			continue;

		variable& made = b.vars.emplace ( );

		made.kind = var_kind::PARAMETER;
		made.offset = first + ( b.pascal && slots > 0 ? ( slots - 1 - position ) : position ) * 2;
		made.size = 2;
		made.position = position;

	}

}

void decompiler::real16_plan_split ( const base::list < base::list < x86::instruction > >& listings, real16_machine& state ) {

	bool wide [ 4 ] = { };

	for ( const base::list < x86::instruction >& list : listings ) {

		for ( const x86::instruction& ins : list ) {

			for ( int32_t o = 0; o < ins.count; o++ ) {

				const x86::operand& part = ins.operands [ o ];

				if ( part.type == x86::kind::REG ) {

					int32_t slot = real16_slot ( part.reg );

					if ( slot >= 0 && slot < 4 && x86::register_size ( part.reg ) >= 2 )
						wide [ slot ] = true;

				} else if ( part.type == x86::kind::MEM && ( part.base == x86::BX || part.index == x86::BX || part.base == x86::EBX || part.index == x86::EBX ) )
					wide [ 3 ] = true;

			}

			uint8_t size = ins.count ? ins.operands [ 0 ].size : 0;

			if ( ins.prefixes & ( x86::REP | x86::REPNE ) )
				wide [ 1 ] = true;

			switch ( ins.name ) {

				case mnemonic::loop:
				case mnemonic::loope:
				case mnemonic::loopne:
				case mnemonic::jcxz:
					wide [ 1 ] = true;
					break;

				case mnemonic::xlatb:
					wide [ 3 ] = true;
					break;

				case mnemonic::mul:
				case mnemonic::imul:
				case mnemonic::div:
				case mnemonic::idiv:
					wide [ 0 ] = true;

					if ( size >= 2 )
						wide [ 2 ] = true;

					break;

				case mnemonic::cwd:
					wide [ 0 ] = true;
					wide [ 2 ] = true;
					break;

				case mnemonic::cbw:
				case mnemonic::lodsw:
				case mnemonic::stosw:
				case mnemonic::scasw:
					wide [ 0 ] = true;
					break;

				case mnemonic::pusha:
				case mnemonic::popa:
				case mnemonic::pushad:
				case mnemonic::popad:

					for ( int32_t s = 0; s < 4; s++ )
						wide [ s ] = true;

					break;

				default:
					break;

			}

		}

	}

	for ( int32_t s = 0; s < 4; s++ ) {

		state.split [ s ] = !wide [ s ];

		if ( state.split [ s ] ) {

			state.widths [ s ] = 1;
			state.widths [ real16_high_slot + s ] = 1;

		}

	}

}

bool decompiler::builder::lift_real16 ( ) {

	for ( int32_t i = 0; i < 64; i++ )
		family_var [ i ] = -1;

	if ( !analysis::build_graph ( *db, function, graph ) )
		return false;

	if ( exprs.empty ( ) )
		constant ( 0, 2 );

	int32_t count = graph.blocks.count ( );

	if ( !count )
		return false;

	base::list < base::list < x86::instruction > > listings;
	base::list < real16_entry > entries;
	real16_machine state;

	listings.resize ( static_cast < size_t > ( count ) );
	entries.resize ( static_cast < size_t > ( count ) );
	code.resize ( static_cast < size_t > ( count ) );
	state.b = this;

	for ( int32_t slot = 0; slot < real16_slots; slot++ )
		state.widths [ slot ] = 2;

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];

		for ( uint64_t at = item.start; at < item.end; ) {

			x86::instruction ins;

			if ( !db->decode ( at, ins ) || !ins.length )
				break;

			listings [ static_cast < size_t > ( i ) ].push ( ins );

			for ( int32_t o = 0; o < ins.count; o++ ) {

				const x86::operand& part = ins.operands [ o ];
				int32_t slot = part.type == x86::kind::REG ? real16_slot ( part.reg ) : -1;

				if ( slot >= 0 && slot < 8 && part.reg >= x86::EAX && part.reg <= x86::EDI )
					state.widths [ slot ] = 4;

			}

			if ( ( ins.name == mnemonic::ret || ins.name == mnemonic::retf ) ) {

				if ( ins.name == mnemonic::retf )
					far_function = true;

				if ( ins.count && ins.operands [ 0 ].type == x86::kind::IMM )
					pops = static_cast < int32_t > ( ins.operands [ 0 ].value & 0xFFFF );

			}

			at += ins.length;

		}

	}

	pascal = pops > 0;
	state.ret_size = far_function ? 4 : 2;
	real16_plan_split ( listings, state );

	base::list < int32_t > order;
	base::list < uint8_t > seen;

	seen.fill ( static_cast < size_t > ( count ), 0 );
	order.push ( 0 );
	seen [ 0 ] = 1;
	entries [ 0 ].known = true;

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

	base::list < uint8_t > defines;

	defines.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t index : order ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( index ) ];
		const base::list < x86::instruction >& list = listings [ static_cast < size_t > ( index ) ];
		block_code& out_block = code [ static_cast < size_t > ( index ) ];
		real16_entry& entry = entries [ static_cast < size_t > ( index ) ];

		state.load ( entry );

		if ( out_block.preds > 1 || index == 0 ) {

			state.flag_kind = R16F_NONE;
			state.flag_a = -1;
			state.flag_b = -1;

		}

		out_block.first = statements.count ( );
		out_block.reachable = true;
		out_block.delta = state.delta;
		out_block.delta_known = true;
		out_block.last = item.last;

		const x86::instruction* last = list.empty ( ) ? nullptr : &list.back ( );

		for ( int32_t k = 0; k < list.count ( ); k++ ) {

			const x86::instruction& ins = list [ static_cast < size_t > ( k ) ];
			bool used = false;
			int32_t arguments = 0;
			bool callee_pascal = false;

			if ( real16_defines_result ( ins ) )
				defines [ static_cast < size_t > ( index ) ] = 1;

			if ( k + 1 == list.count ( ) && ( ins.control == x86::flow::BRANCH || ins.control == x86::flow::RETURN || ( ins.control == x86::flow::JUMP && ins.name != mnemonic::int_ ) ) )
				break;

			if ( ins.control == x86::flow::CALL ) {

				uint64_t target = ins.direct ( ) ? ins.target ( ) : 0;

				if ( ins.count && ins.operands [ 0 ].type == x86::kind::PTR )
					analysis::real_far ( ins.operands [ 0 ], target );

				int32_t pops_after = 0;
				int32_t callee = real16_callee_pops ( *db, target );

				used = real16_result_used ( list, k );

				if ( callee > 0 ) {

					arguments = callee / 2;
					callee_pascal = true;

				} else
					arguments = real16_cleanup ( list, k, pops_after );

				state.step ( ins, used, arguments, callee_pascal );
				state.skip_pops = pops_after;

				continue;

			}

			if ( ins.name == mnemonic::int_ )
				used = real16_result_used ( list, k );

			state.step ( ins, used, arguments, callee_pascal );

			if ( deepest > state.delta )
				deepest = state.delta;

		}

		state.now = last ? last->address : item.last;

		bool branch = last && last->control == x86::flow::BRANCH;
		bool table = graph.table >= 0 && item.out_count > 1 && last && last->control == x86::flow::JUMP;

		if ( branch ) {

			int32_t made = -1;

			if ( last->name == mnemonic::loop || last->name == mnemonic::loope || last->name == mnemonic::loopne ) {

				int32_t counter = binary ( op::SUB, state.read_reg ( x86::CX ), constant ( 1, 2 ), 2 );
				int32_t zero_test = last->name == mnemonic::loop ? -1 : state.condition ( last->name == mnemonic::loope ? 4 : 5 );

				state.write_reg ( x86::CX, counter );
				state.flush ( );
				made = make ( op::NE, 1, state.read_reg ( x86::CX ), constant ( 0, 2 ) );

				if ( zero_test >= 0 )
					made = make ( op::LAND, 1, made, zero_test );

			} else if ( last->name == mnemonic::jcxz || last->name == mnemonic::jecxz ) {

				state.flush ( );
				made = make ( op::EQ, 1, state.read_reg ( last->name == mnemonic::jecxz ? x86::ECX : x86::CX ), constant ( 0, last->name == mnemonic::jecxz ? 4 : 2 ) );

			} else {

				state.flush ( );
				made = state.condition ( last->condition );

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
				out_block.condition = -1;

			}

		} else if ( last && last->control == x86::flow::RETURN ) {

			out_block.end = term::RETURN;
			out_block.returned = state.read_reg ( x86::AX );

		} else if ( table ) {

			state.flush ( );
			out_block.end = term::SWITCH;
			out_block.selector = real16_selector ( state, *last );

		} else if ( last && last->control == x86::flow::JUMP && item.out_count == 0 ) {

			uint64_t target = last->direct ( ) ? last->target ( ) : 0;
			int32_t callee = -1;

			if ( last->count && last->operands [ 0 ].type == x86::kind::PTR )
				analysis::real_far ( last->operands [ 0 ], target );

			if ( !target )
				callee = state.read ( *last, 0 );

			out_block.end = term::TAIL;
			out_block.returned = state.call ( *last, target, callee, 0, false );
			defines [ static_cast < size_t > ( index ) ] = 1;

		} else if ( !last || last->control == x86::flow::STOP || item.out_count == 0 ) {

			state.flush ( );
			out_block.end = term::STOP;

		} else {

			state.flush ( );
			out_block.end = term::FALL;
			out_block.taken = graph.edges [ static_cast < size_t > ( item.first_out ) ].to;

		}

		if ( out_block.end != term::RETURN && out_block.end != term::TAIL )
			real16_spill_pushes ( state );

		out_block.count = statements.count ( ) - out_block.first;

		for ( int32_t e = 0; e < item.out_count; e++ ) {

			real16_entry& next = entries [ static_cast < size_t > ( graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to ) ];

			if ( next.known )
				continue;

			state.save ( next );

			if ( code [ static_cast < size_t > ( graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to ) ].preds > 1 ) {

				next.flag_kind = R16F_NONE;
				next.flag_a = -1;
				next.flag_b = -1;

			}

		}

	}

	real16_parameters ( *this );

	base::list < uint8_t > reaching;

	reaching.fill ( static_cast < size_t > ( count ), 0 );

	for ( bool moved = true; moved; ) {

		moved = false;

		for ( const analysis::edge& link : graph.edges ) {

			if ( link.from < 0 || link.from >= count || link.to < 0 || link.to >= count || reaching [ static_cast < size_t > ( link.to ) ] )
				continue;

			if ( reaching [ static_cast < size_t > ( link.from ) ] || defines [ static_cast < size_t > ( link.from ) ] ) {

				reaching [ static_cast < size_t > ( link.to ) ] = 1;
				moved = true;

			}

		}

	}

	bool all = true;
	bool any = false;

	for ( int32_t i = 0; i < count; i++ ) {

		const block_code& item = code [ static_cast < size_t > ( i ) ];

		if ( !item.reachable || item.end != term::RETURN )
			continue;

		any = true;

		if ( !defines [ static_cast < size_t > ( i ) ] && !reaching [ static_cast < size_t > ( i ) ] )
			all = false;

	}

	returns_value = any && all;

	for ( block_code& item : code ) {

		if ( item.end != term::RETURN )
			continue;

		if ( !returns_value ) {

			item.returned = -1;

			if ( item.reachable )
				bare_return = true;

		}

	}

	if ( returns_value ) {

		return_size = 2;
		result_text.set ( L"__int16" );

	}

	prune ( );
	merge_conditions ( );

	return true;

}
