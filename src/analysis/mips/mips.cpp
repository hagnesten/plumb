#include "analysis/mips/mips.h"

int64_t analysis::mips_extend ( uint64_t value, int32_t width ) {

	int32_t shift = 64 - width;

	return static_cast < int64_t > ( value << shift ) >> shift;

}

bool analysis::mips_relative ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	const mips::instruction& m = ins.body.as_mips;
	int32_t label = -1;

	for ( int32_t i = 0; i < m.count; i++ ) {

		if ( m.operands [ i ].type == mips::kind::LABEL )
			label = i;

	}

	if ( label < 0 || !m.count || m.operands [ 0 ].type != mips::kind::REG )
		return false;

	uint32_t rt = m.operands [ 0 ].reg;
	uint64_t address = machine_mask ( db, static_cast < uint64_t > ( m.operands [ label ].value ) );

	if ( m.name [ 0 ] == 'l' && ( m.name [ 1 ] == 'w' || m.name [ 1 ] == 'd' ) ) {

		uint64_t value = 0;

		out.target = address;
		out.type = ref::READ;
		out.referenced = true;
		machine_clear ( regs, rt );

		if ( machine_word ( db, address, m.name [ 1 ] == 'd' ? 8 : 4, value ) ) {

			machine_set ( regs, rt, machine_mask ( db, m.name [ 1 ] == 'd' ? value : static_cast < uint64_t > ( mips_extend ( value, 32 ) ) ), true );
			out.valued = true;
			out.value = regs.value [ rt ];

		}

		return true;

	}

	bool upper = m.name [ 0 ] == 'a' && m.name [ 1 ] == 'u';

	machine_set ( regs, rt, address, !upper );
	machine_point ( regs, rt, true );

	if ( !upper )
		machine_produced ( db, regs, rt, out );

	return true;

}

void analysis::mips_special ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	uint32_t code = ins.body.as_mips.code;
	uint32_t rs = ( code >> 21 ) & 31;
	uint32_t rt = ( code >> 16 ) & 31;
	uint32_t rd = ( code >> 11 ) & 31;
	uint32_t sa = ( code >> 6 ) & 31;
	uint32_t funct = code & 63;
	uint64_t one = 0;
	uint64_t two = 0;

	switch ( funct ) {

		case 0x20:
		case 0x21:
		case 0x2C:
		case 0x2D:

			if ( !rt )
				machine_copy ( regs, rd, rs );
			else if ( !rs )
				machine_copy ( regs, rd, rt );
			else
				machine_add ( db, regs, rd, rs, rt, 0, out );

			break;

		case 0x25:

			if ( !rt )
				machine_copy ( regs, rd, rs );
			else if ( !rs )
				machine_copy ( regs, rd, rt );
			else if ( machine_known ( regs, rs, one ) && machine_known ( regs, rt, two ) )
				machine_set ( regs, rd, one | two, true );
			else
				machine_clear ( regs, rd );

			break;

		case 0x00:
		case 0x38:
		case 0x3C:
			machine_shifted ( db, regs, rd, rt, sa + ( funct == 0x3C ? 32 : 0 ) );
			break;

		case 0x2B:

			machine_clear ( regs, rd );

			if ( rd && machine_known ( regs, rt, two ) ) {

				regs.compare_reg = rd;
				regs.compare = two;
				regs.compared = true;

			}

			break;

		case 0x22:
		case 0x23:
		case 0x2E:
		case 0x2F:

			if ( machine_known ( regs, rs, one ) && machine_known ( regs, rt, two ) )
				machine_set ( regs, rd, machine_mask ( db, one - two ), true );
			else
				machine_clear ( regs, rd );

			break;

		case 0x08:
			machine_through ( regs, rs, 0, out );
			break;

		case 0x09:
			machine_through ( regs, rs, 0, out );
			machine_clear ( regs, rd );
			break;

		case 0x0C:
		case 0x0D:
		case 0x0F:
		case 0x11:
		case 0x13:
		case 0x18:
		case 0x19:
		case 0x1A:
		case 0x1B:
		case 0x1C:
		case 0x1D:
		case 0x1E:
		case 0x1F:
		case 0x30:
		case 0x31:
		case 0x32:
		case 0x33:
		case 0x34:
		case 0x36:

			if ( ins.body.as_mips.release6 && funct >= 0x18 && funct <= 0x1F )
				machine_clear ( regs, rd );

			break;

		default:
			machine_clear ( regs, rd );
			break;

	}

}

bool analysis::mips_memory ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	uint32_t code = ins.body.as_mips.code;
	uint32_t opcode = code >> 26;
	uint32_t rs = ( code >> 21 ) & 31;
	uint32_t rt = ( code >> 16 ) & 31;
	int64_t immediate = mips_extend ( code & 0xFFFF, 16 );
	bool six = ins.body.as_mips.release6;
	uint64_t base = 0;

	switch ( opcode ) {

		case 0x20:
			machine_load ( db, regs, rt, rs, immediate, 8, true, out );
			return true;

		case 0x24:
			machine_load ( db, regs, rt, rs, immediate, 8, false, out );
			return true;

		case 0x21:
			machine_load ( db, regs, rt, rs, immediate, 16, true, out );
			return true;

		case 0x25:
			machine_load ( db, regs, rt, rs, immediate, 16, false, out );
			return true;

		case 0x23:
			machine_load ( db, regs, rt, rs, immediate, 32, true, out );
			return true;

		case 0x27:
			machine_load ( db, regs, rt, rs, immediate, 32, false, out );
			return true;

		case 0x37:
			machine_load ( db, regs, rt, rs, immediate, 64, false, out );
			return true;

		case 0x28:
			machine_store ( db, regs, rt, rs, immediate, 8, out );
			return true;

		case 0x29:
			machine_store ( db, regs, rt, rs, immediate, 16, out );
			return true;

		case 0x2B:
			machine_store ( db, regs, rt, rs, immediate, 32, out );
			return true;

		case 0x3F:
			machine_store ( db, regs, rt, rs, immediate, 64, out );
			return true;

		case 0x22:
		case 0x26:
		case 0x1A:
		case 0x1B:
		case 0x30:
		case 0x34:
		case 0x31:
		case 0x35:

			if ( six && ( opcode == 0x30 || opcode == 0x34 || opcode == 0x1A || opcode == 0x1B || opcode == 0x22 || opcode == 0x26 ) )
				return false;

			if ( machine_known ( regs, rs, base ) ) {

				out.target = machine_mask ( db, base + static_cast < uint64_t > ( immediate ) );
				out.type = ref::READ;
				out.referenced = true;

			}

			if ( opcode != 0x31 && opcode != 0x35 )
				machine_clear ( regs, rt );

			return true;

		case 0x2A:
		case 0x2E:
		case 0x2C:
		case 0x2D:
		case 0x38:
		case 0x3C:
		case 0x39:
		case 0x3D:

			if ( six && opcode != 0x39 && opcode != 0x3D )
				return false;

			if ( machine_known ( regs, rs, base ) ) {

				out.target = machine_mask ( db, base + static_cast < uint64_t > ( immediate ) );
				out.type = ref::WRITE;
				out.referenced = true;

			}

			if ( opcode == 0x38 || opcode == 0x3C )
				machine_clear ( regs, rt );

			return true;

		default:
			return false;

	}

}

void analysis::mips_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	const mips::instruction& m = ins.body.as_mips;
	uint32_t code = m.code;
	uint32_t opcode = code >> 26;
	uint32_t rs = ( code >> 21 ) & 31;
	uint32_t rt = ( code >> 16 ) & 31;
	uint32_t rd = ( code >> 11 ) & 31;
	int64_t immediate = mips_extend ( code & 0xFFFF, 16 );
	bool six = m.release6;
	uint64_t value = 0;

	if ( m.control == mips::flow::NONE && mips_relative ( db, regs, ins, out ) )
		return;

	if ( mips_memory ( db, regs, ins, out ) )
		return;

	switch ( opcode ) {

		case 0x00:
			mips_special ( db, regs, ins, out );
			return;

		case 0x0F:

			if ( !rs )
				machine_set ( regs, rt, machine_mask ( db, static_cast < uint64_t > ( mips_extend ( ( code & 0xFFFFull ) << 16, 32 ) ) ), false );
			else if ( machine_known ( regs, rs, value ) )
				machine_set ( regs, rt, machine_mask ( db, value + static_cast < uint64_t > ( mips_extend ( ( code & 0xFFFFull ) << 16, 32 ) ) ), false );
			else
				machine_clear ( regs, rt );

			machine_point ( regs, rt, true );

			return;

		case 0x08:
		case 0x18:

			if ( six )
				break;

			[[fallthrough]];

		case 0x09:
		case 0x19:

			if ( machine_known ( regs, rs, value ) ) {

				uint64_t sum = value + static_cast < uint64_t > ( immediate );

				if ( opcode == 0x08 || opcode == 0x09 )
					sum = static_cast < uint64_t > ( mips_extend ( sum & 0xFFFFFFFFull, 32 ) );

				bool pointer = machine_pointer ( regs, rs );

				machine_set ( regs, rt, machine_mask ( db, sum ), true );
				machine_point ( regs, rt, pointer );

				if ( rs )
					machine_produced ( db, regs, rt, out );

			} else if ( !immediate )
				machine_copy ( regs, rt, rs );
			else
				machine_clear ( regs, rt );

			return;

		case 0x0C:
		case 0x0D:
		case 0x0E:

			if ( machine_known ( regs, rs, value ) ) {

				uint64_t low = code & 0xFFFF;
				bool pointer = opcode == 0x0D && machine_pointer ( regs, rs );

				machine_set ( regs, rt, opcode == 0x0D ? value | low : ( opcode == 0x0C ? value & low : value ^ low ), true );
				machine_point ( regs, rt, pointer );

				if ( opcode == 0x0D && rs )
					machine_produced ( db, regs, rt, out );

			} else if ( opcode == 0x0C )
				machine_range ( regs, rt, code & 0xFFFF );
			else
				machine_clear ( regs, rt );

			return;

		case 0x0A:
		case 0x0B:

			machine_clear ( regs, rt );

			if ( rt ) {

				regs.compare_reg = rt;
				regs.compare = static_cast < uint64_t > ( immediate );
				regs.compared = true;

			}

			return;

		case 0x04:
		case 0x05:
		case 0x14:
		case 0x15:

			if ( !rt && rs == regs.compare_reg && regs.compared && regs.compare && regs.compare < 8192 ) {

				if ( ( opcode & 1 ) == 0 )
					out.bound_fall = static_cast < uint32_t > ( regs.compare );
				else
					out.bound_taken = static_cast < uint32_t > ( regs.compare );

			}

			return;

		case 0x01:

			if ( rt & 0x10 )
				machine_clear ( regs, 31 );

			return;

		case 0x02:
			return;

		case 0x03:
			machine_clear ( regs, 31 );
			return;

		case 0x10:
		case 0x11:
		case 0x12:

			if ( rs <= 3 )
				machine_clear ( regs, rt );

			return;

		case 0x1C:
			machine_clear ( regs, rd );
			return;

		case 0x1F:
			machine_clear ( regs, rt );
			machine_clear ( regs, rd );
			return;

		case 0x36:
		case 0x3E:

			if ( six && !rs ) {

				machine_through ( regs, rt, immediate, out );

				if ( opcode == 0x3E )
					machine_clear ( regs, 31 );

			}

			return;

		default:
			break;

	}

	if ( m.control == mips::flow::NONE && m.count && m.operands [ 0 ].type == mips::kind::REG )
		machine_clear ( regs, m.operands [ 0 ].reg );

	if ( m.control == mips::flow::CALL )
		machine_clear ( regs, 31 );

}

analysis::word_kind analysis::mips_classify ( const database& db, const uint8_t* bytes, size_t room ) {

	if ( room < 4 )
		return word_kind::OTHER;

	uint32_t word = db.big ? ( static_cast < uint32_t > ( bytes [ 0 ] ) << 24 ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 8 ) | bytes [ 3 ] : static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );

	if ( !word )
		return word_kind::PAD;

	if ( word == 0x03E00008u || word == 0x03E00009u || word == 0x03E00408u )
		return word_kind::END_DELAYED;

	if ( ( word & 0xFFFF8000u ) == 0x27BD8000u || ( word & 0xFFFF8000u ) == 0x67BD8000u || ( word & 0xFFFF0000u ) == 0x3C1C0000u )
		return word_kind::OPEN;

	return word_kind::OTHER;

}
