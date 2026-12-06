#include "analysis/arm64/arm64.h"
#include "arm64/decoder/decoder.h"
#include "base/strings/strings.h"

uint32_t analysis::arm_written ( const arm64::instruction& ins ) {

	if ( ins.control == arm64::flow::CALL )
		return 0x4007FFFFu;

	if ( ins.control != arm64::flow::NONE )
		return 0;

	const char* name = ins.name;
	bool load = name [ 0 ] == 'l' && name [ 1 ] == 'd';
	bool swap = ( name [ 0 ] == 's' && name [ 1 ] == 'w' && name [ 2 ] == 'p' ) || ( name [ 0 ] == 'c' && name [ 1 ] == 'a' && name [ 2 ] == 's' );
	bool quiet = arm_store ( ins ) || ( name [ 0 ] == 'c' && name [ 1 ] == 'm' ) || ( name [ 0 ] == 'c' && name [ 1 ] == 'c' && name [ 2 ] == 'm' ) || ( name [ 0 ] == 't' && name [ 1 ] == 's' && name [ 2 ] == 't' );
	bool memory = false;
	uint32_t mask = 0;

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const arm64::operand& item = ins.operands [ i ];

		if ( item.type == arm64::kind::MEM ) {

			if ( ( item.mode == arm64::addressing::PRE || item.mode == arm64::addressing::POST || item.mode == arm64::addressing::POST_REGISTER ) && item.reg < 31 )
				mask |= 1u << item.reg;

			memory = true;

			continue;

		}

		if ( quiet || item.type != arm64::kind::REG || ( item.size != arm64::bank::X && item.size != arm64::bank::W ) || item.reg >= 31 )
			continue;

		if ( i == 0 || ( ( load || swap ) && !memory ) )
			mask |= 1u << item.reg;

	}

	return mask;

}

bool analysis::arm_store ( const arm64::instruction& ins ) {

	return ins.name [ 0 ] == 's' && ins.name [ 1 ] == 't';

}

bool analysis::arm_source ( const arm_regs& regs, const arm64::instruction& ins, uint64_t& value ) {

	uint32_t reg = ( ins.code >> 5 ) & 31;

	for ( int32_t i = 0; i < ins.count; i++ ) {

		if ( ins.operands [ i ].type == arm64::kind::MEM ) {

			reg = ins.operands [ i ].reg;

			break;

		}

	}

	if ( reg >= 31 || !( regs.known & ( 1u << reg ) ) )
		return false;

	value = regs.value [ reg ];

	return true;

}

bool analysis::arm_reference ( const arm_regs& regs, const arm64::instruction& ins, uint64_t& target, ref& type ) {

	uint32_t code = ins.code;

	if ( ( code & 0x9F000000u ) == 0x10000000u && ins.count >= 2 && ins.operands [ 1 ].type == arm64::kind::LABEL ) {

		target = static_cast < uint64_t > ( ins.operands [ 1 ].value );
		type = ref::ADDRESS;

		return true;

	}

	if ( ( code & 0x9F000000u ) == 0x90000000u || ins.control != arm64::flow::NONE )
		return false;

	for ( int32_t i = 0; i < ins.count; i++ ) {

		if ( ins.operands [ i ].type == arm64::kind::LABEL ) {

			target = static_cast < uint64_t > ( ins.operands [ i ].value );
			type = ref::READ;

			return true;

		}

	}

	if ( ( code & 0xFF800000u ) == 0x91000000u ) {

		uint32_t rn = ( code >> 5 ) & 31;

		if ( rn >= 31 || !( regs.known & ( 1u << rn ) ) )
			return false;

		target = regs.value [ rn ] + ( static_cast < uint64_t > ( ( code >> 10 ) & 0xFFF ) << ( ( ( code >> 22 ) & 1 ) ? 12 : 0 ) );
		type = ref::ADDRESS;

		return true;

	}

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const arm64::operand& item = ins.operands [ i ];

		if ( item.type != arm64::kind::MEM )
			continue;

		if ( item.mode == arm64::addressing::REGISTER || item.mode == arm64::addressing::POST_REGISTER || item.reg >= 31 || !( regs.known & ( 1u << item.reg ) ) )
			return false;

		target = regs.value [ item.reg ] + ( item.mode == arm64::addressing::POST ? 0 : static_cast < uint64_t > ( item.value ) );
		type = arm_store ( ins ) ? ref::WRITE : ref::READ;

		return true;

	}

	return false;

}

void analysis::arm_step ( arm_regs& regs, const arm64::instruction& ins ) {

	uint32_t code = ins.code;
	uint32_t rd = code & 31;
	bool set = false;
	bool precise = false;
	bool hold = false;
	uint32_t hold_reg = 31;
	uint64_t value = 0;
	uint64_t slot = 0;

	if ( ( code & 0x1F000000u ) == 0x10000000u && ins.count >= 2 && ins.operands [ 1 ].type == arm64::kind::LABEL ) {

		set = true;
		precise = !( code >> 31 );
		value = static_cast < uint64_t > ( ins.operands [ 1 ].value );

	} else if ( ( code & 0xFF800000u ) == 0x91000000u ) {

		uint32_t rn = ( code >> 5 ) & 31;

		if ( rn < 31 && ( regs.known & ( 1u << rn ) ) ) {

			set = true;
			precise = true;
			value = regs.value [ rn ] + ( static_cast < uint64_t > ( ( code >> 10 ) & 0xFFF ) << ( ( ( code >> 22 ) & 1 ) ? 12 : 0 ) );

		}

	} else if ( ( code & 0xFFE0FFE0u ) == 0xAA0003E0u ) {

		uint32_t rm = ( code >> 16 ) & 31;

		if ( rm < 31 && ( regs.known & ( 1u << rm ) ) ) {

			set = true;
			precise = ( regs.exact & ( 1u << rm ) ) != 0;
			value = regs.value [ rm ];

		}

		if ( rm < 31 && ( regs.holds & ( 1u << rm ) ) ) {

			hold = true;
			hold_reg = rd;
			slot = regs.loaded [ rm ];

		}

	}

	if ( ins.count && ins.operands [ 0 ].type == arm64::kind::REG && ins.operands [ 0 ].size == arm64::bank::X && ( base::same_text ( ins.name, "ldr" ) || base::same_text ( ins.name, "ldur" ) ) ) {

		uint64_t target = 0;
		ref type = ref::READ;

		if ( arm_reference ( regs, ins, target, type ) && type == ref::READ ) {

			hold = true;
			hold_reg = ins.operands [ 0 ].reg;
			slot = target;

		}

	}

	if ( ( code & 0x7F800000u ) == 0x71000000u ) {

		regs.compare = static_cast < uint64_t > ( ( code >> 10 ) & 0xFFF ) << ( ( ( code >> 22 ) & 1 ) ? 12 : 0 );
		regs.compared = true;

	} else if ( arm_flags ( ins ) )
		regs.compared = false;

	uint32_t mask = arm_written ( ins );

	regs.known &= ~mask;
	regs.exact &= ~mask;
	regs.holds &= ~mask;

	if ( set && rd < 31 ) {

		regs.known |= 1u << rd;
		regs.value [ rd ] = value;

		if ( precise )
			regs.exact |= 1u << rd;

	}

	if ( hold && hold_reg < 31 ) {

		regs.holds |= 1u << hold_reg;
		regs.loaded [ hold_reg ] = slot;

	}

}

bool analysis::arm_slot ( const arm_regs& regs, const arm64::instruction& ins, uint64_t& slot ) {

	if ( !ins.count || ins.operands [ 0 ].type != arm64::kind::REG )
		return false;

	uint32_t reg = ins.operands [ 0 ].reg;

	if ( reg >= 31 || !( regs.holds & ( 1u << reg ) ) )
		return false;

	slot = regs.loaded [ reg ];

	return true;

}

bool analysis::arm_flags ( const arm64::instruction& ins ) {

	static const char* const setters [ ] = { "cmp", "cmn", "tst", "ccmp", "ccmn", "adds", "subs", "ands", "bics", "adcs", "sbcs", "negs", "ngcs", "fcmp", "fcmpe", "fccmp", "fccmpe", "msr", "setf8", "setf16", "rmif", "cfinv", "axflag", "xaflag" };

	if ( ins.control == arm64::flow::CALL )
		return true;

	for ( const char* name : setters ) {

		if ( base::same_text ( ins.name, name ) )
			return true;

	}

	return false;

}

void analysis::arm_limit ( arm_regs& regs, uint32_t code, bool taken ) {

	if ( !regs.compared || ( code & 0xFF000010u ) != 0x54000000u || regs.compare >= 8192 )
		return;

	uint32_t cond = code & 15;
	uint32_t limit = static_cast < uint32_t > ( regs.compare );

	if ( taken && cond == 9 )
		regs.bound = limit + 1;
	else if ( taken && cond == 3 )
		regs.bound = limit;
	else if ( !taken && cond == 8 )
		regs.bound = limit + 1;
	else if ( !taken && cond == 2 )
		regs.bound = limit;

}

int32_t analysis::arm_def ( const arm_seen* ring, int32_t before, uint32_t reg ) {

	if ( reg >= 31 )
		return -1;

	for ( int32_t i = before - 1; i >= 0; i-- ) {

		if ( arm_written ( ring [ i ].ins ) & ( 1u << reg ) )
			return i;

	}

	return -1;

}

bool analysis::arm_bound ( const arm_seen* ring, int32_t before, uint32_t& bound ) {

	for ( int32_t i = before - 1; i >= 0; i-- ) {

		uint32_t code = ring [ i ].ins.code;

		if ( ( code & 0x7F800000u ) != 0x71000000u )
			continue;

		uint32_t limit = ( ( code >> 10 ) & 0xFFF ) << ( ( ( code >> 22 ) & 1 ) ? 12 : 0 );

		for ( int32_t k = i + 1; k < before; k++ ) {

			uint32_t next = ring [ k ].ins.code;

			if ( ( next & 0xFF000010u ) != 0x54000000u )
				continue;

			if ( ( next & 15 ) == 8 ) {

				bound = limit + 1;

				return true;

			}

			if ( ( next & 15 ) == 2 ) {

				bound = limit;

				return true;

			}

			return false;

		}

		return false;

	}

	return false;

}

void analysis::arm_table ( worker& w, base::list < arm_pending >& pending, const arm_regs& regs, const arm_seen* ring, int32_t count ) {

	engine& e = *w.owner;
	const loader::binary& file = *e.file;
	const arm64::instruction& jump = ring [ count - 1 ].ins;

	if ( !jump.count || jump.operands [ 0 ].type != arm64::kind::REG )
		return;

	uint32_t target_reg = jump.operands [ 0 ].reg;
	int32_t add_at = arm_def ( ring, count - 1, target_reg );

	if ( add_at < 0 || !ring [ add_at ].known )
		return;

	uint32_t code = ring [ add_at ].ins.code;
	uint32_t amount = 0;
	int32_t extend = -1;

	if ( ( code & 0xFF200000u ) == 0x8B000000u && ( ( code >> 22 ) & 3 ) == 0 )
		amount = ( code >> 10 ) & 63;
	else if ( ( code & 0xFFE00000u ) == 0x8B200000u ) {

		extend = static_cast < int32_t > ( ( code >> 13 ) & 7 );
		amount = ( code >> 10 ) & 7;

	} else
		return;

	if ( ( code & 31 ) != target_reg || amount > 4 )
		return;

	uint64_t anchor = ring [ add_at ].source;
	int32_t load_at = arm_def ( ring, add_at, ( code >> 16 ) & 31 );

	if ( load_at < 0 || !ring [ load_at ].known )
		return;

	uint32_t load = ring [ load_at ].ins.code;

	if ( ( load & 0x3F200C00u ) != 0x38200800u )
		return;

	uint32_t size = load >> 30;
	uint32_t opc = ( load >> 22 ) & 3;

	if ( !opc || size == 3 || ( size == 2 && opc == 3 ) )
		return;

	uint32_t width = 8u << size;
	bool sign = opc >= 2;

	if ( extend >= 0 ) {

		uint32_t span = 8u << ( extend & 3 );

		if ( span <= width ) {

			width = span;
			sign = extend >= 4;

		}

	}

	uint32_t bound = 0;

	if ( !arm_bound ( ring, load_at, bound ) )
		bound = regs.bound;

	if ( !bound || bound > 4096 )
		return;

	jump_table table;

	table.jump = jump.address;
	table.table = ring [ load_at ].source;
	table.anchor = anchor;
	table.entry_size = static_cast < uint8_t > ( 1u << size );
	table.type = table_kind::SCALED;
	table.shift = static_cast < uint8_t > ( amount );
	table.value_bits = static_cast < uint8_t > ( width );
	table.signed_entries = sign;

	uint32_t valid = 0;

	for ( uint32_t k = 0; k < bound; k++ ) {

		uint64_t destination = 0;

		if ( !table_entry ( file, table, k, destination ) || ( destination & 3 ) )
			break;

		int32_t index = e.db->map_of ( destination );

		if ( index < 0 || destination - e.db->maps [ static_cast < size_t > ( index ) ].start >= e.db->maps [ static_cast < size_t > ( index ) ].decodable )
			break;

		valid++;

	}

	if ( !valid )
		return;

	table.count = valid;

	for ( uint32_t k = 0; k < valid; k++ ) {

		uint64_t destination = 0;

		table_entry ( file, table, k, destination );
		mark_label ( e, destination );
		note_ref ( w, destination, jump.address, ref::TABLE );

		arm_pending next;

		next.address = destination;
		next.regs = regs;
		pending.push ( next );

	}

	w.found.push ( table );

}

void analysis::arm_pointer ( worker& w, const arm_regs& regs, uint32_t reg ) {

	if ( reg >= 31 || !( regs.known & regs.exact & ( 1u << reg ) ) )
		return;

	database& db = *w.owner->db;
	uint64_t value = regs.value [ reg ];
	int32_t index = db.map_of ( value );

	if ( index < 0 || ( value & 3 ) || value - db.maps [ static_cast < size_t > ( index ) ].start >= db.maps [ static_cast < size_t > ( index ) ].decodable )
		return;

	w.taken.push ( value );
	w.guesses.push ( value );

}

void analysis::arm_walk ( worker& w, uint64_t seed ) {

	engine& e = *w.owner;
	database& db = *e.db;
	base::list < arm_pending > pending;
	arm_pending first;
	arm_seen ring [ 24 ];

	first.address = seed;
	pending.push ( first );

	while ( !pending.empty ( ) ) {

		arm_pending item = pending.back ( );
		uint64_t at = item.address;
		arm_regs& regs = item.regs;
		int32_t count = 0;

		pending.pop ( );

		for ( ;; ) {

			int32_t index = db.map_of ( at );

			if ( index < 0 )
				break;

			code_map& map = db.maps [ static_cast < size_t > ( index ) ];
			uint64_t offset = at - map.start;

			if ( ( offset & 3 ) || offset + 4 > map.decodable || atomic_test ( map.covered, offset ) )
				break;

			arm64::instruction ins;

			if ( !arm64::decode ( e.file->data + map.offset + offset, 4, at, ins ) )
				break;

			if ( any_covered ( map.covered, offset + 1, 3 ) )
				break;

			atomic_set ( map.starts, offset );
			atomic_cover ( map.covered, offset, 4 );
			w.decoded++;

			if ( count == 24 ) {

				for ( int32_t i = 1; i < 24; i++ )
					ring [ i - 1 ] = ring [ i ];

				count = 23;

			}

			arm_seen& seen = ring [ count++ ];

			seen.ins = ins;
			seen.source = 0;
			seen.known = arm_source ( regs, ins, seen.source );

			uint64_t target = 0;
			ref type = ref::READ;

			if ( arm_reference ( regs, ins, target, type ) && in_image ( e, target ) )
				note_ref ( w, target, at, type );

			if ( arm_store ( ins ) && ins.count && ins.operands [ 0 ].type == arm64::kind::REG && ins.operands [ 0 ].size == arm64::bank::X )
				arm_pointer ( w, regs, ins.operands [ 0 ].reg );

			bool stop = false;

			switch ( ins.control ) {

				case arm64::flow::CALL:

					for ( uint32_t k = 0; k < 8; k++ )
						arm_pointer ( w, regs, k );

					if ( ins.direct ( ) ) {

						target = ins.target ( );

						if ( target != ins.next ( ) && db.map_of ( target ) >= 0 ) {

							note_ref ( w, target, at, ref::CALL );
							w.calls.push ( target );

						}

					} else {

						uint64_t slot = 0;

						if ( arm_slot ( regs, ins, slot ) ) {

							int32_t import = slot_import ( e, slot );

							if ( import >= 0 ) {

								note_ref ( w, slot, at, ref::CALL );

								if ( is_noreturn_name ( e.file->imports [ static_cast < size_t > ( import ) ].name.get ( ) ) )
									stop = true;

							}

						}

					}

					break;

				case arm64::flow::JUMP:

					if ( ins.direct ( ) ) {

						target = ins.target ( );

						if ( db.map_of ( target ) >= 0 ) {

							arm_pending next;

							note_ref ( w, target, at, ref::JUMP );
							mark_label ( e, target );
							next.address = target;
							next.regs = regs;
							pending.push ( next );

						}

					} else {

						uint64_t slot = 0;

						if ( arm_slot ( regs, ins, slot ) && slot_import ( e, slot ) >= 0 )
							note_ref ( w, slot, at, ref::JUMP );
						else
							arm_table ( w, pending, regs, ring, count );

					}

					stop = true;

					break;

				case arm64::flow::BRANCH:

					if ( ins.direct ( ) ) {

						target = ins.target ( );

						if ( db.map_of ( target ) >= 0 ) {

							arm_pending next;

							note_ref ( w, target, at, ref::BRANCH );
							mark_label ( e, target );
							next.address = target;
							next.regs = regs;
							arm_limit ( next.regs, ins.code, true );
							pending.push ( next );

						}

					}

					arm_limit ( regs, ins.code, false );

					break;

				case arm64::flow::RETURN:
				case arm64::flow::STOP:
					stop = true;
					break;

				default:
					break;

			}

			arm_step ( regs, ins );

			if ( stop )
				break;

			at = ins.next ( );

		}

	}

}

void analysis::arm_pdata ( engine& e, base::list < seed_entry >& seeds ) {

	const loader::binary& file = *e.file;

	if ( file.type != loader::format::PE64 || file.directory_count < 4 || !file.directories [ 3 ].address )
		return;

	uint64_t at = 0;

	if ( !file.offset_of ( file.base + file.directories [ 3 ].address, at ) )
		return;

	uint32_t count = file.directories [ 3 ].size / 8;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t entry = at + static_cast < uint64_t > ( i ) * 8;

		if ( entry + 8 > file.size )
			break;

		uint32_t begin = file.read32 ( entry );
		uint32_t unwind = file.read32 ( entry + 4 );
		uint64_t length = 0;

		if ( !begin || ( begin & 3 ) )
			continue;

		if ( unwind & 3 )
			length = static_cast < uint64_t > ( ( unwind >> 2 ) & 0x7FF ) * 4;
		else {

			uint64_t info = 0;

			if ( file.offset_of ( file.base + unwind, info ) && info + 4 <= file.size )
				length = static_cast < uint64_t > ( file.read32 ( info ) & 0x3FFFF ) * 4;

		}

		if ( !length )
			continue;

		seed_entry seed;

		seed.address = file.base + begin;
		seed.end = file.base + begin + length;
		seed.flags = FROM_PDATA;
		seeds.push ( seed );

	}

}

bool analysis::arm_padding ( uint32_t word ) {

	return ( word >> 16 ) == 0 || word == 0xD503201Fu;

}

bool analysis::arm_entry ( uint32_t word ) {

	if ( ( word & 0xFFC07FFFu ) == 0xA9807BFDu )
		return true;

	if ( ( word & 0xFFC003E0u ) == 0xA98003E0u )
		return true;

	if ( ( word & 0xFF8003FFu ) == 0xD10003FFu )
		return true;

	if ( ( word & 0xFFE00FE0u ) == 0xF8000FE0u )
		return true;

	return word == 0xD503233Fu || word == 0xD503237Fu || word == 0xD503245Fu || word == 0xD50324DFu;

}

bool analysis::arm_boundary ( const engine& e, const code_map& map, uint64_t offset ) {

	if ( !offset )
		return true;

	if ( atomic_test ( map.covered, offset - 1 ) )
		return true;

	if ( offset < 4 )
		return false;

	const uint8_t* bytes = e.file->data + map.offset + offset - 4;
	uint32_t word = e.file->read32 ( map.offset + offset - 4 );

	if ( arm_padding ( word ) )
		return true;

	arm64::instruction prior;

	if ( !arm64::decode ( bytes, 4, map.start + offset - 4, prior ) )
		return false;

	return prior.control == arm64::flow::RETURN || prior.control == arm64::flow::STOP || prior.control == arm64::flow::JUMP;

}

void analysis::arm_prologues ( engine& e, base::list < uint64_t >& out ) {

	database& db = *e.db;

	for ( const code_map& map : db.maps ) {

		uint64_t offset = 0;

		while ( offset < map.decodable ) {

			if ( atomic_test ( map.covered, offset ) ) {

				uint64_t end = db.covered_end ( map.start + offset, map.start + map.decodable );

				offset = end - map.start;

				continue;

			}

			uint64_t gap_end = db.uncovered_end ( map.start + offset, map.start + map.decodable ) - map.start;
			bool fresh = true;

			for ( uint64_t at = ( offset + 3 ) & ~3ull; at + 4 <= gap_end; at += 4 ) {

				uint32_t word = e.file->read32 ( map.offset + at );

				if ( arm_padding ( word ) ) {

					fresh = true;

					continue;

				}

				if ( fresh && arm_entry ( word ) )
					out.push ( map.start + at );

				fresh = word == 0xD65F03C0u || ( word & 0xFC000000u ) == 0x14000000u;

			}

			offset = gap_end;

		}

	}

}

int32_t analysis::arm_thunk ( const engine& e, uint64_t start ) {

	const database& db = *e.db;
	arm_regs regs;

	for ( uint64_t k = 0; k < 5; k++ ) {

		arm64::instruction ins;

		if ( !db.decode_arm ( start + k * 4, ins ) )
			return -1;

		if ( ins.control == arm64::flow::JUMP && !ins.direct ( ) ) {

			uint64_t slot = 0;

			return arm_slot ( regs, ins, slot ) ? slot_import ( e, slot ) : -1;

		}

		if ( ins.control != arm64::flow::NONE )
			return -1;

		arm_step ( regs, ins );

	}

	return -1;

}

bool analysis::arm_replay ( const database& db, uint64_t address, arm_regs& regs, arm64::instruction& ins ) {

	regs = arm_regs ( );

	if ( !db.decode_arm ( address, ins ) )
		return false;

	uint64_t from = address;

	for ( int32_t k = 0; k < 16 && from >= 4 && db.function_starting ( from ) < 0; k++ ) {

		arm64::instruction prior;

		if ( !db.is_start ( from - 4 ) || !db.decode_arm ( from - 4, prior ) )
			break;

		if ( prior.control == arm64::flow::RETURN || prior.control == arm64::flow::STOP || prior.control == arm64::flow::JUMP )
			break;

		from -= 4;

	}

	for ( uint64_t at = from; at < address; at += 4 ) {

		arm64::instruction step;

		if ( db.decode_arm ( at, step ) )
			arm_step ( regs, step );

	}

	return true;

}

bool analysis::arm_target ( const database& db, uint64_t address, uint64_t& target, ref& type ) {

	arm_regs regs;
	arm64::instruction ins;

	return arm_replay ( db, address, regs, ins ) && arm_reference ( regs, ins, target, type );

}

bool analysis::arm_branch_slot ( const database& db, uint64_t address, uint64_t& slot ) {

	arm_regs regs;
	arm64::instruction ins;

	return arm_replay ( db, address, regs, ins ) && ( ins.control == arm64::flow::CALL || ins.control == arm64::flow::JUMP ) && !ins.direct ( ) && arm_slot ( regs, ins, slot );

}