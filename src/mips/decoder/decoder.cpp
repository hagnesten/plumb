#include "mips/decoder/decoder.h"

const char* const mips::float_conditions [ 16 ] = { "f", "un", "eq", "ueq", "olt", "ult", "ole", "ule", "sf", "ngle", "seq", "ngl", "lt", "nge", "le", "ngt" };

const char* const mips::compare_conditions [ 32 ] = {
	"af", "un", "eq", "ueq", "lt", "ult", "le", "ule", "saf", "sun", "seq", "sueq", "slt", "sult", "sle", "sule",
	nullptr, "or", "une", "ne", nullptr, nullptr, nullptr, nullptr, nullptr, "sor", "sune", "sne", nullptr, nullptr, nullptr, nullptr,
};

uint32_t mips::bits ( uint32_t code, int32_t low, int32_t width ) {

	return ( code >> low ) & ( ( 1u << width ) - 1 );

}

int64_t mips::sign_extend ( uint64_t value, int32_t width ) {

	int32_t shift = 64 - width;

	return static_cast < int64_t > ( value << shift ) >> shift;

}

void mips::set_name ( instruction& out, const char* text ) {

	int32_t i = 0;

	for ( ; text [ i ] && i < 15; i++ )
		out.name [ i ] = text [ i ];

	out.name [ i ] = 0;

}

void mips::append_name ( instruction& out, const char* text ) {

	int32_t i = 0;

	while ( out.name [ i ] )
		i++;

	for ( ; *text && i < 15; text++ )
		out.name [ i++ ] = *text;

	out.name [ i ] = 0;

}

mips::operand& mips::add ( instruction& out, kind type ) {

	operand& item = out.operands [ out.count < 5 ? out.count++ : 4 ];

	item = operand ( );
	item.type = type;

	return item;

}

mips::operand& mips::add_reg ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::REG );

	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

mips::operand& mips::add_freg ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::FREG );

	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

mips::operand& mips::add_creg ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::CREG );

	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

mips::operand& mips::add_fcc ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::FCC );

	item.reg = static_cast < uint8_t > ( number & 7 );

	return item;

}

mips::operand& mips::add_imm ( instruction& out, int64_t value ) {

	operand& item = add ( out, kind::IMM );

	item.value = value;

	return item;

}

mips::operand& mips::add_memory ( instruction& out, uint32_t base, int64_t offset ) {

	operand& item = add ( out, kind::MEM );

	item.reg = static_cast < uint8_t > ( base & 31 );
	item.value = offset;

	return item;

}

mips::operand& mips::add_index ( instruction& out, uint32_t index, uint32_t base ) {

	operand& item = add ( out, kind::INDEX );

	item.reg = static_cast < uint8_t > ( base & 31 );
	item.index = static_cast < uint8_t > ( index & 31 );

	return item;

}

mips::operand& mips::add_label ( instruction& out, uint64_t target ) {

	operand& item = add ( out, kind::LABEL );

	item.value = static_cast < int64_t > ( mask_address ( out, target ) );

	return item;

}

uint64_t mips::mask_address ( const instruction& out, uint64_t value ) {

	return out.wide ? value : value & 0xFFFFFFFFull;

}

void mips::set_control ( instruction& out, flow control, bool delay ) {

	out.control = control;
	out.delay = delay;

}

void mips::add_branch ( instruction& out, int64_t offset, flow control, bool delay ) {

	add_label ( out, out.address + 4 + static_cast < uint64_t > ( offset ) );
	set_control ( out, control, delay );

}

void mips::three ( instruction& out, const char* name, uint32_t a, uint32_t b, uint32_t c ) {

	set_name ( out, name );
	add_reg ( out, a );
	add_reg ( out, b );
	add_reg ( out, c );

}

void mips::two ( instruction& out, const char* name, uint32_t a, uint32_t b ) {

	set_name ( out, name );
	add_reg ( out, a );
	add_reg ( out, b );

}

bool mips::decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out, variant mode ) {

	out = instruction ( );
	out.address = address;
	out.wide = mode.wide;
	out.release6 = mode.release6;

	if ( !bytes || size < 4 )
		return false;

	uint32_t code = mode.big ? ( static_cast < uint32_t > ( bytes [ 0 ] ) << 24 ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 8 ) | bytes [ 3 ] : static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );

	out.code = code;

	if ( !primary ( code, out ) ) {

		out = instruction ( );
		out.address = address;
		out.code = code;
		out.wide = mode.wide;
		out.release6 = mode.release6;

		return false;

	}

	return true;

}

bool mips::primary ( uint32_t code, instruction& out ) {

	uint32_t opcode = bits ( code, 26, 6 );
	bool six = out.release6;

	switch ( opcode ) {

		case 0x00:
			return special ( code, out );

		case 0x01:
			return regimm ( code, out );

		case 0x02:
		case 0x03: {

			uint64_t target = ( ( out.address + 4 ) & ~0x0FFFFFFFull ) | ( static_cast < uint64_t > ( bits ( code, 0, 26 ) ) << 2 );

			set_name ( out, opcode == 2 ? "j" : "jal" );
			add_label ( out, target );
			set_control ( out, opcode == 2 ? flow::JUMP : flow::CALL, true );

			return true;

		}

		case 0x04:
		case 0x05:
		case 0x14:
		case 0x15:
			return branch ( code, out );

		case 0x06:
		case 0x07:
		case 0x16:
		case 0x17:
			return six && bits ( code, 16, 5 ) ? compact_branch ( code, out ) : branch ( code, out );

		case 0x08:
		case 0x18:
		case 0x32:
		case 0x3A:
		case 0x36:
		case 0x3E:

			if ( six )
				return compact_branch ( code, out );

			if ( opcode == 0x08 || opcode == 0x18 )
				return immediate ( code, out );

			return memory ( code, out );

		case 0x09:
		case 0x0A:
		case 0x0B:
		case 0x0C:
		case 0x0D:
		case 0x0E:
		case 0x0F:
		case 0x19:
			return immediate ( code, out );

		case 0x10:
			return coprocessor0 ( code, out );

		case 0x11:
			return coprocessor1 ( code, out );

		case 0x12:
			return coprocessor2 ( code, out );

		case 0x13:
			return !six && coprocessor1x ( code, out );

		case 0x1C:
			return !six && special2 ( code, out );

		case 0x1D:

			if ( six )
				return out.wide && bits ( code, 21, 5 ) && immediate ( code, out );

			set_name ( out, "jalx" );
			add_label ( out, ( ( out.address + 4 ) & ~0x0FFFFFFFull ) | ( static_cast < uint64_t > ( bits ( code, 0, 26 ) ) << 2 ) );
			set_control ( out, flow::CALL, true );

			return true;

		case 0x1F:
			return special3 ( code, out );

		case 0x3B:
			return six && pc_relative ( code, out );

		default:
			return memory ( code, out );

	}

}

bool mips::special ( uint32_t code, instruction& out ) {

	uint32_t funct = bits ( code, 0, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	uint32_t rd = bits ( code, 11, 5 );
	uint32_t sa = bits ( code, 6, 5 );
	bool six = out.release6;

	switch ( funct ) {

		case 0x00:
		case 0x02:
		case 0x03:
		case 0x04:
		case 0x06:
		case 0x07:
		case 0x14:
		case 0x16:
		case 0x17:
		case 0x38:
		case 0x3A:
		case 0x3B:
		case 0x3C:
		case 0x3E:
		case 0x3F:
			return special_shift ( code, out );

		case 0x01:

			if ( six || sa || bits ( code, 17, 1 ) )
				return false;

			set_name ( out, bits ( code, 16, 1 ) ? "movt" : "movf" );
			add_reg ( out, rd );
			add_reg ( out, rs );
			add_fcc ( out, bits ( code, 18, 3 ) );

			return true;

		case 0x05:
		case 0x15:

			if ( !six || bits ( code, 8, 3 ) || ( funct == 0x15 && !out.wide ) )
				return false;

			set_name ( out, funct == 0x05 ? "lsa" : "dlsa" );
			add_reg ( out, rd );
			add_reg ( out, rs );
			add_reg ( out, rt );
			add_imm ( out, bits ( code, 6, 2 ) + 1 );

			return true;

		case 0x08:
		case 0x09:
			return special_jump ( code, out );

		case 0x0A:
		case 0x0B:

			if ( six || sa )
				return false;

			three ( out, funct == 0x0A ? "movz" : "movn", rd, rs, rt );

			return true;

		case 0x0C:
			set_name ( out, "syscall" );

			if ( bits ( code, 6, 20 ) )
				add_imm ( out, bits ( code, 6, 20 ) );

			return true;

		case 0x0D:
			set_name ( out, "break" );

			if ( bits ( code, 6, 20 ) )
				add_imm ( out, bits ( code, 16, 10 ) );

			if ( bits ( code, 6, 10 ) )
				add_imm ( out, bits ( code, 6, 10 ) );

			out.control = flow::STOP;

			return true;

		case 0x0E:

			if ( !six )
				return false;

			set_name ( out, "sdbbp" );

			if ( bits ( code, 6, 20 ) )
				add_imm ( out, bits ( code, 6, 20 ) );

			out.control = flow::STOP;

			return true;

		case 0x0F:

			if ( bits ( code, 11, 15 ) )
				return false;

			set_name ( out, "sync" );

			if ( sa )
				add_imm ( out, sa );

			return true;

		case 0x10:
		case 0x11:
		case 0x12:
		case 0x13: {

			if ( six ) {

				static const char* const names [ 4 ] = { "clz", "clo", "dclz", "dclo" };

				if ( sa != 1 || rt || ( funct >= 0x12 && !out.wide ) )
					return false;

				two ( out, names [ funct - 0x10 ], rd, rs );

				return true;

			}

			static const char* const names [ 4 ] = { "mfhi", "mthi", "mflo", "mtlo" };
			bool move_from = funct == 0x10 || funct == 0x12;

			if ( sa || rt || ( move_from ? rs != 0 : rd != 0 ) )
				return false;

			set_name ( out, names [ funct - 0x10 ] );
			add_reg ( out, move_from ? rd : rs );

			return true;

		}

		case 0x18:
		case 0x19:
		case 0x1A:
		case 0x1B:
		case 0x1C:
		case 0x1D:
		case 0x1E:
		case 0x1F:
			return special_multiply ( code, out );

		case 0x30:
		case 0x31:
		case 0x32:
		case 0x33:
		case 0x34:
		case 0x36:
			return special_trap ( code, out );

		case 0x35:
		case 0x37:

			if ( !six || sa )
				return false;

			three ( out, funct == 0x35 ? "seleqz" : "selnez", rd, rs, rt );

			return true;

		default:
			break;

	}

	if ( sa )
		return false;

	bool wide_only = funct == 0x2C || funct == 0x2D || funct == 0x2E || funct == 0x2F;

	if ( wide_only && !out.wide )
		return false;

	switch ( funct ) {

		case 0x21:
		case 0x25:
		case 0x2D:

			if ( !rt ) {

				two ( out, "move", rd, rs );

				return true;

			}

			break;

		case 0x22:
		case 0x23:
		case 0x2E:
		case 0x2F:

			if ( !rs ) {

				static const char* const negations [ 4 ] = { "neg", "negu", "dneg", "dnegu" };

				two ( out, negations [ funct >= 0x2E ? funct - 0x2E + 2 : funct - 0x22 ], rd, rt );

				return true;

			}

			break;

		case 0x27:

			if ( !rt ) {

				two ( out, "not", rd, rs );

				return true;

			}

			break;

		default:
			break;

	}

	const char* name = nullptr;

	switch ( funct ) {

		case 0x20:
			name = "add";

			break;

		case 0x21:
			name = "addu";

			break;

		case 0x22:
			name = "sub";

			break;

		case 0x23:
			name = "subu";

			break;

		case 0x24:
			name = "and";

			break;

		case 0x25:
			name = "or";

			break;

		case 0x26:
			name = "xor";

			break;

		case 0x27:
			name = "nor";

			break;

		case 0x2A:
			name = "slt";

			break;

		case 0x2B:
			name = "sltu";

			break;

		case 0x2C:
			name = "dadd";

			break;

		case 0x2D:
			name = "daddu";

			break;

		case 0x2E:
			name = "dsub";

			break;

		case 0x2F:
			name = "dsubu";

			break;

		default:
			return false;

	}

	three ( out, name, rd, rs, rt );

	return true;

}

bool mips::special_shift ( uint32_t code, instruction& out ) {

	uint32_t funct = bits ( code, 0, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	uint32_t rd = bits ( code, 11, 5 );
	uint32_t sa = bits ( code, 6, 5 );
	bool variable = funct == 0x04 || funct == 0x06 || funct == 0x07 || funct == 0x14 || funct == 0x16 || funct == 0x17;
	bool wide_only = funct >= 0x38 || ( funct >= 0x14 && funct <= 0x17 );
	const char* name = nullptr;

	if ( wide_only && !out.wide )
		return false;

	if ( variable ) {

		switch ( funct ) {

			case 0x04:
				name = sa ? nullptr : "sllv";

				break;

			case 0x06:
				name = sa == 0 ? "srlv" : ( sa == 1 ? "rotrv" : nullptr );

				break;

			case 0x07:
				name = sa ? nullptr : "srav";

				break;

			case 0x14:
				name = sa ? nullptr : "dsllv";

				break;

			case 0x16:
				name = sa == 0 ? "dsrlv" : ( sa == 1 ? "drotrv" : nullptr );

				break;

			default:
				name = sa ? nullptr : "dsrav";

				break;

		}

		if ( !name )
			return false;

		three ( out, name, rd, rt, rs );

		return true;

	}

	if ( funct == 0x00 && !rs && !rd && !rt ) {

		switch ( sa ) {

			case 0:
				set_name ( out, "nop" );

				return true;

			case 1:
				set_name ( out, "ssnop" );

				return true;

			case 3:
				set_name ( out, "ehb" );

				return true;

			case 5:
				set_name ( out, "pause" );

				return true;

			default:
				break;

		}

	}

	switch ( funct ) {

		case 0x00:
			name = rs ? nullptr : "sll";

			break;

		case 0x02:
			name = rs == 0 ? "srl" : ( rs == 1 ? "rotr" : nullptr );

			break;

		case 0x03:
			name = rs ? nullptr : "sra";

			break;

		case 0x38:
			name = rs ? nullptr : "dsll";

			break;

		case 0x3A:
			name = rs == 0 ? "dsrl" : ( rs == 1 ? "drotr" : nullptr );

			break;

		case 0x3B:
			name = rs ? nullptr : "dsra";

			break;

		case 0x3C:
			name = rs ? nullptr : "dsll32";

			break;

		case 0x3E:
			name = rs == 0 ? "dsrl32" : ( rs == 1 ? "drotr32" : nullptr );

			break;

		default:
			name = rs ? nullptr : "dsra32";

			break;

	}

	if ( !name )
		return false;

	set_name ( out, name );
	add_reg ( out, rd );
	add_reg ( out, rt );
	add_imm ( out, sa );

	return true;

}

bool mips::special_jump ( uint32_t code, instruction& out ) {

	uint32_t funct = bits ( code, 0, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rd = bits ( code, 11, 5 );
	bool hazard = bits ( code, 10, 1 ) != 0;

	if ( bits ( code, 16, 5 ) || bits ( code, 6, 4 ) )
		return false;

	if ( funct == 0x08 ) {

		if ( out.release6 || rd )
			return false;

		rd = 0;

	}

	if ( !rd ) {

		set_name ( out, hazard ? "jr.hb" : "jr" );
		add_reg ( out, rs );
		set_control ( out, rs == 31 ? flow::RETURN : flow::JUMP, true );

		return true;

	}

	set_name ( out, hazard ? "jalr.hb" : "jalr" );

	if ( rd != 31 )
		add_reg ( out, rd );

	add_reg ( out, rs );
	set_control ( out, flow::CALL, true );

	return true;

}

bool mips::special_multiply ( uint32_t code, instruction& out ) {

	uint32_t funct = bits ( code, 0, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	uint32_t rd = bits ( code, 11, 5 );
	uint32_t sa = bits ( code, 6, 5 );
	uint32_t slot = funct - 0x18;

	if ( slot >= 4 && !out.wide )
		return false;

	if ( out.release6 ) {

		static const char* const low [ 8 ] = { "mul", "mulu", "div", "divu", "dmul", "dmulu", "ddiv", "ddivu" };
		static const char* const high [ 8 ] = { "muh", "muhu", "mod", "modu", "dmuh", "dmuhu", "dmod", "dmodu" };

		if ( sa != 2 && sa != 3 )
			return false;

		three ( out, sa == 2 ? low [ slot ] : high [ slot ], rd, rs, rt );

		return true;

	}

	static const char* const names [ 8 ] = { "mult", "multu", "div", "divu", "dmult", "dmultu", "ddiv", "ddivu" };

	if ( sa || rd )
		return false;

	set_name ( out, names [ slot ] );

	if ( slot == 2 || slot == 3 || slot == 6 || slot == 7 )
		add_reg ( out, 0 );

	add_reg ( out, rs );
	add_reg ( out, rt );

	return true;

}

bool mips::special_trap ( uint32_t code, instruction& out ) {

	static const char* const names [ 7 ] = { "tge", "tgeu", "tlt", "tltu", "teq", nullptr, "tne" };
	uint32_t funct = bits ( code, 0, 6 );

	if ( !names [ funct - 0x30 ] )
		return false;

	two ( out, names [ funct - 0x30 ], bits ( code, 21, 5 ), bits ( code, 16, 5 ) );

	if ( bits ( code, 6, 10 ) )
		add_imm ( out, bits ( code, 6, 10 ) );

	return true;

}

bool mips::regimm ( uint32_t code, instruction& out ) {

	uint32_t rs = bits ( code, 21, 5 );
	uint32_t select = bits ( code, 16, 5 );
	int64_t offset = sign_extend ( bits ( code, 0, 16 ), 16 ) * 4;
	int64_t value = sign_extend ( bits ( code, 0, 16 ), 16 );
	bool six = out.release6;

	switch ( select ) {

		case 0x00:
		case 0x01:
			set_name ( out, select ? "bgez" : "bltz" );
			add_reg ( out, rs );
			add_branch ( out, offset, flow::BRANCH, true );

			return true;

		case 0x02:
		case 0x03:

			if ( six )
				return false;

			set_name ( out, select == 3 ? "bgezl" : "bltzl" );
			add_reg ( out, rs );
			add_branch ( out, offset, flow::BRANCH, true );
			out.likely = true;

			return true;

		case 0x08:
		case 0x09:
		case 0x0A:
		case 0x0B:
		case 0x0C:
		case 0x0E: {

			static const char* const names [ 7 ] = { "tgei", "tgeiu", "tlti", "tltiu", "teqi", nullptr, "tnei" };

			if ( six )
				return false;

			set_name ( out, names [ select - 0x08 ] );
			add_reg ( out, rs );
			add_imm ( out, value );

			return true;

		}

		case 0x10:

			if ( !rs ) {

				set_name ( out, six ? "nal" : "bltzal" );

				if ( !six ) {

					add_reg ( out, rs );
					add_branch ( out, offset, flow::NONE, true );

					return true;

				}

				set_control ( out, flow::NONE, true );

				return true;

			}

			if ( six )
				return false;

			set_name ( out, "bltzal" );
			add_reg ( out, rs );
			add_branch ( out, offset, flow::CALL, true );

			return true;

		case 0x11:

			if ( !rs ) {

				set_name ( out, "bal" );
				add_branch ( out, offset, flow::CALL, true );

				return true;

			}

			if ( six )
				return false;

			set_name ( out, "bgezal" );
			add_reg ( out, rs );
			add_branch ( out, offset, flow::CALL, true );

			return true;

		case 0x12:
		case 0x13:

			if ( six )
				return false;

			set_name ( out, select == 0x13 ? "bgezall" : "bltzall" );
			add_reg ( out, rs );
			add_branch ( out, offset, flow::CALL, true );
			out.likely = true;

			return true;

		case 0x06:
		case 0x1E:

			if ( !six || !out.wide )
				return false;

			set_name ( out, select == 0x06 ? "dahi" : "dati" );
			add_reg ( out, rs );
			add_reg ( out, rs );
			add_imm ( out, bits ( code, 0, 16 ) );

			return true;

		case 0x1F:
			set_name ( out, "synci" );
			add_memory ( out, rs, value );

			return true;

		default:
			return false;

	}

}

bool mips::special2 ( uint32_t code, instruction& out ) {

	uint32_t funct = bits ( code, 0, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	uint32_t rd = bits ( code, 11, 5 );
	uint32_t sa = bits ( code, 6, 5 );

	switch ( funct ) {

		case 0x00:
		case 0x01:
		case 0x04:
		case 0x05: {

			static const char* const names [ 6 ] = { "madd", "maddu", nullptr, nullptr, "msub", "msubu" };

			if ( rd || sa )
				return false;

			two ( out, names [ funct ], rs, rt );

			return true;

		}

		case 0x02:

			if ( sa )
				return false;

			three ( out, "mul", rd, rs, rt );

			return true;

		case 0x20:
		case 0x21:
		case 0x24:
		case 0x25: {

			static const char* const names [ 6 ] = { "clz", "clo", nullptr, nullptr, "dclz", "dclo" };

			if ( sa || ( funct >= 0x24 && !out.wide ) )
				return false;

			two ( out, names [ funct - 0x20 ], rd, rs );

			return true;

		}

		case 0x3F:
			set_name ( out, "sdbbp" );

			if ( bits ( code, 6, 20 ) )
				add_imm ( out, bits ( code, 6, 20 ) );

			out.control = flow::STOP;

			return true;

		default:
			return false;

	}

}

bool mips::special3 ( uint32_t code, instruction& out ) {

	uint32_t funct = bits ( code, 0, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	uint32_t rd = bits ( code, 11, 5 );

	if ( funct <= 0x07 )
		return bit_field ( code, out );

	if ( funct == 0x20 || funct == 0x24 )
		return shuffle ( code, out );

	if ( funct == 0x3B ) {

		uint32_t select = bits ( code, 6, 5 );

		if ( rs || ( out.release6 ? select > 7 : select != 0 ) )
			return false;

		set_name ( out, "rdhwr" );
		add_reg ( out, rt );
		add_creg ( out, rd );

		if ( select )
			add_imm ( out, select );

		return true;

	}

	if ( !out.release6 || bits ( code, 6, 1 ) )
		return false;

	int64_t offset = sign_extend ( bits ( code, 7, 9 ), 9 );

	switch ( funct ) {

		case 0x36:
		case 0x26:
			set_name ( out, funct == 0x36 ? "ll" : "sc" );
			add_reg ( out, rt );
			add_memory ( out, rs, offset );

			return true;

		case 0x37:
		case 0x27:

			if ( !out.wide )
				return false;

			set_name ( out, funct == 0x37 ? "lld" : "scd" );
			add_reg ( out, rt );
			add_memory ( out, rs, offset );

			return true;

		case 0x25:
		case 0x35:
			set_name ( out, funct == 0x25 ? "cache" : "pref" );
			add_imm ( out, rt );
			add_memory ( out, rs, offset );

			return true;

		default:
			return false;

	}

}

bool mips::bit_field ( uint32_t code, instruction& out ) {

	static const char* const names [ 8 ] = { "ext", "dextm", "dextu", "dext", "ins", "dinsm", "dinsu", "dins" };
	uint32_t funct = bits ( code, 0, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	uint32_t msb = bits ( code, 11, 5 );
	uint32_t lsb = bits ( code, 6, 5 );
	uint32_t position = lsb;
	int32_t size = 0;

	if ( funct != 0 && funct != 4 && !out.wide )
		return false;

	switch ( funct ) {

		case 0:
		case 3:
			size = static_cast < int32_t > ( msb ) + 1;

			break;

		case 1:
			size = static_cast < int32_t > ( msb ) + 33;

			break;

		case 2:
			position = lsb + 32;
			size = static_cast < int32_t > ( msb ) + 1;

			break;

		case 4:
		case 7:
			size = static_cast < int32_t > ( msb ) - static_cast < int32_t > ( lsb ) + 1;

			break;

		case 5:
			size = static_cast < int32_t > ( msb ) + 32 - static_cast < int32_t > ( lsb ) + 1;

			break;

		default:
			position = lsb + 32;
			size = static_cast < int32_t > ( msb ) - static_cast < int32_t > ( lsb ) + 1;

			break;

	}

	if ( size <= 0 )
		return false;

	set_name ( out, names [ funct ] );
	add_reg ( out, rt );
	add_reg ( out, rs );
	add_imm ( out, position );
	add_imm ( out, size );

	return true;

}

bool mips::shuffle ( uint32_t code, instruction& out ) {

	uint32_t funct = bits ( code, 0, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	uint32_t rd = bits ( code, 11, 5 );
	uint32_t sa = bits ( code, 6, 5 );
	const char* name = nullptr;

	if ( funct == 0x24 && !out.wide )
		return false;

	if ( out.release6 && funct == 0x20 && ( sa & 0x1C ) == 0x08 ) {

		set_name ( out, "align" );
		add_reg ( out, rd );
		add_reg ( out, rs );
		add_reg ( out, rt );
		add_imm ( out, sa & 3 );

		return true;

	}

	if ( out.release6 && funct == 0x24 && ( sa & 0x18 ) == 0x08 ) {

		set_name ( out, "dalign" );
		add_reg ( out, rd );
		add_reg ( out, rs );
		add_reg ( out, rt );
		add_imm ( out, sa & 7 );

		return true;

	}

	if ( rs )
		return false;

	if ( funct == 0x20 ) {

		if ( sa == 0x02 )
			name = "wsbh";
		else if ( sa == 0x10 )
			name = "seb";
		else if ( sa == 0x18 )
			name = "seh";
		else if ( sa == 0x00 && out.release6 )
			name = "bitswap";

	} else {

		if ( sa == 0x02 )
			name = "dsbh";
		else if ( sa == 0x05 )
			name = "dshd";
		else if ( sa == 0x00 && out.release6 )
			name = "dbitswap";

	}

	if ( !name )
		return false;

	two ( out, name, rd, rt );

	return true;

}

bool mips::immediate ( uint32_t code, instruction& out ) {

	uint32_t opcode = bits ( code, 26, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	uint32_t raw = bits ( code, 0, 16 );
	int64_t value = sign_extend ( raw, 16 );

	switch ( opcode ) {

		case 0x08:
			set_name ( out, "addi" );

			break;

		case 0x09:
			set_name ( out, "addiu" );

			break;

		case 0x0A:
			set_name ( out, "slti" );

			break;

		case 0x0B:
			set_name ( out, "sltiu" );

			break;

		case 0x0C:
			set_name ( out, "andi" );
			value = raw;

			break;

		case 0x0D:
			set_name ( out, "ori" );
			value = raw;

			break;

		case 0x0E:
			set_name ( out, "xori" );
			value = raw;

			break;

		case 0x0F:

			if ( rs && !out.release6 )
				return false;

			if ( rs ) {

				set_name ( out, "aui" );
				add_reg ( out, rt );
				add_reg ( out, rs );
				add_imm ( out, raw );

				return true;

			}

			set_name ( out, "lui" );
			add_reg ( out, rt );
			add_imm ( out, raw );

			return true;

		case 0x18:

			if ( !out.wide )
				return false;

			set_name ( out, "daddi" );

			break;

		case 0x19:

			if ( !out.wide )
				return false;

			set_name ( out, "daddiu" );

			break;

		case 0x1D:
			set_name ( out, "daui" );
			value = raw;

			break;

		default:
			return false;

	}

	add_reg ( out, rt );
	add_reg ( out, rs );
	add_imm ( out, value );

	return true;

}

bool mips::branch ( uint32_t code, instruction& out ) {

	uint32_t opcode = bits ( code, 26, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	int64_t offset = sign_extend ( bits ( code, 0, 16 ), 16 ) * 4;
	bool likely = opcode >= 0x14;

	if ( likely && out.release6 )
		return false;

	switch ( opcode & 3 ) {

		case 0:

			if ( !likely && !rs && !rt ) {

				set_name ( out, "b" );
				add_branch ( out, offset, flow::JUMP, true );

				return true;

			}

			if ( !likely && !rt ) {

				set_name ( out, "beqz" );
				add_reg ( out, rs );
				add_branch ( out, offset, flow::BRANCH, true );

				return true;

			}

			set_name ( out, likely ? "beql" : "beq" );
			add_reg ( out, rs );
			add_reg ( out, rt );
			add_branch ( out, offset, rs == rt ? flow::JUMP : flow::BRANCH, true );

			break;

		case 1:

			if ( !likely && !rt ) {

				set_name ( out, "bnez" );
				add_reg ( out, rs );
				add_branch ( out, offset, flow::BRANCH, true );

				return true;

			}

			set_name ( out, likely ? "bnel" : "bne" );
			add_reg ( out, rs );
			add_reg ( out, rt );
			add_branch ( out, offset, flow::BRANCH, true );

			break;

		default:

			if ( rt )
				return false;

			set_name ( out, ( opcode & 3 ) == 2 ? ( likely ? "blezl" : "blez" ) : ( likely ? "bgtzl" : "bgtz" ) );
			add_reg ( out, rs );
			add_branch ( out, offset, flow::BRANCH, true );

			break;

	}

	out.likely = likely;

	return true;

}

bool mips::compact_branch ( uint32_t code, instruction& out ) {

	uint32_t opcode = bits ( code, 26, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	int64_t offset = sign_extend ( bits ( code, 0, 16 ), 16 ) * 4;
	int64_t wide_offset = sign_extend ( bits ( code, 0, 21 ), 21 ) * 4;
	const char* name = nullptr;
	flow control = flow::BRANCH;
	bool one = false;

	switch ( opcode ) {

		case 0x06:
		case 0x07:
		case 0x16:
		case 0x17: {

			static const char* const single [ 4 ] = { "blezalc", "bgtzalc", "blezc", "bgtzc" };
			static const char* const same [ 4 ] = { "bgezalc", "bltzalc", "bgezc", "bltzc" };
			static const char* const pair [ 4 ] = { "bgeuc", "bltuc", "bgec", "bltc" };
			uint32_t slot = ( opcode & 1 ) | ( opcode >= 0x16 ? 2 : 0 );

			if ( !rt )
				return false;

			if ( !rs || rs == rt ) {

				name = !rs ? single [ slot ] : same [ slot ];
				one = true;
				control = slot < 2 ? flow::CALL : flow::BRANCH;

			} else
				name = pair [ slot ];

			break;

		}

		case 0x08:
		case 0x18:

			if ( rs >= rt )
				name = opcode == 0x08 ? "bovc" : "bnvc";
			else if ( !rs ) {

				name = opcode == 0x08 ? "beqzalc" : "bnezalc";
				one = true;
				control = flow::CALL;

			} else
				name = opcode == 0x08 ? "beqc" : "bnec";

			break;

		case 0x32:
		case 0x3A:
			set_name ( out, opcode == 0x32 ? "bc" : "balc" );
			add_branch ( out, sign_extend ( bits ( code, 0, 26 ), 26 ) * 4, opcode == 0x32 ? flow::JUMP : flow::CALL, false );

			return true;

		case 0x36:
		case 0x3E: {

			if ( rs ) {

				set_name ( out, opcode == 0x36 ? "beqzc" : "bnezc" );
				add_reg ( out, rs );
				add_branch ( out, wide_offset, flow::BRANCH, false );

				return true;

			}

			int64_t value = sign_extend ( bits ( code, 0, 16 ), 16 );

			set_name ( out, opcode == 0x36 ? "jic" : "jialc" );
			add_reg ( out, rt );
			add_imm ( out, value );
			set_control ( out, opcode == 0x3E ? flow::CALL : ( rt == 31 && !value ? flow::RETURN : flow::JUMP ), false );

			return true;

		}

		default:
			return false;

	}

	set_name ( out, name );

	if ( !one )
		add_reg ( out, rs );

	add_reg ( out, rt );
	add_branch ( out, offset, control, false );

	return true;

}

bool mips::pc_relative ( uint32_t code, instruction& out ) {

	uint32_t rs = bits ( code, 21, 5 );

	switch ( bits ( code, 19, 2 ) ) {

		case 0:
			set_name ( out, "addiupc" );
			add_reg ( out, rs );
			add_imm ( out, sign_extend ( bits ( code, 0, 19 ), 19 ) * 4 );

			return true;

		case 1:
			set_name ( out, "lwpc" );
			add_reg ( out, rs );
			add_imm ( out, sign_extend ( bits ( code, 0, 19 ), 19 ) * 4 );

			return true;

		case 2:

			if ( !out.wide )
				return false;

			set_name ( out, "lwupc" );
			add_reg ( out, rs );
			add_imm ( out, sign_extend ( bits ( code, 0, 19 ), 19 ) * 4 );

			return true;

		default:
			break;

	}

	if ( bits ( code, 18, 3 ) == 6 ) {

		if ( !out.wide )
			return false;

		set_name ( out, "ldpc" );
		add_reg ( out, rs );
		add_imm ( out, sign_extend ( bits ( code, 0, 18 ), 18 ) * 8 );

		return true;

	}

	switch ( bits ( code, 16, 5 ) ) {

		case 0x1E:
			set_name ( out, "auipc" );

			break;

		case 0x1F:
			set_name ( out, "aluipc" );

			break;

		default:
			return false;

	}

	add_reg ( out, rs );
	add_imm ( out, bits ( code, 0, 16 ) );

	return true;

}

bool mips::memory ( uint32_t code, instruction& out ) {

	uint32_t opcode = bits ( code, 26, 6 );
	uint32_t base = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	int64_t offset = sign_extend ( bits ( code, 0, 16 ), 16 );
	bool six = out.release6;
	bool wide = out.wide;
	const char* name = nullptr;
	kind target = kind::REG;

	switch ( opcode ) {

		case 0x20:
			name = "lb";

			break;

		case 0x21:
			name = "lh";

			break;

		case 0x22:
			name = six ? nullptr : "lwl";

			break;

		case 0x23:
			name = "lw";

			break;

		case 0x24:
			name = "lbu";

			break;

		case 0x25:
			name = "lhu";

			break;

		case 0x26:
			name = six ? nullptr : "lwr";

			break;

		case 0x27:
			name = wide ? "lwu" : nullptr;

			break;

		case 0x28:
			name = "sb";

			break;

		case 0x29:
			name = "sh";

			break;

		case 0x2A:
			name = six ? nullptr : "swl";

			break;

		case 0x2B:
			name = "sw";

			break;

		case 0x2C:
			name = wide && !six ? "sdl" : nullptr;

			break;

		case 0x2D:
			name = wide && !six ? "sdr" : nullptr;

			break;

		case 0x2E:
			name = six ? nullptr : "swr";

			break;

		case 0x2F:
		case 0x33:

			if ( six )
				return false;

			set_name ( out, opcode == 0x2F ? "cache" : "pref" );
			add_imm ( out, rt );
			add_memory ( out, base, offset );

			return true;

		case 0x30:
			name = six ? nullptr : "ll";

			break;

		case 0x31:
			name = "lwc1";
			target = kind::FREG;

			break;

		case 0x32:
			name = "lwc2";
			target = kind::CREG;

			break;

		case 0x34:
			name = wide && !six ? "lld" : nullptr;

			break;

		case 0x35:
			name = "ldc1";
			target = kind::FREG;

			break;

		case 0x36:
			name = "ldc2";
			target = kind::CREG;

			break;

		case 0x37:
			name = wide ? "ld" : nullptr;

			break;

		case 0x38:
			name = six ? nullptr : "sc";

			break;

		case 0x39:
			name = "swc1";
			target = kind::FREG;

			break;

		case 0x3A:
			name = "swc2";
			target = kind::CREG;

			break;

		case 0x3C:
			name = wide && !six ? "scd" : nullptr;

			break;

		case 0x3D:
			name = "sdc1";
			target = kind::FREG;

			break;

		case 0x3E:
			name = "sdc2";
			target = kind::CREG;

			break;

		case 0x3F:
			name = wide ? "sd" : nullptr;

			break;

		case 0x1A:
			name = wide && !six ? "ldl" : nullptr;

			break;

		case 0x1B:
			name = wide && !six ? "ldr" : nullptr;

			break;

		default:
			return false;

	}

	if ( !name )
		return false;

	set_name ( out, name );

	if ( target == kind::FREG )
		add_freg ( out, rt );
	else if ( target == kind::CREG )
		add_creg ( out, rt );
	else
		add_reg ( out, rt );

	add_memory ( out, base, offset );

	return true;

}

bool mips::coprocessor0 ( uint32_t code, instruction& out ) {

	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	uint32_t rd = bits ( code, 11, 5 );

	if ( rs >= 0x10 ) {

		uint32_t funct = bits ( code, 0, 6 );
		const char* name = nullptr;

		if ( funct == 0x20 ) {

			set_name ( out, "wait" );

			if ( bits ( code, 6, 19 ) )
				add_imm ( out, bits ( code, 6, 19 ) );

			return true;

		}

		if ( bits ( code, 6, 19 ) )
			return false;

		switch ( funct ) {

			case 0x01:
				name = "tlbr";

				break;

			case 0x02:
				name = "tlbwi";

				break;

			case 0x06:
				name = "tlbwr";

				break;

			case 0x08:
				name = "tlbp";

				break;

			case 0x18:
				name = "eret";
				out.control = flow::RETURN;

				break;

			case 0x1F:
				name = "deret";
				out.control = flow::RETURN;

				break;

			default:
				return false;

		}

		set_name ( out, name );

		return true;

	}

	switch ( rs ) {

		case 0x00:
		case 0x01:
		case 0x04:
		case 0x05: {

			static const char* const names [ 6 ] = { "mfc0", "dmfc0", nullptr, nullptr, "mtc0", "dmtc0" };

			if ( bits ( code, 3, 8 ) || ( ( rs & 1 ) && !out.wide ) )
				return false;

			set_name ( out, names [ rs ] );
			add_reg ( out, rt );
			add_creg ( out, rd );
			add_imm ( out, bits ( code, 0, 3 ) );

			return true;

		}

		case 0x0A:
		case 0x0E:

			if ( bits ( code, 0, 11 ) )
				return false;

			two ( out, rs == 0x0A ? "rdpgpr" : "wrpgpr", rd, rt );

			return true;

		case 0x0B:

			if ( rd != 12 || bits ( code, 0, 5 ) || bits ( code, 6, 5 ) )
				return false;

			set_name ( out, bits ( code, 5, 1 ) ? "ei" : "di" );

			if ( rt )
				add_reg ( out, rt );

			return true;

		default:
			return false;

	}

}

bool mips::coprocessor1 ( uint32_t code, instruction& out ) {

	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	uint32_t fs = bits ( code, 11, 5 );
	bool six = out.release6;

	switch ( rs ) {

		case 0x00:
		case 0x01:
		case 0x02:
		case 0x03:
		case 0x04:
		case 0x05:
		case 0x06:
		case 0x07: {

			static const char* const names [ 8 ] = { "mfc1", "dmfc1", "cfc1", "mfhc1", "mtc1", "dmtc1", "ctc1", "mthc1" };

			if ( bits ( code, 0, 11 ) || ( ( rs == 1 || rs == 5 ) && !out.wide ) )
				return false;

			set_name ( out, names [ rs ] );
			add_reg ( out, rt );

			if ( rs == 2 || rs == 6 )
				add_creg ( out, fs );
			else
				add_freg ( out, fs );

			return true;

		}

		case 0x08: {

			static const char* const names [ 4 ] = { "bc1f", "bc1t", "bc1fl", "bc1tl" };
			uint32_t select = bits ( code, 16, 2 );
			uint32_t cc = bits ( code, 18, 3 );

			if ( six )
				return false;

			set_name ( out, names [ select ] );

			if ( cc )
				add_fcc ( out, cc );

			add_branch ( out, sign_extend ( bits ( code, 0, 16 ), 16 ) * 4, flow::BRANCH, true );
			out.likely = select >= 2;

			return true;

		}

		case 0x09:
		case 0x0D:

			if ( !six )
				return false;

			set_name ( out, rs == 0x09 ? "bc1eqz" : "bc1nez" );
			add_freg ( out, rt );
			add_branch ( out, sign_extend ( bits ( code, 0, 16 ), 16 ) * 4, flow::BRANCH, true );

			return true;

		case 0x10:
		case 0x11:
		case 0x14:
		case 0x15:
			return float_arithmetic ( code, out );

		default:
			return false;

	}

}

bool mips::float_arithmetic ( uint32_t code, instruction& out ) {

	uint32_t format = bits ( code, 21, 5 );
	uint32_t ft = bits ( code, 16, 5 );
	uint32_t fs = bits ( code, 11, 5 );
	uint32_t fd = bits ( code, 6, 5 );
	uint32_t funct = bits ( code, 0, 6 );
	bool six = out.release6;
	bool integer = format == 0x14 || format == 0x15;
	const char* suffix = format == 0x10 ? ".s" : ( format == 0x11 ? ".d" : ( format == 0x14 ? ".w" : ".l" ) );

	if ( integer ) {

		if ( six && funct < 0x20 )
			return float_release6 ( code, out );

		if ( ft || ( funct != 0x20 && funct != 0x21 ) )
			return false;

		set_name ( out, funct == 0x20 ? "cvt.s" : "cvt.d" );
		append_name ( out, suffix );
		add_freg ( out, fd );
		add_freg ( out, fs );

		return true;

	}

	if ( funct >= 0x30 ) {

		uint32_t cc = bits ( code, 8, 3 );

		if ( six || bits ( code, 6, 2 ) )
			return false;

		set_name ( out, "c." );
		append_name ( out, float_conditions [ funct & 15 ] );
		append_name ( out, suffix );

		if ( cc )
			add_fcc ( out, cc );

		add_freg ( out, fs );
		add_freg ( out, ft );

		return true;

	}

	const char* name = nullptr;
	int32_t shape = 2;

	switch ( funct ) {

		case 0x00:
			name = "add";

			break;

		case 0x01:
			name = "sub";

			break;

		case 0x02:
			name = "mul";

			break;

		case 0x03:
			name = "div";

			break;

		case 0x04:
			name = "sqrt";
			shape = 1;

			break;

		case 0x05:
			name = "abs";
			shape = 1;

			break;

		case 0x06:
			name = "mov";
			shape = 1;

			break;

		case 0x07:
			name = "neg";
			shape = 1;

			break;

		case 0x08:
			name = "round.l";
			shape = 1;

			break;

		case 0x09:
			name = "trunc.l";
			shape = 1;

			break;

		case 0x0A:
			name = "ceil.l";
			shape = 1;

			break;

		case 0x0B:
			name = "floor.l";
			shape = 1;

			break;

		case 0x0C:
			name = "round.w";
			shape = 1;

			break;

		case 0x0D:
			name = "trunc.w";
			shape = 1;

			break;

		case 0x0E:
			name = "ceil.w";
			shape = 1;

			break;

		case 0x0F:
			name = "floor.w";
			shape = 1;

			break;

		case 0x11:

			if ( six || bits ( code, 17, 1 ) )
				return false;

			set_name ( out, bits ( code, 16, 1 ) ? "movt" : "movf" );
			append_name ( out, suffix );
			add_freg ( out, fd );
			add_freg ( out, fs );
			add_fcc ( out, bits ( code, 18, 3 ) );

			return true;

		case 0x12:
		case 0x13:

			if ( six )
				return false;

			set_name ( out, funct == 0x12 ? "movz" : "movn" );
			append_name ( out, suffix );
			add_freg ( out, fd );
			add_freg ( out, fs );
			add_reg ( out, ft );

			return true;

		case 0x15:
			name = "recip";
			shape = 1;

			break;

		case 0x16:
			name = "rsqrt";
			shape = 1;

			break;

		case 0x20:

			if ( format == 0x10 )
				return false;

			name = "cvt.s";
			shape = 1;

			break;

		case 0x21:

			if ( format == 0x11 )
				return false;

			name = "cvt.d";
			shape = 1;

			break;

		case 0x24:
			name = "cvt.w";
			shape = 1;

			break;

		case 0x25:
			name = "cvt.l";
			shape = 1;

			break;

		default:

			if ( six && funct >= 0x10 && funct <= 0x1F )
				return float_release6 ( code, out );

			return false;

	}

	if ( shape == 1 && ft )
		return false;

	set_name ( out, name );
	append_name ( out, suffix );
	add_freg ( out, fd );
	add_freg ( out, fs );

	if ( shape == 2 )
		add_freg ( out, ft );

	return true;

}

bool mips::float_release6 ( uint32_t code, instruction& out ) {

	uint32_t format = bits ( code, 21, 5 );
	uint32_t ft = bits ( code, 16, 5 );
	uint32_t fs = bits ( code, 11, 5 );
	uint32_t fd = bits ( code, 6, 5 );
	uint32_t funct = bits ( code, 0, 6 );

	if ( format == 0x14 || format == 0x15 ) {

		const char* condition = compare_conditions [ funct & 31 ];

		if ( funct >= 0x20 || !condition )
			return false;

		set_name ( out, "cmp." );
		append_name ( out, condition );
		append_name ( out, format == 0x14 ? ".s" : ".d" );
		add_freg ( out, fd );
		add_freg ( out, fs );
		add_freg ( out, ft );

		return true;

	}

	const char* name = nullptr;
	bool unary = false;

	switch ( funct ) {

		case 0x10:
			name = "sel";

			break;

		case 0x14:
			name = "seleqz";

			break;

		case 0x17:
			name = "selnez";

			break;

		case 0x18:
			name = "maddf";

			break;

		case 0x19:
			name = "msubf";

			break;

		case 0x1A:
			name = "rint";
			unary = true;

			break;

		case 0x1B:
			name = "class";
			unary = true;

			break;

		case 0x1C:
			name = "min";

			break;

		case 0x1D:
			name = "mina";

			break;

		case 0x1E:
			name = "max";

			break;

		case 0x1F:
			name = "maxa";

			break;

		default:
			return false;

	}

	if ( unary && ft )
		return false;

	set_name ( out, name );
	append_name ( out, format == 0x10 ? ".s" : ".d" );
	add_freg ( out, fd );
	add_freg ( out, fs );

	if ( !unary )
		add_freg ( out, ft );

	return true;

}

bool mips::coprocessor1x ( uint32_t code, instruction& out ) {

	uint32_t base = bits ( code, 21, 5 );
	uint32_t index = bits ( code, 16, 5 );
	uint32_t fs = bits ( code, 11, 5 );
	uint32_t fd = bits ( code, 6, 5 );
	uint32_t funct = bits ( code, 0, 6 );

	switch ( funct ) {

		case 0x00:
		case 0x01:
		case 0x05: {

			if ( fs )
				return false;

			set_name ( out, funct == 0x00 ? "lwxc1" : ( funct == 0x01 ? "ldxc1" : "luxc1" ) );
			add_freg ( out, fd );
			add_index ( out, index, base );

			return true;

		}

		case 0x08:
		case 0x09:
		case 0x0D:

			if ( fd )
				return false;

			set_name ( out, funct == 0x08 ? "swxc1" : ( funct == 0x09 ? "sdxc1" : "suxc1" ) );
			add_freg ( out, fs );
			add_index ( out, index, base );

			return true;

		case 0x0F:

			if ( fd )
				return false;

			set_name ( out, "prefx" );
			add_imm ( out, fs );
			add_index ( out, index, base );

			return true;

		default:
			break;

	}

	static const char* const names [ 4 ] = { "madd", "msub", "nmadd", "nmsub" };
	uint32_t group = funct >> 3;
	uint32_t format = funct & 7;

	if ( group < 4 || group > 7 || format > 1 )
		return false;

	set_name ( out, names [ group - 4 ] );
	append_name ( out, format ? ".d" : ".s" );
	add_freg ( out, fd );
	add_freg ( out, base );
	add_freg ( out, fs );
	add_freg ( out, index );

	return true;

}

bool mips::coprocessor2 ( uint32_t code, instruction& out ) {

	uint32_t rs = bits ( code, 21, 5 );
	uint32_t rt = bits ( code, 16, 5 );
	uint32_t rd = bits ( code, 11, 5 );
	bool six = out.release6;

	switch ( rs ) {

		case 0x00:
		case 0x01:
		case 0x04:
		case 0x05: {

			static const char* const names [ 6 ] = { "mfc2", "dmfc2", nullptr, nullptr, "mtc2", "dmtc2" };

			if ( bits ( code, 3, 8 ) || ( ( rs & 1 ) && !out.wide ) )
				return false;

			set_name ( out, names [ rs ] );
			add_reg ( out, rt );
			add_creg ( out, rd );
			add_imm ( out, bits ( code, 0, 3 ) );

			return true;

		}

		case 0x02:
		case 0x06:

			if ( bits ( code, 0, 11 ) )
				return false;

			set_name ( out, rs == 0x02 ? "cfc2" : "ctc2" );
			add_reg ( out, rt );
			add_creg ( out, rd );

			return true;

		case 0x08: {

			static const char* const names [ 4 ] = { "bc2f", "bc2t", "bc2fl", "bc2tl" };

			if ( six )
				return false;

			set_name ( out, names [ bits ( code, 16, 2 ) ] );

			if ( bits ( code, 18, 3 ) )
				add_imm ( out, bits ( code, 18, 3 ) );

			add_branch ( out, sign_extend ( bits ( code, 0, 16 ), 16 ) * 4, flow::BRANCH, true );
			out.likely = bits ( code, 17, 1 ) != 0;

			return true;

		}

		case 0x09:
		case 0x0D:

			if ( !six )
				return false;

			set_name ( out, rs == 0x09 ? "bc2eqz" : "bc2nez" );
			add_creg ( out, rt );
			add_branch ( out, sign_extend ( bits ( code, 0, 16 ), 16 ) * 4, flow::BRANCH, true );

			return true;

		case 0x0A:
		case 0x0B:
		case 0x0E:
		case 0x0F: {

			static const char* const names [ 6 ] = { "lwc2", "swc2", nullptr, nullptr, "ldc2", "sdc2" };

			if ( !six )
				return false;

			set_name ( out, names [ rs - 0x0A ] );
			add_creg ( out, rt );
			add_memory ( out, rd, sign_extend ( bits ( code, 0, 11 ), 11 ) );

			return true;

		}

		default:
			return false;

	}

}
