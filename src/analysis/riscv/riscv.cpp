#include "analysis/riscv/riscv.h"

int64_t analysis::riscv_extend ( uint64_t value, int32_t width ) {

	int32_t shift = 64 - width;

	return static_cast < int64_t > ( value << shift ) >> shift;

}

void analysis::riscv_immediate ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	uint32_t code = ins.body.as_risc.base;
	uint32_t opcode = code & 0x7F;
	uint32_t rd = ( code >> 7 ) & 31;
	uint32_t funct3 = ( code >> 12 ) & 7;
	uint32_t rs1 = ( code >> 15 ) & 31;
	int64_t immediate = riscv_extend ( code >> 20, 12 );
	bool word = opcode == 0x1B;
	uint64_t value = 0;
	bool known = machine_known ( regs, rs1, value );

	auto finish = [ & ] ( uint64_t result ) {

		if ( word )
			result = static_cast < uint64_t > ( riscv_extend ( result & 0xFFFFFFFFull, 32 ) );

		machine_set ( regs, rd, machine_mask ( db, result ), true );

	};

	switch ( funct3 ) {

		case 0:

			if ( known ) {

				bool pointer = machine_pointer ( regs, rs1 );

				finish ( value + static_cast < uint64_t > ( immediate ) );
				machine_point ( regs, rd, pointer );

				if ( rs1 )
					machine_produced ( db, regs, rd, out );

			} else if ( !immediate )
				machine_copy ( regs, rd, rs1 );
			else
				machine_clear ( regs, rd );

			break;

		case 1: {

			uint32_t amount = ( code >> 20 ) & ( word || db.xlen == 32 ? 31 : 63 );

			if ( ( code >> 26 ) != 0 ) {

				machine_clear ( regs, rd );

				break;

			}

			if ( known )
				finish ( value << amount );
			else
				machine_shifted ( db, regs, rd, rs1, amount );

			break;

		}

		case 3:

			if ( word ) {

				machine_clear ( regs, rd );

				break;

			}

			machine_clear ( regs, rd );
			regs.compare_reg = rd;
			regs.compare = static_cast < uint64_t > ( immediate );
			regs.compared = rd != 0;

			break;

		case 4:
		case 6:
		case 7:

			if ( known && !word )
				finish ( funct3 == 4 ? value ^ static_cast < uint64_t > ( immediate ) : ( funct3 == 6 ? value | static_cast < uint64_t > ( immediate ) : value & static_cast < uint64_t > ( immediate ) ) );
			else if ( funct3 == 7 && !word && immediate >= 0 )
				machine_range ( regs, rd, static_cast < uint64_t > ( immediate ) );
			else
				machine_clear ( regs, rd );

			break;

		default:
			machine_clear ( regs, rd );
			break;

	}

}

void analysis::riscv_register ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	uint32_t code = ins.body.as_risc.base;
	uint32_t opcode = code & 0x7F;
	uint32_t rd = ( code >> 7 ) & 31;
	uint32_t funct3 = ( code >> 12 ) & 7;
	uint32_t rs1 = ( code >> 15 ) & 31;
	uint32_t rs2 = ( code >> 20 ) & 31;
	uint32_t funct7 = code >> 25;
	uint64_t one = 0;
	uint64_t two = 0;
	bool first = machine_known ( regs, rs1, one );
	bool second = machine_known ( regs, rs2, two );

	if ( opcode == 0x33 && funct7 == 0 && funct3 == 0 ) {

		machine_add ( db, regs, rd, rs1, rs2, 0, out );

		return;

	}

	if ( ( opcode == 0x33 || opcode == 0x3B ) && funct7 == 0x10 && ( funct3 == 2 || funct3 == 4 || funct3 == 6 ) ) {

		machine_add ( db, regs, rd, rs2, rs1, funct3 / 2, out );

		return;

	}

	if ( opcode == 0x3B && funct7 == 0x04 && funct3 == 0 ) {

		machine_add ( db, regs, rd, rs2, rs1, 0, out );

		return;

	}

	if ( opcode == 0x33 && funct7 == 0 && funct3 == 3 ) {

		machine_clear ( regs, rd );

		if ( second && rd ) {

			regs.compare_reg = rd;
			regs.compare = two;
			regs.compared = true;

		}

		return;

	}

	if ( first && second && funct7 == 0 && ( funct3 == 0 || funct3 == 1 ) ) {

		uint64_t result = funct3 ? one << ( two & ( db.xlen == 32 || opcode == 0x3B ? 31 : 63 ) ) : one + two;

		if ( opcode == 0x3B )
			result = static_cast < uint64_t > ( riscv_extend ( result & 0xFFFFFFFFull, 32 ) );

		machine_set ( regs, rd, machine_mask ( db, result ), true );

		return;

	}

	if ( first && second && funct7 == 0x20 && funct3 == 0 ) {

		uint64_t result = one - two;

		if ( opcode == 0x3B )
			result = static_cast < uint64_t > ( riscv_extend ( result & 0xFFFFFFFFull, 32 ) );

		machine_set ( regs, rd, machine_mask ( db, result ), true );

		return;

	}

	machine_clear ( regs, rd );

}

void analysis::riscv_branch ( const machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	uint32_t code = ins.body.as_risc.base;
	uint32_t funct3 = ( code >> 12 ) & 7;
	uint32_t rs1 = ( code >> 15 ) & 31;
	uint32_t rs2 = ( code >> 20 ) & 31;
	uint64_t one = 0;
	uint64_t two = 0;
	bool first = rs1 && machine_known ( regs, rs1, one );
	bool second = rs2 && machine_known ( regs, rs2, two );

	if ( ( funct3 == 0 || funct3 == 1 ) && !rs2 && regs.compared && rs1 == regs.compare_reg && regs.compare && regs.compare < 8192 ) {

		if ( funct3 == 0 )
			out.bound_fall = static_cast < uint32_t > ( regs.compare );
		else
			out.bound_taken = static_cast < uint32_t > ( regs.compare );

		return;

	}

	if ( funct3 == 6 ) {

		if ( second && !first && two < 8192 )
			out.bound_taken = static_cast < uint32_t > ( two );
		else if ( first && !second && one < 8192 )
			out.bound_fall = static_cast < uint32_t > ( one + 1 );

	} else if ( funct3 == 7 ) {

		if ( second && !first && two < 8192 )
			out.bound_fall = static_cast < uint32_t > ( two );
		else if ( first && !second && one < 8192 )
			out.bound_taken = static_cast < uint32_t > ( one + 1 );

	}

}

void analysis::riscv_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	const riscv::instruction& r = ins.body.as_risc;
	uint32_t code = r.base;
	uint32_t opcode = code & 0x7F;
	uint32_t rd = ( code >> 7 ) & 31;
	uint32_t funct3 = ( code >> 12 ) & 7;
	uint32_t rs1 = ( code >> 15 ) & 31;
	uint32_t rs2 = ( code >> 20 ) & 31;
	uint32_t funct7 = code >> 25;
	int64_t immediate = riscv_extend ( code >> 20, 12 );
	int64_t store_offset = riscv_extend ( ( ( code >> 25 ) << 5 ) | ( ( code >> 7 ) & 31 ), 12 );
	uint64_t upper = static_cast < uint64_t > ( riscv_extend ( code & 0xFFFFF000u, 32 ) );
	uint64_t value = 0;

	switch ( opcode ) {

		case 0x37:
			machine_set ( regs, rd, machine_mask ( db, upper ), false );
			machine_point ( regs, rd, true );
			break;

		case 0x17:
			machine_set ( regs, rd, machine_mask ( db, ins.address + upper ), false );
			machine_point ( regs, rd, true );
			break;

		case 0x13:
		case 0x1B:
			riscv_immediate ( db, regs, ins, out );
			break;

		case 0x33:
		case 0x3B:
			riscv_register ( db, regs, ins, out );
			break;

		case 0x03: {

			static const uint8_t widths [ 8 ] = { 8, 16, 32, 64, 8, 16, 32, 0 };

			if ( widths [ funct3 ] )
				machine_load ( db, regs, rd, rs1, immediate, widths [ funct3 ], funct3 < 3, out );
			else
				machine_clear ( regs, rd );

			break;

		}

		case 0x07:

			if ( funct3 >= 1 && funct3 <= 4 && machine_known ( regs, rs1, value ) ) {

				out.target = machine_mask ( db, value + static_cast < uint64_t > ( immediate ) );
				out.type = ref::READ;
				out.referenced = true;

			}

			break;

		case 0x23:

			if ( funct3 <= 3 )
				machine_store ( db, regs, rs2, rs1, store_offset, 8u << funct3, out );

			break;

		case 0x27:

			if ( funct3 >= 1 && funct3 <= 4 && machine_known ( regs, rs1, value ) ) {

				out.target = machine_mask ( db, value + static_cast < uint64_t > ( store_offset ) );
				out.type = ref::WRITE;
				out.referenced = true;

			}

			break;

		case 0x63:
			riscv_branch ( regs, ins, out );
			break;

		case 0x6F:
			machine_clear ( regs, rd );
			break;

		case 0x67:

			machine_through ( regs, rs1, immediate, out );

			if ( out.landed )
				out.landing &= ~1ull;

			machine_clear ( regs, rd );

			break;

		case 0x0F:
		case 0x43:
		case 0x47:
		case 0x4B:
		case 0x4F:
			break;

		case 0x53:

			if ( ( funct7 >> 2 ) == 0x14 || ( funct7 >> 2 ) == 0x18 || ( funct7 >> 2 ) == 0x1C )
				machine_clear ( regs, rd );

			break;

		case 0x57:

			if ( funct3 == 7 || funct3 == 2 )
				machine_clear ( regs, rd );

			break;

		case 0x73:

			if ( funct3 )
				machine_clear ( regs, rd );

			break;

		default:
			machine_clear ( regs, rd );
			break;

	}

}

analysis::word_kind analysis::riscv_classify ( const uint8_t* bytes, size_t room ) {

	if ( room < 2 )
		return word_kind::OTHER;

	uint32_t half = static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 );

	if ( ( half & 3 ) != 3 ) {

		if ( half == 0x8082 )
			return word_kind::END;

		if ( half == 0x0001 || !half )
			return word_kind::PAD;

		if ( ( ( half & 0xEF83 ) == 0x6101 || ( half & 0xEF83 ) == 0x0101 ) && ( half & 0x1000 ) )
			return word_kind::OPEN;

		return word_kind::OTHER;

	}

	if ( room < 4 )
		return word_kind::OTHER;

	uint32_t word = half | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );

	if ( word == 0x00008067u )
		return word_kind::END;

	if ( word == 0x00000013u )
		return word_kind::PAD;

	if ( ( word & 0x000FFFFFu ) == 0x00010113u && ( word & 0x80000000u ) )
		return word_kind::OPEN;

	return word_kind::OTHER;

}
