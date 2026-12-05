#include "decompiler/lift/riscv/effects/riscv_effects.h"

decompiler::rv_fields decompiler::riscv_fields ( const riscv::instruction& ins ) {

	rv_fields f;
	uint32_t code = ins.base;

	f.opcode = code & 0x7F;
	f.rd = ( code >> 7 ) & 31;
	f.funct3 = ( code >> 12 ) & 7;
	f.rs1 = ( code >> 15 ) & 31;
	f.rs2 = ( code >> 20 ) & 31;
	f.rs3 = ( code >> 27 ) & 31;
	f.funct7 = code >> 25;
	f.imm_i = static_cast < int64_t > ( static_cast < int32_t > ( code ) >> 20 );
	f.imm_s = static_cast < int64_t > ( ( static_cast < int32_t > ( code & 0xFE000000u ) >> 20 ) | static_cast < int32_t > ( ( code >> 7 ) & 31 ) );
	f.imm_u = static_cast < int64_t > ( static_cast < int32_t > ( code & 0xFFFFF000u ) );

	return f;

}

decompiler::rv decompiler::riscv_kind ( const riscv::instruction& ins ) {

	switch ( ins.base & 0x7F ) {

		case 0x37: return rv::LUI;
		case 0x17: return rv::AUIPC;
		case 0x6F: return rv::JAL;
		case 0x67: return rv::JALR;
		case 0x63: return rv::BRANCH;
		case 0x03: return rv::LOAD;
		case 0x23: return rv::STORE;
		case 0x13: return rv::ALU_IMM;
		case 0x1B: return rv::ALU_IMM_WORD;
		case 0x33: return rv::ALU;
		case 0x3B: return rv::ALU_WORD;
		case 0x07: return rv::FP_LOAD;
		case 0x27: return rv::FP_STORE;
		case 0x53: return rv::FP_OP;
		case 0x43:
		case 0x47:
		case 0x4B:
		case 0x4F: return rv::FP_FUSED;
		case 0x73: return rv::SYSTEM;
		case 0x0F: return rv::FENCE;
		case 0x2F: return rv::ATOMIC;
		default: return rv::OTHER;

	}

}

uint64_t decompiler::riscv_gpr_bit ( uint32_t reg ) {

	return reg && reg < 32 ? 1ull << reg : 0;

}

uint64_t decompiler::riscv_fpr_bit ( uint32_t reg ) {

	return reg < 32 ? 1ull << ( 32 + reg ) : 0;

}

bool decompiler::riscv_is_call ( const riscv::instruction& ins, rv kind ) {

	uint32_t rd = ( ins.base >> 7 ) & 31;

	return ( kind == rv::JAL || kind == rv::JALR ) && ( rd == 1 || rd == 5 );

}

bool decompiler::riscv_is_return ( const riscv::instruction& ins, rv kind ) {

	rv_fields f = riscv_fields ( ins );

	return kind == rv::JALR && f.rd == 0 && f.rs1 == 1 && f.imm_i == 0;

}

bool decompiler::riscv_fp_to_integer ( const rv_fields& f ) {

	uint32_t group = f.funct7 >> 2;

	return f.opcode == 0x53 && ( group == 0x14 || group == 0x18 || group == 0x1C );

}

bool decompiler::riscv_fp_from_integer ( const rv_fields& f ) {

	uint32_t group = f.funct7 >> 2;

	return f.opcode == 0x53 && ( group == 0x1A || group == 0x1E );

}

void decompiler::riscv_effects ( const riscv::instruction& ins, rv kind, uint64_t& use, uint64_t& def ) {

	rv_fields f = riscv_fields ( ins );

	use = 0;
	def = 0;

	switch ( kind ) {

		case rv::LUI:
		case rv::AUIPC:
			def = riscv_gpr_bit ( f.rd );
			break;

		case rv::JAL:
			def = riscv_gpr_bit ( f.rd );
			break;

		case rv::JALR:
			use = riscv_gpr_bit ( f.rs1 );
			def = riscv_gpr_bit ( f.rd );
			break;

		case rv::BRANCH:
			use = riscv_gpr_bit ( f.rs1 ) | riscv_gpr_bit ( f.rs2 );
			break;

		case rv::LOAD:
		case rv::ALU_IMM:
		case rv::ALU_IMM_WORD:
			use = riscv_gpr_bit ( f.rs1 );
			def = riscv_gpr_bit ( f.rd );
			break;

		case rv::STORE:
			use = riscv_gpr_bit ( f.rs1 ) | riscv_gpr_bit ( f.rs2 );
			break;

		case rv::ALU:
		case rv::ALU_WORD:
		case rv::ATOMIC:
			use = riscv_gpr_bit ( f.rs1 ) | riscv_gpr_bit ( f.rs2 );
			def = riscv_gpr_bit ( f.rd );
			break;

		case rv::FP_LOAD:
			use = riscv_gpr_bit ( f.rs1 );
			def = riscv_fpr_bit ( f.rd );
			break;

		case rv::FP_STORE:
			use = riscv_gpr_bit ( f.rs1 ) | riscv_fpr_bit ( f.rs2 );
			break;

		case rv::FP_OP: {

			uint32_t group = f.funct7 >> 2;
			bool unary = group == 0x0B || group == 0x08 || group == 0x18 || group == 0x1A || group == 0x1C || group == 0x1E;

			use = riscv_fp_from_integer ( f ) ? riscv_gpr_bit ( f.rs1 ) : riscv_fpr_bit ( f.rs1 );

			if ( !unary )
				use |= riscv_fpr_bit ( f.rs2 );

			def = riscv_fp_to_integer ( f ) ? riscv_gpr_bit ( f.rd ) : riscv_fpr_bit ( f.rd );

			break;

		}

		case rv::FP_FUSED:
			use = riscv_fpr_bit ( f.rs1 ) | riscv_fpr_bit ( f.rs2 ) | riscv_fpr_bit ( f.rs3 );
			def = riscv_fpr_bit ( f.rd );
			break;

		case rv::SYSTEM:

			if ( f.funct3 ) {

				use = f.funct3 < 4 ? riscv_gpr_bit ( f.rs1 ) : 0;
				def = riscv_gpr_bit ( f.rd );

			} else if ( !f.imm_i ) {

				use = 0xFFull << 10;
				def = 1ull << 10;

			}

			break;

		default:
			break;

	}

}