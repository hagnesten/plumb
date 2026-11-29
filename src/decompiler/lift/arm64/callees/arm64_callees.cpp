#include "decompiler/lift/arm64/callees/arm64_callees.h"
#include "decompiler/lift/arm64/effects/arm64_effects.h"
#include "analysis/graph/graph.h"
#include "base/list/list.h"

uint64_t decompiler::arm64_argument_mask ( int32_t integers, int32_t floats ) {

	uint64_t mask = 0;

	for ( int32_t i = 0; i < integers && i < 8; i++ )
		mask |= 1ull << i;

	for ( int32_t i = 0; i < floats && i < 8; i++ )
		mask |= 1ull << ( 32 + i );

	return mask;

}

uint64_t decompiler::arm64_tail_target ( const analysis::database& db, const arm64::instruction& ins ) {

	if ( ins.control != arm64::flow::JUMP || !ins.direct ( ) )
		return 0;

	uint64_t target = ins.target ( );
	int32_t here = db.function_at ( ins.address );

	return db.function_at ( target ) != here ? target : 0;

}

uint64_t decompiler::arm64_stub_slot ( const analysis::database& db, uint64_t address ) {

	if ( !db.file || !address )
		return 0;

	arm64::instruction first;
	arm64::instruction second;

	if ( !db.decode_arm ( address, first ) || !db.decode_arm ( address + 4, second ) )
		return 0;

	if ( a64_kind ( first ) != a64::ADRP || a64_kind ( second ) != a64::LOAD || first.count < 2 || second.count < 2 )
		return 0;

	const arm64::operand& m = second.operands [ 1 ];

	if ( m.type != arm64::kind::MEM || m.mode != arm64::addressing::OFFSET || m.reg != first.operands [ 0 ].reg )
		return 0;

	uint64_t slot = static_cast < uint64_t > ( first.operands [ 1 ].value ) + static_cast < uint64_t > ( m.value );
	uint8_t target = second.operands [ 0 ].reg;

	for ( int32_t step = 2; step < 4; step++ ) {

		arm64::instruction next;

		if ( !db.decode_arm ( address + 4 * static_cast < uint64_t > ( step ), next ) )
			return 0;

		a64 kind = a64_kind ( next );

		if ( kind == a64::BR && next.count && next.operands [ 0 ].reg == target ) {

			for ( const loader::import& item : db.file->imports ) {

				if ( item.slot == slot )
					return slot;

			}

			return 0;

		}

		if ( kind != a64::ADD && kind != a64::NOP )
			return 0;

	}

	return 0;

}

int32_t decompiler::arm64_result ( const analysis::database& db, uint64_t function, int32_t depth ) {

	int32_t callee = db.function_starting ( function );

	if ( callee < 0 || depth > 3 )
		return -1;

	if ( db.functions [ static_cast < size_t > ( callee ) ].flags & analysis::THUNK )
		return -1;

	analysis::function_graph graph;

	if ( !analysis::build_graph ( db, function, graph ) )
		return -1;

	int32_t count = graph.blocks.count ( );
	base::list < uint8_t > seen;
	base::list < int32_t > work;
	int32_t found = 0;

	seen.fill ( static_cast < size_t > ( count ), 0 );

	bool passes = false;

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
		arm64::instruction last;

		if ( item.returns && db.decode_arm ( item.last, last ) && a64_kind ( last ) == a64::RET ) {

			seen [ static_cast < size_t > ( i ) ] = 1;
			work.push ( i );

		}

		if ( !item.out_count && item.last && graph.table < 0 && db.decode_arm ( item.last, last ) && a64_kind ( last ) == a64::BR && !found )
			found = 1;

		if ( !item.out_count && item.last && db.decode_arm ( item.last, last ) && a64_kind ( last ) == a64::B ) {

			uint64_t target = arm64_tail_target ( db, last );

			if ( target ) {

				int32_t inner = arm64_result ( db, target, depth + 1 );

				if ( inner != 0 )
					found = found ? found : ( inner < 0 ? 1 : inner );

			}

		}

	}

	for ( int32_t q = 0; q < work.count ( ); q++ ) {

		int32_t at = work [ static_cast < size_t > ( q ) ];
		const analysis::block& item = graph.blocks [ static_cast < size_t > ( at ) ];
		uint64_t address = item.last;
		uint64_t later = 0;
		uint64_t stored_later = 0;
		uint64_t read_later = 0;
		bool decided = false;
		bool weak_float = false;

		while ( address >= item.start && address < item.end ) {

			arm64::instruction ins;

			if ( !db.decode_arm ( address, ins ) )
				break;

			a64 kind = a64_kind ( ins );

			if ( kind == a64::BL || kind == a64::BLR ) {

				int32_t inner = kind == a64::BL ? arm64_result ( db, ins.target ( ), depth + 1 ) : 1;
				int32_t chosen = weak_float && ( inner == 0 || ( later & 1ull ) ) ? 2 : ( inner < 0 || inner == 3 ? 1 : inner );

				if ( chosen != 0 && !found )
					found = chosen;

				decided = true;

				break;

			}

			if ( kind != a64::RET ) {

				uint64_t use = 0;
				uint64_t def = 0;

				a64_effects ( ins, kind, use, def );

				if ( def & 1ull ) {

					if ( !found )
						found = weak_float && ( later & 1ull ) ? 2 : 1;

					decided = true;

					break;

				}

				bool copied = kind == a64::LOAD && ( stored_later & ( 1ull << 32 ) ) && !( read_later & ( 1ull << 32 ) );

				if ( ( def & ( 1ull << 32 ) ) && !weak_float && !copied ) {

					const arm64::operand& target = ins.operands [ 0 ];
					bool scalar = target.type == arm64::kind::REG && target.reg == 0 && ( target.size == arm64::bank::S || target.size == arm64::bank::D );

					if ( scalar && !( later & ( 1ull << 32 ) ) ) {

						if ( !found )
							found = 2;

						decided = true;

						break;

					}

					bool vector = ( target.type == arm64::kind::VECTOR || target.type == arm64::kind::LIST || ( target.type == arm64::kind::REG && target.size == arm64::bank::Q ) ) && target.reg == 0;

					if ( vector && !( later & ( 1ull << 32 ) ) ) {

						if ( !found )
							found = 2;

						decided = true;

						break;

					}

					if ( !scalar ) {

						decided = true;

						break;

					}

					weak_float = true;

				}

				if ( copied ) {

					stored_later &= ~( 1ull << 32 );
					read_later &= ~( 1ull << 32 );

				}

				if ( kind == a64::STORE )
					stored_later |= use;
				else
					read_later |= use;

				later |= use;

			}

			if ( address == item.start )
				break;

			address -= 4;

		}

		if ( weak_float && !decided && !found )
			found = 2;

		if ( decided || weak_float )
			continue;

		if ( item.start == function )
			passes = true;

		for ( const analysis::edge& link : graph.edges ) {

			if ( link.to != at || link.from < 0 || link.from >= count || seen [ static_cast < size_t > ( link.from ) ] )
				continue;

			seen [ static_cast < size_t > ( link.from ) ] = 1;
			work.push ( link.from );

		}

	}

	if ( found || !passes )
		return found;

	for ( const analysis::block& item : graph.blocks ) {

		for ( uint64_t at = item.start; at < item.end; at += 4 ) {

			arm64::instruction ins;

			if ( !db.decode_arm ( at, ins ) )
				break;

			a64 kind = a64_kind ( ins );

			if ( kind == a64::RET )
				continue;

			int32_t where = a64_memory_index ( ins );

			if ( where >= 0 && ins.operands [ where ].reg == 0 && ( kind == a64::LOAD || kind == a64::STORE ) )
				return 3;

			bool writes = kind != a64::STORE && kind != a64::CMP && kind != a64::CMN && kind != a64::TST && kind != a64::CCMP && kind != a64::CCMN && kind != a64::CBZ && kind != a64::CBNZ && kind != a64::TBZ && kind != a64::TBNZ;

			for ( int32_t i = writes ? 1 : 0; i < ins.count; i++ ) {

				const arm64::operand& part = ins.operands [ i ];

				if ( part.type == arm64::kind::REG && part.reg == 0 && part.size == arm64::bank::X && !part.stack )
					return 3;

			}

		}

	}

	return 0;

}

uint64_t decompiler::arm64_entry ( const analysis::database& db, uint64_t function, int32_t depth ) {

	int32_t callee = db.function_starting ( function );

	if ( callee < 0 || depth > 1 || ( db.functions [ static_cast < size_t > ( callee ) ].flags & analysis::THUNK ) )
		return ~0ull;

	analysis::function_graph graph;

	if ( !analysis::build_graph ( db, function, graph ) )
		return ~0ull;

	int32_t result = arm64_result ( db, function, depth + 2 );
	uint64_t returned = result == 2 ? ( 1ull << 32 ) : ( result == 1 || result == 3 ? 1ull : 0 );
	int32_t count = graph.blocks.count ( );
	base::list < uint64_t > step_use;
	base::list < uint64_t > step_def;
	base::list < int32_t > step_end;
	base::list < uint64_t > live;

	step_end.fill ( static_cast < size_t > ( count ), 0 );
	live.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
		uint64_t written = 0;

		for ( uint64_t at = item.start; at < item.end; at += 4 ) {

			arm64::instruction ins;

			if ( !db.decode_arm ( at, ins ) )
				break;

			a64 kind = a64_kind ( ins );
			uint64_t use = 0;
			uint64_t def = 0;

			a64_effects ( ins, kind, use, def );

			bool tail = ( kind == a64::B && !item.out_count && at == item.last ) || ( kind == a64::BR && !item.out_count && graph.table < 0 );

			if ( kind == a64::BL || kind == a64::BLR || tail ) {

				uint64_t target = kind == a64::BL ? ins.target ( ) : ( kind == a64::B ? arm64_tail_target ( db, ins ) : 0 );
				uint64_t inner = target ? arm64_entry ( db, target, depth + 1 ) : ~0ull;

				use |= inner == ~0ull ? written & a64_arguments : inner;

				if ( !tail )
					def |= a64_clobbered;

				written = 0;

			} else if ( kind == a64::RET )
				use |= returned;
			else
				written |= def & a64_arguments;

			step_use.push ( use );
			step_def.push ( def );

		}

		step_end [ static_cast < size_t > ( i ) ] = step_use.count ( );

	}

	for ( bool moved = true; moved; ) {

		moved = false;

		for ( int32_t i = count - 1; i >= 0; i-- ) {

			const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
			uint64_t in = 0;

			for ( int32_t e = 0; e < item.out_count; e++ )
				in |= live [ static_cast < size_t > ( graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to ) ];

			int32_t begin = i ? step_end [ static_cast < size_t > ( i - 1 ) ] : 0;

			for ( int32_t k = step_end [ static_cast < size_t > ( i ) ] - 1; k >= begin; k-- )
				in = ( in & ~step_def [ static_cast < size_t > ( k ) ] ) | step_use [ static_cast < size_t > ( k ) ];

			if ( in != live [ static_cast < size_t > ( i ) ] ) {

				live [ static_cast < size_t > ( i ) ] = in;
				moved = true;

			}

		}

	}

	return count ? live [ 0 ] & ( a64_arguments | ( 1ull << 8 ) ) : 0;

}
