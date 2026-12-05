#include "analysis/ppc/ppc.h"
#include "base/strings/strings.h"

int64_t analysis::ppc_extend ( uint64_t value, int32_t width ) {

	int32_t shift = 64 - width;

	return static_cast < int64_t > ( value << shift ) >> shift;

}

uint64_t analysis::ppc_rotate ( uint64_t value, uint32_t amount, bool word ) {

	if ( word ) {

		value &= 0xFFFFFFFFull;
		value |= value << 32;

	}

	amount &= 63;

	return amount ? ( value << amount ) | ( value >> ( 64 - amount ) ) : value;

}

uint64_t analysis::ppc_mask ( uint32_t first, uint32_t last ) {

	uint64_t high = ~0ull >> ( first & 63 );
	uint64_t low = ~0ull << ( 63 - ( last & 63 ) );

	return first <= last ? high & low : high | low;

}

uint32_t analysis::ppc_written ( const ppc::instruction& p ) {

	const char* n = p.name;

	if ( !p.count || p.operands [ 0 ].type != ppc::kind::REG )
		return 32;

	if ( ( n [ 0 ] == 'p' && n [ 1 ] == 's' && n [ 2 ] == 't' ) || ( n [ 0 ] == 'h' && n [ 1 ] == 'a' ) || ( n [ 0 ] == 'd' && n [ 1 ] == 's' ) || ( n [ 0 ] == 's' && n [ 1 ] == 't' ) || ( n [ 0 ] == 'c' && n [ 1 ] == 'm' && n [ 2 ] == 'p' ) || ( n [ 0 ] == 't' && ( n [ 1 ] == 'w' || n [ 1 ] == 'd' ) ) || ( n [ 0 ] == 'm' && n [ 1 ] == 't' ) || ( n [ 0 ] == 'd' && n [ 1 ] == 'c' ) || ( n [ 0 ] == 'i' && n [ 1 ] == 'c' ) )
		return 32;

	return p.operands [ 0 ].reg;

}

uint64_t analysis::ppc_entry ( const database& db, uint64_t target ) {

	uint64_t first = 0;
	uint64_t second = 0;
	int32_t index = db.file && db.xlen == 64 ? db.file->section_at ( target ) : -1;

	if ( index >= 0 && base::same_text ( db.file->sections [ static_cast < size_t > ( index ) ].name, L".opd" ) && machine_word ( db, target, 8, first ) && db.map_of ( first ) >= 0 )
		return first;

	if ( db.xlen != 64 || target < 8 || !machine_word ( db, target - 8, 4, first ) || !machine_word ( db, target - 4, 4, second ) )
		return target;

	bool setup = ( first & 0xFFFF0000u ) == 0x3C4C0000u || ( first & 0xFFFF0000u ) == 0x3C400000u;

	return setup && ( second & 0xFFFF0000u ) == 0x38420000u ? target - 8 : target;

}

bool analysis::ppc_source ( const database& db, uint64_t address, uint32_t spr, uint32_t& reg ) {

	uint32_t pattern = 0x7C0003A6u | ( ( spr & 31 ) << 16 ) | ( ( spr >> 5 ) << 11 );
	uint32_t touched = 0;

	for ( uint64_t k = 1; k <= 8; k++ ) {

		machine_ins prior;

		if ( address < 4 * k || !machine_decode ( db, address - 4 * k, prior ) || prior.control != x86::flow::NONE )
			return false;

		uint32_t code = prior.body.as_ppc.code;

		if ( ( code & 0xFC1FFFFFu ) == pattern ) {

			reg = ( code >> 21 ) & 31;

			return !( ( touched >> reg ) & 1 );

		}

		uint32_t written = ppc_written ( prior.body.as_ppc );

		if ( written < 32 )
			touched |= 1u << written;

	}

	return false;

}

void analysis::ppc_compare ( machine_regs& regs, uint32_t reg, uint32_t field, uint64_t bound ) {

	if ( reg >= 32 || bound > 8191 ) {

		regs.compared = false;

		return;

	}

	regs.compare_reg = reg;
	regs.compare = bound | ( static_cast < uint64_t > ( field & 7 ) << 32 );
	regs.compared = true;

}

void analysis::ppc_bound ( const machine_regs& regs, uint32_t code, machine_effect& out ) {

	uint32_t bo = ( code >> 21 ) & 31;
	uint32_t bi = ( code >> 16 ) & 31;

	if ( !regs.compared || regs.compare_reg >= 32 || ( bo & 0x14 ) != 0x04 || ( bi >> 2 ) != ( regs.compare >> 32 ) )
		return;

	uint32_t limit = static_cast < uint32_t > ( regs.compare & 0xFFFFFFFFull );
	bool truth = ( bo & 8 ) != 0;

	if ( ( bi & 3 ) == 1 ) {

		if ( truth )
			out.bound_fall = limit + 1;
		else
			out.bound_taken = limit + 1;

	} else if ( ( bi & 3 ) == 0 && limit ) {

		if ( truth )
			out.bound_taken = limit;
		else
			out.bound_fall = limit;

	}

}

bool analysis::ppc_memory ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	uint32_t code = ins.body.as_ppc.code;
	uint32_t opcode = code >> 26;
	uint32_t rt = ( code >> 21 ) & 31;
	uint32_t ra = ( code >> 16 ) & 31;
	int64_t offset = ppc_extend ( code & 0xFFFF, 16 );
	uint32_t width = 0;
	bool sign = false;
	bool store = false;
	bool update = false;
	bool floating = false;
	uint64_t base = 0;
	bool known = ra && machine_known ( regs, ra, base );

	switch ( opcode ) {

		case 32:
		case 33:
		case 34:
		case 35:
		case 40:
		case 41:
		case 42:
		case 43:
			width = opcode < 34 ? 32 : ( opcode < 36 ? 8 : 16 );
			sign = opcode == 42 || opcode == 43;
			update = ( opcode & 1 ) != 0;
			break;

		case 36:
		case 37:
		case 38:
		case 39:
		case 44:
		case 45:
			width = opcode < 38 ? 32 : ( opcode < 40 ? 8 : 16 );
			store = true;
			update = ( opcode & 1 ) != 0;
			break;

		case 48:
		case 49:
		case 50:
		case 51:
		case 52:
		case 53:
		case 54:
		case 55:
			floating = true;
			width = ( opcode & 2 ) ? 64 : 32;
			store = opcode >= 52;
			update = ( opcode & 1 ) != 0;
			break;

		case 58:
		case 62:

			if ( ( code & 3 ) == 3 )
				return false;

			offset = ppc_extend ( code & 0xFFFC, 16 );
			width = opcode == 58 && ( code & 3 ) == 2 ? 32 : 64;
			sign = width == 32;
			store = opcode == 62;
			update = ( code & 3 ) == 1;
			break;

		case 46:
		case 47:

			if ( known || !ra ) {

				out.target = machine_mask ( db, base + static_cast < uint64_t > ( offset ) );
				out.type = opcode == 46 ? ref::READ : ref::WRITE;
				out.referenced = true;

			}

			for ( uint32_t reg = rt; opcode == 46 && reg < 32; reg++ )
				machine_clear ( regs, reg );

			return true;

		default:
			return false;

	}

	if ( floating || !ra ) {

		if ( known || !ra ) {

			out.target = machine_mask ( db, base + static_cast < uint64_t > ( offset ) );
			out.type = store ? ref::WRITE : ref::READ;
			out.referenced = true;

		}

		if ( !floating && !store )
			machine_clear ( regs, rt );

	} else if ( store )
		machine_store ( db, regs, rt, ra, offset, width, out );
	else {

		machine_load ( db, regs, rt, ra, offset, width, sign, out );

		if ( known && width == 32 && db.xlen == 32 && !out.valued && !update )
			ppc_constant ( db, regs, rt, machine_mask ( db, base + static_cast < uint64_t > ( offset ) ) );

	}

	if ( update && ra ) {

		if ( known )
			machine_set ( regs, ra, machine_mask ( db, base + static_cast < uint64_t > ( offset ) ), true );
		else
			machine_clear ( regs, ra );

	}

	return true;

}

bool analysis::ppc_indexed ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	uint32_t code = ins.body.as_ppc.code;
	uint32_t rt = ( code >> 21 ) & 31;
	uint32_t ra = ( code >> 16 ) & 31;
	uint32_t rb = ( code >> 11 ) & 31;
	uint32_t width = 0;
	bool sign = false;
	bool store = false;
	bool update = false;

	switch ( ( code >> 1 ) & 0x3FF ) {

		case 23:
			width = 32;
			break;

		case 55:
			width = 32;
			update = true;
			break;

		case 87:
			width = 8;
			break;

		case 119:
			width = 8;
			update = true;
			break;

		case 279:
			width = 16;
			break;

		case 311:
			width = 16;
			update = true;
			break;

		case 343:
			width = 16;
			sign = true;
			break;

		case 375:
			width = 16;
			sign = true;
			update = true;
			break;

		case 341:
			width = 32;
			sign = true;
			break;

		case 373:
			width = 32;
			sign = true;
			update = true;
			break;

		case 21:
			width = 64;
			break;

		case 53:
			width = 64;
			update = true;
			break;

		case 151:
		case 183:
		case 215:
		case 247:
		case 407:
		case 439:
		case 149:
		case 181: {

			uint32_t xo = ( code >> 1 ) & 0x3FF;
			uint64_t one = 0;
			uint64_t two = 0;
			uint64_t value = 0;
			bool known = ( !ra || machine_known ( regs, ra, one ) ) && machine_known ( regs, rb, two );

			width = xo == 215 || xo == 247 ? 8 : ( xo == 407 || xo == 439 ? 16 : ( xo == 149 || xo == 181 ? 64 : 32 ) );
			update = xo == 183 || xo == 247 || xo == 439 || xo == 181;
			store = true;

			if ( width >= 32 && machine_pointer ( regs, rt ) && machine_known ( regs, rt, value ) && value ) {

				out.storing = true;
				out.stored = value;

			}

			if ( known ) {

				out.target = machine_mask ( db, one + two );
				out.type = ref::WRITE;
				out.referenced = true;

			}

			if ( update && ra ) {

				if ( known )
					machine_set ( regs, ra, machine_mask ( db, one + two ), true );
				else
					machine_clear ( regs, ra );

			}

			return store;

		}

		default:
			return false;

	}

	machine_effect scratch;

	if ( !ra )
		machine_copy ( regs, rt, rb );
	else
		machine_add ( db, regs, rt, ra, rb, 0, scratch );

	machine_load ( db, regs, rt, rt, 0, width, sign, out );

	if ( update )
		machine_clear ( regs, ra );

	return true;

}

bool analysis::ppc_rotated ( const database& db, machine_regs& regs, const machine_ins& ins ) {

	uint32_t code = ins.body.as_ppc.code;
	uint32_t opcode = code >> 26;
	uint32_t rs = ( code >> 21 ) & 31;
	uint32_t ra = ( code >> 16 ) & 31;
	uint64_t value = 0;

	if ( opcode == 21 ) {

		uint32_t sh = ( code >> 11 ) & 31;
		uint32_t mb = ( code >> 6 ) & 31;
		uint32_t me = ( code >> 1 ) & 31;

		if ( !mb && sh && me == 31 - sh ) {

			machine_shifted ( db, regs, ra, rs, sh );

			return true;

		}

		if ( machine_known ( regs, rs, value ) )
			machine_set ( regs, ra, machine_mask ( db, ppc_rotate ( value, sh, true ) & ppc_mask ( mb + 32, me + 32 ) ), true );
		else if ( !sh && me == 31 && mb >= 20 )
			machine_range ( regs, ra, 0xFFFFFFFFull >> mb );
		else if ( !sh && me == 31 )
			machine_copy ( regs, ra, rs );
		else
			machine_clear ( regs, ra );

		return true;

	}

	if ( opcode != 30 )
		return false;

	uint32_t form = ( code >> 2 ) & 7;
	uint32_t sh = ( ( code >> 11 ) & 31 ) | ( ( ( code >> 1 ) & 1 ) << 5 );
	uint32_t raw = ( code >> 5 ) & 63;
	uint32_t edge = ( ( raw & 1 ) << 5 ) | ( raw >> 1 );

	if ( form > 2 )
		return false;

	if ( form == 1 && sh && edge == 63 - sh ) {

		machine_shifted ( db, regs, ra, rs, sh );

		return true;

	}

	uint64_t mask = form == 0 ? ppc_mask ( edge, 63 ) : ( form == 1 ? ppc_mask ( 0, edge ) : ppc_mask ( edge, 63 - sh ) );

	if ( machine_known ( regs, rs, value ) )
		machine_set ( regs, ra, machine_mask ( db, ppc_rotate ( value, sh, false ) & mask ), true );
	else if ( form == 0 && !sh && edge >= 52 )
		machine_range ( regs, ra, ~0ull >> edge );
	else if ( form == 0 && !sh )
		machine_copy ( regs, ra, rs );
	else
		machine_clear ( regs, ra );

	return true;

}

bool analysis::ppc_fixed ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	if ( ppc_indexed ( db, regs, ins, out ) )
		return true;

	uint32_t code = ins.body.as_ppc.code;
	uint32_t rt = ( code >> 21 ) & 31;
	uint32_t ra = ( code >> 16 ) & 31;
	uint32_t rb = ( code >> 11 ) & 31;
	uint32_t xo = ( code >> 1 ) & 0x3FF;
	uint64_t one = 0;
	uint64_t two = 0;
	uint64_t value = 0;

	if ( ( ( code >> 1 ) & 31 ) == 15 ) {

		machine_clear ( regs, rt );

		return true;

	}

	switch ( xo & 0x1FF ) {

		case 266:
			machine_add ( db, regs, rt, ra, rb, 0, out );
			return true;

		case 40:

			if ( machine_known ( regs, ra, one ) && machine_known ( regs, rb, two ) )
				machine_set ( regs, rt, machine_mask ( db, two - one ), true );
			else
				machine_clear ( regs, rt );

			return true;

		case 104:

			if ( machine_known ( regs, ra, one ) )
				machine_set ( regs, rt, machine_mask ( db, 0 - one ), true );
			else
				machine_clear ( regs, rt );

			return true;

		default:
			break;

	}

	switch ( xo ) {

		case 444:
		case 28:
		case 316:
		case 60:

			if ( xo == 444 && rt == rb )
				machine_copy ( regs, ra, rt );
			else if ( machine_known ( regs, rt, one ) && machine_known ( regs, rb, two ) )
				machine_set ( regs, ra, xo == 444 ? one | two : ( xo == 28 ? one & two : ( xo == 316 ? one ^ two : one & ~two ) ), true );
			else
				machine_clear ( regs, ra );

			return true;

		case 986:
		case 922:
		case 954:

			if ( machine_known ( regs, rt, value ) )
				machine_set ( regs, ra, machine_mask ( db, static_cast < uint64_t > ( ppc_extend ( value, xo == 986 ? 32 : ( xo == 922 ? 16 : 8 ) ) ) ), true );
			else if ( xo == 986 )
				machine_copy ( regs, ra, rt );
			else
				machine_clear ( regs, ra );

			return true;

		case 339: {

			uint32_t spr = ( ( code >> 16 ) & 31 ) | ( ( ( code >> 11 ) & 31 ) << 5 );
			uint64_t link = 0;

			if ( spr == 8 && ppc_link_value ( db, ins.address, link ) ) {

				machine_set ( regs, rt, machine_mask ( db, link ), true );
				machine_point ( regs, rt, true );

			} else
				machine_clear ( regs, rt );

			return true;

		}

		case 32:

			if ( machine_known ( regs, rb, two ) )
				ppc_compare ( regs, ra, rt >> 2, two );

			return true;

		case 0:
		case 4:
		case 68:
		case 467:
		case 598:
		case 854:
			return true;

		default:
			return false;

	}

}

void analysis::ppc_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	const ppc::instruction& p = ins.body.as_ppc;
	uint32_t code = p.code;
	uint32_t opcode = code >> 26;
	uint32_t rt = ( code >> 21 ) & 31;
	uint32_t ra = ( code >> 16 ) & 31;
	int64_t immediate = ppc_extend ( code & 0xFFFF, 16 );
	uint64_t low = code & 0xFFFF;
	uint64_t value = 0;

	if ( ppc_prefixed ( db, regs, ins, out ) )
		return;

	if ( ppc_memory ( db, regs, ins, out ) )
		return;

	switch ( opcode ) {

		case 14:

			if ( !ra )
				machine_set ( regs, rt, machine_mask ( db, static_cast < uint64_t > ( immediate ) ), true );
			else if ( machine_known ( regs, ra, value ) ) {

				bool pointer = machine_pointer ( regs, ra );

				machine_set ( regs, rt, machine_mask ( db, value + static_cast < uint64_t > ( immediate ) ), true );
				machine_point ( regs, rt, pointer );
				machine_produced ( db, regs, rt, out );

			} else if ( !immediate )
				machine_copy ( regs, rt, ra );
			else
				machine_clear ( regs, rt );

			return;

		case 15: {

			uint64_t high = static_cast < uint64_t > ( ppc_extend ( low << 16, 32 ) );

			if ( !ra )
				machine_set ( regs, rt, machine_mask ( db, high ), false );
			else if ( machine_known ( regs, ra, value ) )
				machine_set ( regs, rt, machine_mask ( db, value + high ), false );
			else
				machine_clear ( regs, rt );

			machine_point ( regs, rt, true );

			return;

		}

		case 12:
		case 13:

			if ( machine_known ( regs, ra, value ) )
				machine_set ( regs, rt, machine_mask ( db, value + static_cast < uint64_t > ( immediate ) ), true );
			else
				machine_clear ( regs, rt );

			return;

		case 24:
		case 25:
		case 26:
		case 27: {

			uint64_t bits = ( opcode & 1 ) ? low << 16 : low;

			if ( rt == ra && !bits )
				return;

			if ( machine_known ( regs, rt, value ) ) {

				bool pointer = opcode < 26 && machine_pointer ( regs, rt );

				machine_set ( regs, ra, opcode < 26 ? value | bits : value ^ bits, true );
				machine_point ( regs, ra, pointer );

				if ( opcode < 26 )
					machine_produced ( db, regs, ra, out );

			} else if ( !bits )
				machine_copy ( regs, ra, rt );
			else
				machine_clear ( regs, ra );

			return;

		}

		case 28:

			if ( machine_known ( regs, rt, value ) )
				machine_set ( regs, ra, value & low, true );
			else
				machine_range ( regs, ra, low );

			return;

		case 29:
		case 7:
		case 8:
			machine_clear ( regs, opcode == 29 ? ra : rt );
			return;

		case 10:
			ppc_compare ( regs, ra, rt >> 2, low );
			return;

		case 2:
		case 3:
		case 11:
		case 18:
			return;

		case 16:
			ppc_bound ( regs, code, out );
			return;

		case 17:
			machine_clear ( regs, 3 );
			return;

		case 19: {

			uint32_t xo = ( code >> 1 ) & 0x3FF;
			uint32_t reg = 32;

			if ( ( xo == 528 || xo == 560 ) && ppc_source ( db, ins.address, xo == 528 ? 9 : 815, reg ) )
				machine_through ( regs, reg, 0, out );
			else if ( xo == 16 && ( code & 1 ) && ppc_source ( db, ins.address, 8, reg ) )
				machine_through ( regs, reg, 0, out );

			return;

		}

		case 20:
		case 21:
		case 23:
		case 30:

			if ( ppc_rotated ( db, regs, ins ) )
				return;

			break;

		case 31:

			if ( ppc_fixed ( db, regs, ins, out ) )
				return;

			break;

		default:
			break;

	}

	uint32_t written = ppc_written ( p );

	if ( written < 32 )
		machine_clear ( regs, written );

}

analysis::word_kind analysis::ppc_classify ( const database& db, const uint8_t* bytes, size_t room ) {

	if ( room < 4 )
		return word_kind::OTHER;

	uint32_t word = db.big ? ( static_cast < uint32_t > ( bytes [ 0 ] ) << 24 ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 8 ) | bytes [ 3 ] : static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );

	if ( !word || word == 0x60000000u )
		return word_kind::PAD;

	if ( word == 0x4E800020u )
		return word_kind::END;

	if ( ( word & 0xFFFF8000u ) == 0x94218000u || ( word & 0xFFFF8003u ) == 0xF8218001u || word == 0x7C0802A6u || ( word & 0xFFFF0000u ) == 0x3C4C0000u || ( word & 0xFFFF0000u ) == 0x3C400000u )
		return word_kind::OPEN;

	return word_kind::OTHER;

}

void analysis::ppc_tables ( database& db, const loader::binary& file ) {

	for ( const loader::section& item : file.sections ) {

		bool table = base::same_text ( item.name, L".toc" ) || base::same_text ( item.name, L".got2" ) || base::same_text ( item.name, L".got" );
		uint64_t size = base::max ( item.size, item.raw );

		if ( !table || !size )
			continue;

		if ( !db.got_high ) {

			db.got_low = item.address;
			db.got_high = item.address + size;

			continue;

		}

		uint64_t low = base::min ( db.got_low, item.address );
		uint64_t high = base::max ( db.got_high, item.address + size );

		if ( high - low <= 0x100000 ) {

			db.got_low = low;
			db.got_high = high;

		}

	}

}

void analysis::ppc_absolute ( const database& db, machine_regs& regs, uint32_t to, uint64_t address, uint32_t width, bool sign, machine_effect& out ) {

	address = machine_mask ( db, address );
	out.target = address;
	out.type = ref::READ;
	out.referenced = true;
	machine_clear ( regs, to );

	if ( to >= 32 || ( ( regs.pinned >> to ) & 1 ) )
		return;

	uint64_t value = 0;

	if ( width >= 32 && db.got_high && address >= db.got_low && address < db.got_high && machine_word ( db, address, width / 8, value ) && value ) {

		if ( width == 32 && sign )
			value = static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( value ) ) );

		machine_set ( regs, to, machine_mask ( db, value ), true );
		machine_point ( regs, to, true );
		out.valued = true;
		out.value = regs.value [ to ];

	}

	regs.holds |= 1u << to;
	regs.loaded [ to ] = address;

}

int64_t analysis::ppc_displacement ( const ppc::instruction& p ) {

	uint64_t raw = ( static_cast < uint64_t > ( p.prefix & 0x3FFFF ) << 16 ) | ( p.code & 0xFFFF );

	return ppc_extend ( raw, 34 );

}

bool analysis::ppc_prefixed ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	const ppc::instruction& p = ins.body.as_ppc;

	if ( p.length != 8 )
		return false;

	uint32_t type = ( p.prefix >> 24 ) & 3;
	uint32_t opcode = p.code >> 26;
	uint32_t rt = ( p.code >> 21 ) & 31;
	uint32_t ra = ( p.code >> 16 ) & 31;
	int64_t offset = ppc_displacement ( p );
	uint64_t base = 0;
	bool known = true;

	if ( type & 1 )
		return true;

	if ( p.relative )
		base = ins.address;
	else if ( ra )
		known = machine_known ( regs, ra, base );

	uint64_t address = machine_mask ( db, base + static_cast < uint64_t > ( offset ) );

	if ( type == 2 && opcode == 14 ) {

		if ( known ) {

			machine_set ( regs, rt, address, true );
			machine_point ( regs, rt, p.relative || machine_pointer ( regs, ra ) );
			machine_produced ( db, regs, rt, out );

		} else
			machine_clear ( regs, rt );

		return true;

	}

	uint32_t width = 0;
	bool sign = false;
	bool store = false;
	bool general = false;

	if ( type == 2 ) {

		switch ( opcode ) {

			case 32: width = 32; general = true; break;
			case 34: width = 8; general = true; break;
			case 40: width = 16; general = true; break;
			case 42: width = 16; sign = true; general = true; break;
			case 36: width = 32; store = true; break;
			case 38: width = 8; store = true; break;
			case 44: width = 16; store = true; break;
			case 48: width = 32; break;
			case 50: width = 64; break;
			case 52: width = 32; store = true; break;
			case 54: width = 64; store = true; break;
			default: return true;

		}

	} else {

		switch ( opcode ) {

			case 41: width = 32; sign = true; general = true; break;
			case 57: width = 64; general = true; break;
			case 56: width = 128; break;
			case 61: width = 64; store = true; break;
			case 60: width = 128; store = true; break;
			case 42: case 43: case 50: case 51: case 58: width = 128; break;
			case 46: case 47: case 54: case 55: case 62: width = 128; store = true; break;
			default: return true;

		}

	}

	if ( !known ) {

		if ( general || ( opcode == 56 && !store ) )
			machine_clear ( regs, rt );

		if ( opcode == 56 && !store )
			machine_clear ( regs, rt + 1 );

		return true;

	}

	if ( store ) {

		uint64_t value = 0;

		if ( width >= 32 && width <= 64 && opcode != 52 && opcode != 54 && machine_pointer ( regs, rt ) && machine_known ( regs, rt, value ) && value ) {

			out.storing = true;
			out.stored = value;

		}

		out.target = address;
		out.type = ref::WRITE;
		out.referenced = true;

		return true;

	}

	if ( general ) {

		ppc_absolute ( db, regs, rt, address, width, sign, out );

		return true;

	}

	out.target = address;
	out.type = ref::READ;
	out.referenced = true;

	if ( opcode == 56 ) {

		machine_clear ( regs, rt );
		machine_clear ( regs, rt + 1 );

	}

	return true;

}

int32_t analysis::ppc_stub_import ( const engine& e, uint64_t start ) {

	const database& db = *e.db;
	uint64_t candidates [ 2 ] = { 0, 0 };
	bool wide = db.xlen == 64;
	uint32_t pointer_reg = wide ? 2 : 30;

	if ( wide )
		candidates [ 0 ] = db.gp;

	for ( const loader::section& item : e.file->sections ) {

		if ( wide )
			break;

		if ( base::same_text ( item.name, L".got" ) )
			candidates [ 0 ] = item.address;
		else if ( base::same_text ( item.name, L".got2" ) )
			candidates [ 1 ] = item.address + 0x8000;

	}

	for ( uint64_t pointer : candidates ) {

		if ( !pointer )
			continue;

		machine_regs regs;
		uint64_t at = start;

		machine_entry ( db, regs, start, true );
		machine_set ( regs, pointer_reg, pointer, true );
		machine_point ( regs, pointer_reg, true );

		for ( int32_t k = 0; k < 6; k++ ) {

			machine_ins ins;
			machine_effect fx;

			if ( !machine_decode ( db, at, ins ) )
				break;

			machine_apply ( db, regs, ins, fx );

			if ( ins.control == x86::flow::JUMP && !ins.direct ) {

				int32_t import = fx.slotted ? slot_import ( e, fx.slot ) : -1;

				if ( import >= 0 )
					return import;

				break;

			}

			if ( ins.control != x86::flow::NONE )
				break;

			at = ins.next ( );

		}

	}

	return -1;

}

void analysis::ppc_constant ( const database& db, machine_regs& regs, uint32_t to, uint64_t address ) {

	uint64_t value = 0;
	int32_t index = db.file ? db.file->section_at ( address ) : -1;

	if ( index < 0 || to >= 32 || ( ( regs.pinned >> to ) & 1 ) )
		return;

	const loader::section& item = db.file->sections [ static_cast < size_t > ( index ) ];

	if ( item.write || !item.execute || !machine_word ( db, address, 4, value ) )
		return;

	machine_set ( regs, to, value, true );

}

bool analysis::ppc_link_value ( const database& db, uint64_t address, uint64_t& value ) {

	machine_ins prior;

	if ( address < 4 || !machine_decode ( db, address - 4, prior ) || prior.control != x86::flow::CALL || !prior.direct )
		return false;

	if ( prior.target == address ) {

		value = address;

		return true;

	}

	uint64_t word = 0;

	if ( !machine_word ( db, prior.target, 4, word ) || word != 0x4E800021u )
		return false;

	value = prior.target + 4;

	return true;

}