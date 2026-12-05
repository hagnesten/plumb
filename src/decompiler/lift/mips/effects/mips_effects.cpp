#include "decompiler/lift/mips/effects/mips_effects.h"

decompiler::mips_fields decompiler::mips_split ( const mips::instruction& ins ) {

	mips_fields f;
	uint32_t code = ins.code;

	f.opcode = code >> 26;
	f.rs = ( code >> 21 ) & 31;
	f.rt = ( code >> 16 ) & 31;
	f.rd = ( code >> 11 ) & 31;
	f.shamt = ( code >> 6 ) & 31;
	f.funct = code & 63;
	f.imm = static_cast < int64_t > ( static_cast < int16_t > ( code & 0xFFFF ) );
	f.uimm = code & 0xFFFF;

	return f;

}

uint64_t decompiler::mips_gpr_bit ( uint32_t reg ) {

	return reg && reg < 32 ? 1ull << reg : 0;

}

uint64_t decompiler::mips_fpr_bit ( uint32_t reg ) {

	return reg < 32 ? 1ull << ( 32 + reg ) : 0;

}

bool decompiler::mips_is_call ( const mips::instruction& ins ) {

	return ins.control == mips::flow::CALL;

}

bool decompiler::mips_is_return ( const mips::instruction& ins ) {

	mips_fields f = mips_split ( ins );

	return f.opcode == 0 && f.funct == 8 && f.rs == 31;

}

bool decompiler::mips_is_branch ( const mips::instruction& ins ) {

	return ins.control == mips::flow::BRANCH;

}

bool decompiler::mips_is_jump ( const mips::instruction& ins ) {

	return ins.control == mips::flow::JUMP || ins.control == mips::flow::RETURN;

}

void decompiler::mips_effects ( const mips::instruction& ins, uint64_t& use, uint64_t& def ) {

	mips_fields f = mips_split ( ins );

	use = 0;
	def = 0;

	switch ( f.opcode ) {

		case 0:

			switch ( f.funct ) {

				case 8:
					use = mips_gpr_bit ( f.rs );
					break;

				case 9:
					use = mips_gpr_bit ( f.rs );
					def = mips_gpr_bit ( f.rd );
					break;

				case 12:
					use = 0xFFull | ( 1ull << 2 );
					def = ( 1ull << 2 ) | ( 1ull << 7 );
					break;

				case 13:
				case 15:
					break;

				case 16:
				case 18:
					def = mips_gpr_bit ( f.rd );
					break;

				case 17:
				case 19:
					use = mips_gpr_bit ( f.rs );
					break;

				case 24:
				case 25:
				case 26:
				case 27:
				case 28:
				case 29:
				case 30:
				case 31:
					use = mips_gpr_bit ( f.rs ) | mips_gpr_bit ( f.rt );
					break;

				case 10:
				case 11:
					use = mips_gpr_bit ( f.rs ) | mips_gpr_bit ( f.rt ) | mips_gpr_bit ( f.rd );
					def = mips_gpr_bit ( f.rd );
					break;

				default:
					use = mips_gpr_bit ( f.rs ) | mips_gpr_bit ( f.rt );
					def = mips_gpr_bit ( f.rd );
					break;

			}

			break;

		case 1:
			use = mips_gpr_bit ( f.rs );
			def = f.rt >= 16 && f.rt <= 19 ? 1ull << 31 : 0;
			break;

		case 2:
			break;

		case 3:
			def = 1ull << 31;
			break;

		case 4:
		case 5:
		case 6:
		case 7:
		case 20:
		case 21:
		case 22:
		case 23:
			use = mips_gpr_bit ( f.rs ) | mips_gpr_bit ( f.rt );
			break;

		case 15:
			def = mips_gpr_bit ( f.rt );
			break;

		case 17:

			if ( f.rs == 0 || f.rs == 1 || f.rs == 2 ) {

				use = mips_fpr_bit ( f.rd );
				def = mips_gpr_bit ( f.rt );

			} else if ( f.rs == 4 || f.rs == 5 || f.rs == 6 ) {

				use = mips_gpr_bit ( f.rt );
				def = mips_fpr_bit ( f.rd );

			} else if ( f.rs != 8 ) {

				bool binary = f.funct < 4 || f.funct >= 48;

				use = mips_fpr_bit ( f.rd ) | ( binary ? mips_fpr_bit ( f.rt ) : 0 );
				def = f.funct >= 48 ? 0 : mips_fpr_bit ( f.shamt );

			}

			break;

		case 28:

			if ( f.funct == 2 ) {

				use = mips_gpr_bit ( f.rs ) | mips_gpr_bit ( f.rt );
				def = mips_gpr_bit ( f.rd );

			} else if ( f.funct == 32 || f.funct == 33 || f.funct == 36 || f.funct == 37 ) {

				use = mips_gpr_bit ( f.rs );
				def = mips_gpr_bit ( f.rd );

			} else
				use = mips_gpr_bit ( f.rs ) | mips_gpr_bit ( f.rt );

			break;

		case 31:

			if ( f.funct == 59 )
				def = mips_gpr_bit ( f.rt );
			else if ( f.funct == 32 ) {

				use = mips_gpr_bit ( f.rt );
				def = mips_gpr_bit ( f.rd );

			} else if ( f.funct == 4 || f.funct == 7 || f.funct == 5 || f.funct == 6 ) {

				use = mips_gpr_bit ( f.rs ) | mips_gpr_bit ( f.rt );
				def = mips_gpr_bit ( f.rt );

			} else {

				use = mips_gpr_bit ( f.rs );
				def = mips_gpr_bit ( f.rt );

			}

			break;

		case 40:
		case 41:
		case 42:
		case 43:
		case 44:
		case 45:
		case 46:
		case 63:
			use = mips_gpr_bit ( f.rs ) | mips_gpr_bit ( f.rt );
			break;

		case 56:
		case 60:
			use = mips_gpr_bit ( f.rs ) | mips_gpr_bit ( f.rt );
			def = mips_gpr_bit ( f.rt );
			break;

		case 49:
		case 53:
			use = mips_gpr_bit ( f.rs );
			def = mips_fpr_bit ( f.rt );
			break;

		case 57:
		case 61:
			use = mips_gpr_bit ( f.rs ) | mips_fpr_bit ( f.rt );
			break;

		case 34:
		case 38:
		case 26:
		case 27:
			use = mips_gpr_bit ( f.rs ) | mips_gpr_bit ( f.rt );
			def = mips_gpr_bit ( f.rt );
			break;

		default:
			use = mips_gpr_bit ( f.rs );
			def = mips_gpr_bit ( f.rt );
			break;

	}

}