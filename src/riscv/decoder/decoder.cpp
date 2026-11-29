#include "riscv/decoder/decoder.h"

const riscv::csr_alias riscv::csr_aliases [ ] = {
	{ 0x001, "frflags", "fsflags", "fsflagsi" },
	{ 0x002, "frrm", "fsrm", "fsrmi" },
	{ 0x003, "frcsr", "fscsr", nullptr },
	{ 0xC00, "rdcycle", nullptr, nullptr },
	{ 0xC01, "rdtime", nullptr, nullptr },
	{ 0xC02, "rdinstret", nullptr, nullptr },
	{ 0xC80, "rdcycleh", nullptr, nullptr },
	{ 0xC81, "rdtimeh", nullptr, nullptr },
	{ 0xC82, "rdinstreth", nullptr, nullptr },
};

const int32_t riscv::csr_alias_count = sizeof ( csr_aliases ) / sizeof ( csr_aliases [ 0 ] );

const riscv::vector_entry riscv::integer_vectors [ ] = {
	{ 0x00, "vadd", VV | VX | VI, vector_style::PLAIN },
	{ 0x02, "vsub", VV | VX, vector_style::PLAIN },
	{ 0x03, "vrsub", VX | VI, vector_style::PLAIN },
	{ 0x04, "vminu", VV | VX, vector_style::PLAIN },
	{ 0x05, "vmin", VV | VX, vector_style::PLAIN },
	{ 0x06, "vmaxu", VV | VX, vector_style::PLAIN },
	{ 0x07, "vmax", VV | VX, vector_style::PLAIN },
	{ 0x09, "vand", VV | VX | VI, vector_style::PLAIN },
	{ 0x0A, "vor", VV | VX | VI, vector_style::PLAIN },
	{ 0x0B, "vxor", VV | VX | VI, vector_style::PLAIN },
	{ 0x0C, "vrgather", VV | VX | VU, vector_style::PLAIN },
	{ 0x0E, "vslideup", VX | VU, vector_style::PLAIN },
	{ 0x0F, "vslidedown", VX | VU, vector_style::PLAIN },
	{ 0x10, "vadc", VV | VX | VI, vector_style::CARRY_IN },
	{ 0x11, "vmadc", VV | VX | VI, vector_style::CARRY_OUT },
	{ 0x12, "vsbc", VV | VX, vector_style::CARRY_IN },
	{ 0x13, "vmsbc", VV | VX, vector_style::CARRY_OUT },
	{ 0x18, "vmseq", VV | VX | VI, vector_style::PLAIN },
	{ 0x19, "vmsne", VV | VX | VI, vector_style::PLAIN },
	{ 0x1A, "vmsltu", VV | VX, vector_style::PLAIN },
	{ 0x1B, "vmslt", VV | VX, vector_style::PLAIN },
	{ 0x1C, "vmsleu", VV | VX | VI, vector_style::PLAIN },
	{ 0x1D, "vmsle", VV | VX | VI, vector_style::PLAIN },
	{ 0x1E, "vmsgtu", VX | VI, vector_style::PLAIN },
	{ 0x1F, "vmsgt", VX | VI, vector_style::PLAIN },
	{ 0x20, "vsaddu", VV | VX | VI, vector_style::PLAIN },
	{ 0x21, "vsadd", VV | VX | VI, vector_style::PLAIN },
	{ 0x22, "vssubu", VV | VX, vector_style::PLAIN },
	{ 0x23, "vssub", VV | VX, vector_style::PLAIN },
	{ 0x25, "vsll", VV | VX | VU, vector_style::PLAIN },
	{ 0x27, "vsmul", VV | VX, vector_style::PLAIN },
	{ 0x28, "vsrl", VV | VX | VU, vector_style::PLAIN },
	{ 0x29, "vsra", VV | VX | VU, vector_style::PLAIN },
	{ 0x2A, "vssrl", VV | VX | VU, vector_style::PLAIN },
	{ 0x2B, "vssra", VV | VX | VU, vector_style::PLAIN },
	{ 0x2C, "vnsrl", VV | VX | VU, vector_style::NARROW },
	{ 0x2D, "vnsra", VV | VX | VU, vector_style::NARROW },
	{ 0x2E, "vnclipu", VV | VX | VU, vector_style::NARROW },
	{ 0x2F, "vnclip", VV | VX | VU, vector_style::NARROW },
	{ 0x30, "vwredsumu", VV, vector_style::REDUCTION },
	{ 0x31, "vwredsum", VV, vector_style::REDUCTION },
};

const int32_t riscv::integer_vector_count = sizeof ( integer_vectors ) / sizeof ( integer_vectors [ 0 ] );

const riscv::vector_entry riscv::mask_vectors [ ] = {
	{ 0x00, "vredsum", VV, vector_style::REDUCTION },
	{ 0x01, "vredand", VV, vector_style::REDUCTION },
	{ 0x02, "vredor", VV, vector_style::REDUCTION },
	{ 0x03, "vredxor", VV, vector_style::REDUCTION },
	{ 0x04, "vredminu", VV, vector_style::REDUCTION },
	{ 0x05, "vredmin", VV, vector_style::REDUCTION },
	{ 0x06, "vredmaxu", VV, vector_style::REDUCTION },
	{ 0x07, "vredmax", VV, vector_style::REDUCTION },
	{ 0x08, "vaaddu", VV | VX, vector_style::PLAIN },
	{ 0x09, "vaadd", VV | VX, vector_style::PLAIN },
	{ 0x0A, "vasubu", VV | VX, vector_style::PLAIN },
	{ 0x0B, "vasub", VV | VX, vector_style::PLAIN },
	{ 0x0E, "vslide1up", VX, vector_style::PLAIN },
	{ 0x0F, "vslide1down", VX, vector_style::PLAIN },
	{ 0x18, "vmandn", VV, vector_style::LOGICAL },
	{ 0x19, "vmand", VV, vector_style::LOGICAL },
	{ 0x1A, "vmor", VV, vector_style::LOGICAL },
	{ 0x1B, "vmxor", VV, vector_style::LOGICAL },
	{ 0x1C, "vmorn", VV, vector_style::LOGICAL },
	{ 0x1D, "vmnand", VV, vector_style::LOGICAL },
	{ 0x1E, "vmnor", VV, vector_style::LOGICAL },
	{ 0x1F, "vmxnor", VV, vector_style::LOGICAL },
	{ 0x20, "vdivu", VV | VX, vector_style::PLAIN },
	{ 0x21, "vdiv", VV | VX, vector_style::PLAIN },
	{ 0x22, "vremu", VV | VX, vector_style::PLAIN },
	{ 0x23, "vrem", VV | VX, vector_style::PLAIN },
	{ 0x24, "vmulhu", VV | VX, vector_style::PLAIN },
	{ 0x25, "vmul", VV | VX, vector_style::PLAIN },
	{ 0x26, "vmulhsu", VV | VX, vector_style::PLAIN },
	{ 0x27, "vmulh", VV | VX, vector_style::PLAIN },
	{ 0x29, "vmadd", VV | VX, vector_style::ACCUMULATE },
	{ 0x2B, "vnmsub", VV | VX, vector_style::ACCUMULATE },
	{ 0x2D, "vmacc", VV | VX, vector_style::ACCUMULATE },
	{ 0x2F, "vnmsac", VV | VX, vector_style::ACCUMULATE },
	{ 0x30, "vwaddu", VV | VX, vector_style::PLAIN },
	{ 0x31, "vwadd", VV | VX, vector_style::PLAIN },
	{ 0x32, "vwsubu", VV | VX, vector_style::PLAIN },
	{ 0x33, "vwsub", VV | VX, vector_style::PLAIN },
	{ 0x34, "vwaddu", VV | VX, vector_style::WIDE },
	{ 0x35, "vwadd", VV | VX, vector_style::WIDE },
	{ 0x36, "vwsubu", VV | VX, vector_style::WIDE },
	{ 0x37, "vwsub", VV | VX, vector_style::WIDE },
	{ 0x38, "vwmulu", VV | VX, vector_style::PLAIN },
	{ 0x3A, "vwmulsu", VV | VX, vector_style::PLAIN },
	{ 0x3B, "vwmul", VV | VX, vector_style::PLAIN },
	{ 0x3C, "vwmaccu", VV | VX, vector_style::ACCUMULATE },
	{ 0x3D, "vwmacc", VV | VX, vector_style::ACCUMULATE },
	{ 0x3E, "vwmaccus", VX, vector_style::ACCUMULATE },
	{ 0x3F, "vwmaccsu", VV | VX, vector_style::ACCUMULATE },
};

const int32_t riscv::mask_vector_count = sizeof ( mask_vectors ) / sizeof ( mask_vectors [ 0 ] );

const riscv::vector_entry riscv::float_vectors [ ] = {
	{ 0x00, "vfadd", VV | VX, vector_style::PLAIN },
	{ 0x01, "vfredusum", VV, vector_style::REDUCTION },
	{ 0x02, "vfsub", VV | VX, vector_style::PLAIN },
	{ 0x03, "vfredosum", VV, vector_style::REDUCTION },
	{ 0x04, "vfmin", VV | VX, vector_style::PLAIN },
	{ 0x05, "vfredmin", VV, vector_style::REDUCTION },
	{ 0x06, "vfmax", VV | VX, vector_style::PLAIN },
	{ 0x07, "vfredmax", VV, vector_style::REDUCTION },
	{ 0x08, "vfsgnj", VV | VX, vector_style::PLAIN },
	{ 0x09, "vfsgnjn", VV | VX, vector_style::PLAIN },
	{ 0x0A, "vfsgnjx", VV | VX, vector_style::PLAIN },
	{ 0x0E, "vfslide1up", VX, vector_style::PLAIN },
	{ 0x0F, "vfslide1down", VX, vector_style::PLAIN },
	{ 0x18, "vmfeq", VV | VX, vector_style::PLAIN },
	{ 0x19, "vmfle", VV | VX, vector_style::PLAIN },
	{ 0x1B, "vmflt", VV | VX, vector_style::PLAIN },
	{ 0x1C, "vmfne", VV | VX, vector_style::PLAIN },
	{ 0x1D, "vmfgt", VX, vector_style::PLAIN },
	{ 0x1F, "vmfge", VX, vector_style::PLAIN },
	{ 0x20, "vfdiv", VV | VX, vector_style::PLAIN },
	{ 0x21, "vfrdiv", VX, vector_style::PLAIN },
	{ 0x24, "vfmul", VV | VX, vector_style::PLAIN },
	{ 0x27, "vfrsub", VX, vector_style::PLAIN },
	{ 0x28, "vfmadd", VV | VX, vector_style::ACCUMULATE },
	{ 0x29, "vfnmadd", VV | VX, vector_style::ACCUMULATE },
	{ 0x2A, "vfmsub", VV | VX, vector_style::ACCUMULATE },
	{ 0x2B, "vfnmsub", VV | VX, vector_style::ACCUMULATE },
	{ 0x2C, "vfmacc", VV | VX, vector_style::ACCUMULATE },
	{ 0x2D, "vfnmacc", VV | VX, vector_style::ACCUMULATE },
	{ 0x2E, "vfmsac", VV | VX, vector_style::ACCUMULATE },
	{ 0x2F, "vfnmsac", VV | VX, vector_style::ACCUMULATE },
	{ 0x30, "vfwadd", VV | VX, vector_style::PLAIN },
	{ 0x31, "vfwredusum", VV, vector_style::REDUCTION },
	{ 0x32, "vfwsub", VV | VX, vector_style::PLAIN },
	{ 0x33, "vfwredosum", VV, vector_style::REDUCTION },
	{ 0x34, "vfwadd", VV | VX, vector_style::WIDE },
	{ 0x36, "vfwsub", VV | VX, vector_style::WIDE },
	{ 0x38, "vfwmul", VV | VX, vector_style::PLAIN },
	{ 0x3C, "vfwmacc", VV | VX, vector_style::ACCUMULATE },
	{ 0x3D, "vfwnmacc", VV | VX, vector_style::ACCUMULATE },
	{ 0x3E, "vfwmsac", VV | VX, vector_style::ACCUMULATE },
	{ 0x3F, "vfwnmsac", VV | VX, vector_style::ACCUMULATE },
};

const int32_t riscv::float_vector_count = sizeof ( float_vectors ) / sizeof ( float_vectors [ 0 ] );

uint32_t riscv::bits ( uint32_t code, int32_t low, int32_t width ) {

	return ( code >> low ) & ( ( 1u << width ) - 1 );

}

int64_t riscv::sign_extend ( uint64_t value, int32_t width ) {

	int32_t shift = 64 - width;

	return static_cast < int64_t > ( value << shift ) >> shift;

}

void riscv::set_name ( instruction& out, const char* text ) {

	int32_t i = 0;

	for ( ; text [ i ] && i < 23; i++ )
		out.name [ i ] = text [ i ];

	out.name [ i ] = 0;

}

void riscv::append_name ( instruction& out, const char* text ) {

	int32_t i = 0;

	while ( out.name [ i ] )
		i++;

	for ( ; *text && i < 23; text++ )
		out.name [ i++ ] = *text;

	out.name [ i ] = 0;

}

riscv::operand& riscv::add ( instruction& out, kind type ) {

	operand& item = out.operands [ out.count < 6 ? out.count++ : 5 ];

	item = operand ( );
	item.type = type;

	return item;

}

riscv::operand& riscv::add_reg ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::REG );

	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

riscv::operand& riscv::add_freg ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::FREG );

	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

riscv::operand& riscv::add_vreg ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::VREG );

	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

riscv::operand& riscv::add_imm ( instruction& out, int64_t value ) {

	operand& item = add ( out, kind::IMM );

	item.value = value;

	return item;

}

riscv::operand& riscv::add_label ( instruction& out, int64_t offset ) {

	operand& item = add ( out, kind::LABEL );
	uint64_t target = out.address + static_cast < uint64_t > ( offset );

	if ( out.xlen == 32 )
		target &= 0xFFFFFFFFull;

	item.value = static_cast < int64_t > ( target );

	return item;

}

riscv::operand& riscv::add_memory ( instruction& out, uint32_t base, int64_t offset ) {

	operand& item = add ( out, kind::MEM );

	item.reg = static_cast < uint8_t > ( base & 31 );
	item.value = offset;

	return item;

}

riscv::operand& riscv::add_bare ( instruction& out, uint32_t base ) {

	operand& item = add ( out, kind::MEM );

	item.reg = static_cast < uint8_t > ( base & 31 );
	item.bare = true;

	return item;

}

riscv::operand& riscv::add_csr ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::CSR );

	item.value = number & 0xFFF;

	return item;

}

riscv::operand& riscv::add_fence ( instruction& out, uint32_t set ) {

	operand& item = add ( out, kind::FENCE );

	item.value = set & 15;

	return item;

}

riscv::operand& riscv::add_round ( instruction& out, uint32_t mode ) {

	operand& item = add ( out, kind::ROUND );

	item.value = mode & 7;

	return item;

}

riscv::operand& riscv::add_text ( instruction& out, const char* text ) {

	operand& item = add ( out, kind::NAME );

	item.text = text;

	return item;

}

uint32_t riscv::encode_r ( uint32_t opcode, uint32_t rd, uint32_t funct3, uint32_t rs1, uint32_t rs2, uint32_t funct7 ) {

	return ( funct7 << 25 ) | ( rs2 << 20 ) | ( rs1 << 15 ) | ( funct3 << 12 ) | ( rd << 7 ) | opcode;

}

uint32_t riscv::encode_i ( uint32_t opcode, uint32_t rd, uint32_t funct3, uint32_t rs1, int32_t imm ) {

	return ( ( static_cast < uint32_t > ( imm ) & 0xFFF ) << 20 ) | ( rs1 << 15 ) | ( funct3 << 12 ) | ( rd << 7 ) | opcode;

}

uint32_t riscv::encode_s ( uint32_t opcode, uint32_t funct3, uint32_t rs1, uint32_t rs2, int32_t imm ) {

	uint32_t value = static_cast < uint32_t > ( imm );

	return ( ( ( value >> 5 ) & 0x7F ) << 25 ) | ( rs2 << 20 ) | ( rs1 << 15 ) | ( funct3 << 12 ) | ( ( value & 31 ) << 7 ) | opcode;

}

uint32_t riscv::encode_b ( uint32_t funct3, uint32_t rs1, uint32_t rs2, int32_t imm ) {

	uint32_t value = static_cast < uint32_t > ( imm );

	return ( ( ( value >> 12 ) & 1 ) << 31 ) | ( ( ( value >> 5 ) & 0x3F ) << 25 ) | ( rs2 << 20 ) | ( rs1 << 15 ) | ( funct3 << 12 ) | ( ( ( value >> 1 ) & 15 ) << 8 ) | ( ( ( value >> 11 ) & 1 ) << 7 ) | 0x63;

}

uint32_t riscv::encode_u ( uint32_t opcode, uint32_t rd, uint32_t imm ) {

	return ( ( imm & 0xFFFFF ) << 12 ) | ( rd << 7 ) | opcode;

}

uint32_t riscv::encode_j ( uint32_t rd, int32_t imm ) {

	uint32_t value = static_cast < uint32_t > ( imm );

	return ( ( ( value >> 20 ) & 1 ) << 31 ) | ( ( ( value >> 1 ) & 0x3FF ) << 21 ) | ( ( ( value >> 11 ) & 1 ) << 20 ) | ( ( ( value >> 12 ) & 0xFF ) << 12 ) | ( rd << 7 ) | 0x6F;

}

bool riscv::decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out, uint32_t xlen ) {

	out = instruction ( );
	out.address = address;
	out.xlen = static_cast < uint8_t > ( xlen == 32 ? 32 : 64 );
	out.length = 2;

	if ( !bytes || size < 2 )
		return false;

	uint32_t half = static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 );
	uint32_t code = half;
	bool ok = false;

	if ( ( half & 3 ) != 3 ) {

		out.code = half;

		if ( !half ) {

			set_name ( out, "unimp" );
			out.control = flow::STOP;

			return true;

		}

		uint32_t full = 0;

		ok = expand ( half, out.xlen, full ) && standard ( full, out );
		out.base = full;

	} else if ( ( half & 0x1C ) != 0x1C && size >= 4 ) {

		code = half | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );
		out.code = code;
		out.base = code;
		out.length = 4;
		ok = standard ( code, out );

	}

	if ( !ok ) {

		uint8_t length = ( half & 3 ) != 3 ? 2 : 4;

		out = instruction ( );
		out.address = address;
		out.code = code;
		out.length = length;
		out.xlen = static_cast < uint8_t > ( xlen == 32 ? 32 : 64 );

		return false;

	}

	return true;

}

bool riscv::expand ( uint32_t half, uint32_t xlen, uint32_t& code ) {

	switch ( half & 3 ) {

		case 0:
			return expand_zero ( half, xlen, code );

		case 1:
			return expand_one ( half, xlen, code );

		case 2:
			return expand_two ( half, xlen, code );

		default:
			return false;

	}

}

bool riscv::expand_zero ( uint32_t half, uint32_t xlen, uint32_t& code ) {

	uint32_t rd = bits ( half, 2, 3 ) + 8;
	uint32_t rs1 = bits ( half, 7, 3 ) + 8;
	int32_t word = static_cast < int32_t > ( ( bits ( half, 10, 3 ) << 3 ) | ( bits ( half, 6, 1 ) << 2 ) | ( bits ( half, 5, 1 ) << 6 ) );
	int32_t dword = static_cast < int32_t > ( ( bits ( half, 10, 3 ) << 3 ) | ( bits ( half, 5, 2 ) << 6 ) );

	switch ( bits ( half, 13, 3 ) ) {

		case 0: {

			int32_t imm = static_cast < int32_t > ( ( bits ( half, 11, 2 ) << 4 ) | ( bits ( half, 7, 4 ) << 6 ) | ( bits ( half, 6, 1 ) << 2 ) | ( bits ( half, 5, 1 ) << 3 ) );

			if ( !imm )
				return false;

			code = encode_i ( 0x13, rd, 0, 2, imm );

			return true;

		}

		case 1:
			code = encode_i ( 0x07, rd, 3, rs1, dword );

			return true;

		case 2:
			code = encode_i ( 0x03, rd, 2, rs1, word );

			return true;

		case 3:
			code = xlen == 32 ? encode_i ( 0x07, rd, 2, rs1, word ) : encode_i ( 0x03, rd, 3, rs1, dword );

			return true;

		case 5:
			code = encode_s ( 0x27, 3, rs1, rd, dword );

			return true;

		case 6:
			code = encode_s ( 0x23, 2, rs1, rd, word );

			return true;

		case 7:
			code = xlen == 32 ? encode_s ( 0x27, 2, rs1, rd, word ) : encode_s ( 0x23, 3, rs1, rd, dword );

			return true;

		default:
			return false;

	}

}

bool riscv::expand_one ( uint32_t half, uint32_t xlen, uint32_t& code ) {

	uint32_t rd = bits ( half, 7, 5 );
	int32_t imm = static_cast < int32_t > ( sign_extend ( ( bits ( half, 12, 1 ) << 5 ) | bits ( half, 2, 5 ), 6 ) );
	int32_t jump = static_cast < int32_t > ( sign_extend ( ( bits ( half, 12, 1 ) << 11 ) | ( bits ( half, 11, 1 ) << 4 ) | ( bits ( half, 9, 2 ) << 8 ) | ( bits ( half, 8, 1 ) << 10 ) | ( bits ( half, 7, 1 ) << 6 ) | ( bits ( half, 6, 1 ) << 7 ) | ( bits ( half, 3, 3 ) << 1 ) | ( bits ( half, 2, 1 ) << 5 ), 12 ) );

	switch ( bits ( half, 13, 3 ) ) {

		case 0:
			code = encode_i ( 0x13, rd, 0, rd, imm );

			return true;

		case 1:

			if ( xlen == 32 ) {

				code = encode_j ( 1, jump );

				return true;

			}

			if ( !rd )
				return false;

			code = encode_i ( 0x1B, rd, 0, rd, imm );

			return true;

		case 2:
			code = encode_i ( 0x13, rd, 0, 0, imm );

			return true;

		case 3: {

			if ( rd == 2 ) {

				int32_t value = static_cast < int32_t > ( sign_extend ( ( bits ( half, 12, 1 ) << 9 ) | ( bits ( half, 6, 1 ) << 4 ) | ( bits ( half, 5, 1 ) << 6 ) | ( bits ( half, 3, 2 ) << 7 ) | ( bits ( half, 2, 1 ) << 5 ), 10 ) );

				if ( !value )
					return false;

				code = encode_i ( 0x13, 2, 0, 2, value );

				return true;

			}

			if ( !imm )
				return false;

			code = encode_u ( 0x37, rd, static_cast < uint32_t > ( imm ) & 0xFFFFF );

			return true;

		}

		case 4: {

			uint32_t target = bits ( half, 7, 3 ) + 8;
			uint32_t source = bits ( half, 2, 3 ) + 8;
			int32_t shamt = static_cast < int32_t > ( ( bits ( half, 12, 1 ) << 5 ) | bits ( half, 2, 5 ) );

			switch ( bits ( half, 10, 2 ) ) {

				case 0:

					if ( xlen == 32 && bits ( half, 12, 1 ) )
						return false;

					code = encode_i ( 0x13, target, 5, target, shamt );

					return true;

				case 1:

					if ( xlen == 32 && bits ( half, 12, 1 ) )
						return false;

					code = encode_i ( 0x13, target, 5, target, 0x400 | shamt );

					return true;

				case 2:
					code = encode_i ( 0x13, target, 7, target, imm );

					return true;

				default:
					break;

			}

			if ( !bits ( half, 12, 1 ) ) {

				static const uint32_t funct3s [ 4 ] = { 0, 4, 6, 7 };
				uint32_t select = bits ( half, 5, 2 );

				code = encode_r ( 0x33, target, funct3s [ select ], target, source, select ? 0 : 0x20 );

				return true;

			}

			if ( xlen == 32 || bits ( half, 5, 2 ) > 1 )
				return false;

			code = encode_r ( 0x3B, target, 0, target, source, bits ( half, 5, 2 ) ? 0 : 0x20 );

			return true;

		}

		case 5:
			code = encode_j ( 0, jump );

			return true;

		case 6:
		case 7: {

			int32_t offset = static_cast < int32_t > ( sign_extend ( ( bits ( half, 12, 1 ) << 8 ) | ( bits ( half, 10, 2 ) << 3 ) | ( bits ( half, 5, 2 ) << 6 ) | ( bits ( half, 3, 2 ) << 1 ) | ( bits ( half, 2, 1 ) << 5 ), 9 ) );

			code = encode_b ( bits ( half, 13, 3 ) == 6 ? 0 : 1, bits ( half, 7, 3 ) + 8, 0, offset );

			return true;

		}

		default:
			return false;

	}

}

bool riscv::expand_two ( uint32_t half, uint32_t xlen, uint32_t& code ) {

	uint32_t rd = bits ( half, 7, 5 );
	uint32_t rs2 = bits ( half, 2, 5 );
	uint32_t high = bits ( half, 12, 1 );
	int32_t word = static_cast < int32_t > ( ( high << 5 ) | ( bits ( half, 4, 3 ) << 2 ) | ( bits ( half, 2, 2 ) << 6 ) );
	int32_t dword = static_cast < int32_t > ( ( high << 5 ) | ( bits ( half, 5, 2 ) << 3 ) | ( bits ( half, 2, 3 ) << 6 ) );
	int32_t store_word = static_cast < int32_t > ( ( bits ( half, 9, 4 ) << 2 ) | ( bits ( half, 7, 2 ) << 6 ) );
	int32_t store_dword = static_cast < int32_t > ( ( bits ( half, 10, 3 ) << 3 ) | ( bits ( half, 7, 3 ) << 6 ) );

	switch ( bits ( half, 13, 3 ) ) {

		case 0:

			if ( xlen == 32 && high )
				return false;

			code = encode_i ( 0x13, rd, 1, rd, static_cast < int32_t > ( ( high << 5 ) | rs2 ) );

			return true;

		case 1:
			code = encode_i ( 0x07, rd, 3, 2, dword );

			return true;

		case 2:

			if ( !rd )
				return false;

			code = encode_i ( 0x03, rd, 2, 2, word );

			return true;

		case 3:

			if ( xlen == 32 ) {

				code = encode_i ( 0x07, rd, 2, 2, word );

				return true;

			}

			if ( !rd )
				return false;

			code = encode_i ( 0x03, rd, 3, 2, dword );

			return true;

		case 4:

			if ( !high ) {

				if ( rs2 ) {

					code = encode_i ( 0x13, rd, 0, rs2, 0 );

					return true;

				}

				if ( !rd )
					return false;

				code = encode_i ( 0x67, 0, 0, rd, 0 );

				return true;

			}

			if ( !rd && !rs2 ) {

				code = 0x00100073;

				return true;

			}

			code = rs2 ? encode_r ( 0x33, rd, 0, rd, rs2, 0 ) : encode_i ( 0x67, 1, 0, rd, 0 );

			return true;

		case 5:
			code = encode_s ( 0x27, 3, 2, rs2, store_dword );

			return true;

		case 6:
			code = encode_s ( 0x23, 2, 2, rs2, store_word );

			return true;

		case 7:
			code = xlen == 32 ? encode_s ( 0x27, 2, 2, rs2, store_word ) : encode_s ( 0x23, 3, 2, rs2, store_dword );

			return true;

		default:
			return false;

	}

}

bool riscv::standard ( uint32_t code, instruction& out ) {

	switch ( code & 0x7F ) {

		case 0x37:
		case 0x17:
			return upper ( code, out );

		case 0x6F:
			return jump ( code, out );

		case 0x67:
			return jump_register ( code, out );

		case 0x63:
			return branch ( code, out );

		case 0x03:
			return load ( code, out );

		case 0x23:
			return store ( code, out );

		case 0x13:
			return immediate ( code, out );

		case 0x1B:
			return out.xlen == 64 && immediate_word ( code, out );

		case 0x33:
			return operation ( code, out );

		case 0x3B:
			return out.xlen == 64 && operation_word ( code, out );

		case 0x0F:
			return misc_memory ( code, out );

		case 0x73:
			return system ( code, out );

		case 0x2F:
			return atomic ( code, out );

		case 0x07:
			return float_load ( code, out );

		case 0x27:
			return float_store ( code, out );

		case 0x43:
		case 0x47:
		case 0x4B:
		case 0x4F:
			return fused ( code, out );

		case 0x53:
			return float_operation ( code, out );

		case 0x57:
			return vector_arithmetic ( code, out );

		default:
			return false;

	}

}

bool riscv::upper ( uint32_t code, instruction& out ) {

	set_name ( out, ( code & 0x7F ) == 0x37 ? "lui" : "auipc" );
	add_reg ( out, bits ( code, 7, 5 ) );
	add_imm ( out, bits ( code, 12, 20 ) );

	return true;

}

bool riscv::jump ( uint32_t code, instruction& out ) {

	uint32_t rd = bits ( code, 7, 5 );
	int64_t offset = sign_extend ( ( bits ( code, 31, 1 ) << 20 ) | ( bits ( code, 12, 8 ) << 12 ) | ( bits ( code, 20, 1 ) << 11 ) | ( bits ( code, 21, 10 ) << 1 ), 21 );

	if ( !rd ) {

		set_name ( out, "j" );
		out.control = flow::JUMP;

	} else {

		set_name ( out, "jal" );
		out.control = flow::CALL;

		if ( rd != 1 )
			add_reg ( out, rd );

	}

	add_label ( out, offset );

	return true;

}

bool riscv::jump_register ( uint32_t code, instruction& out ) {

	if ( bits ( code, 12, 3 ) )
		return false;

	uint32_t rd = bits ( code, 7, 5 );
	uint32_t rs1 = bits ( code, 15, 5 );
	int64_t offset = sign_extend ( code >> 20, 12 );
	bool link = rd == 1 || rd == 5;

	out.control = link ? flow::CALL : flow::JUMP;

	if ( !rd && !offset && ( rs1 == 1 || rs1 == 5 ) )
		out.control = flow::RETURN;

	if ( !rd && rs1 == 1 && !offset ) {

		set_name ( out, "ret" );

		return true;

	}

	if ( rd == 0 || rd == 1 ) {

		set_name ( out, rd ? "jalr" : "jr" );

		if ( offset )
			add_memory ( out, rs1, offset );
		else
			add_reg ( out, rs1 );

		return true;

	}

	set_name ( out, "jalr" );
	add_reg ( out, rd );
	add_memory ( out, rs1, offset );

	return true;

}

bool riscv::branch ( uint32_t code, instruction& out ) {

	static const char* const names [ 8 ] = { "beq", "bne", nullptr, nullptr, "blt", "bge", "bltu", "bgeu" };
	uint32_t funct3 = bits ( code, 12, 3 );
	uint32_t rs1 = bits ( code, 15, 5 );
	uint32_t rs2 = bits ( code, 20, 5 );
	int64_t offset = sign_extend ( ( bits ( code, 31, 1 ) << 12 ) | ( bits ( code, 7, 1 ) << 11 ) | ( bits ( code, 25, 6 ) << 5 ) | ( bits ( code, 8, 4 ) << 1 ), 13 );

	if ( !names [ funct3 ] )
		return false;

	out.control = flow::BRANCH;

	if ( funct3 <= 1 && !rs2 ) {

		set_name ( out, funct3 ? "bnez" : "beqz" );
		add_reg ( out, rs1 );

	} else if ( funct3 == 4 && !rs2 ) {

		set_name ( out, "bltz" );
		add_reg ( out, rs1 );

	} else if ( funct3 == 4 && !rs1 ) {

		set_name ( out, "bgtz" );
		add_reg ( out, rs2 );

	} else if ( funct3 == 5 && !rs2 ) {

		set_name ( out, "bgez" );
		add_reg ( out, rs1 );

	} else if ( funct3 == 5 && !rs1 ) {

		set_name ( out, "blez" );
		add_reg ( out, rs2 );

	} else {

		set_name ( out, names [ funct3 ] );
		add_reg ( out, rs1 );
		add_reg ( out, rs2 );

	}

	add_label ( out, offset );

	return true;

}

bool riscv::load ( uint32_t code, instruction& out ) {

	static const char* const names [ 8 ] = { "lb", "lh", "lw", "ld", "lbu", "lhu", "lwu", nullptr };
	uint32_t funct3 = bits ( code, 12, 3 );

	if ( !names [ funct3 ] || ( out.xlen == 32 && ( funct3 == 3 || funct3 == 6 ) ) )
		return false;

	set_name ( out, names [ funct3 ] );
	add_reg ( out, bits ( code, 7, 5 ) );
	add_memory ( out, bits ( code, 15, 5 ), sign_extend ( code >> 20, 12 ) );

	return true;

}

bool riscv::store ( uint32_t code, instruction& out ) {

	static const char* const names [ 4 ] = { "sb", "sh", "sw", "sd" };
	uint32_t funct3 = bits ( code, 12, 3 );

	if ( funct3 > 3 || ( out.xlen == 32 && funct3 == 3 ) )
		return false;

	set_name ( out, names [ funct3 ] );
	add_reg ( out, bits ( code, 20, 5 ) );
	add_memory ( out, bits ( code, 15, 5 ), sign_extend ( ( bits ( code, 25, 7 ) << 5 ) | bits ( code, 7, 5 ), 12 ) );

	return true;

}

bool riscv::immediate ( uint32_t code, instruction& out ) {

	uint32_t funct3 = bits ( code, 12, 3 );
	uint32_t rd = bits ( code, 7, 5 );
	uint32_t rs1 = bits ( code, 15, 5 );
	int64_t imm = sign_extend ( code >> 20, 12 );

	switch ( funct3 ) {

		case 0:

			if ( !rd && !rs1 && !imm ) {

				set_name ( out, "nop" );

				return true;

			}

			if ( !rs1 ) {

				set_name ( out, "li" );
				add_reg ( out, rd );
				add_imm ( out, imm );

				return true;

			}

			if ( !imm ) {

				set_name ( out, "mv" );
				add_reg ( out, rd );
				add_reg ( out, rs1 );

				return true;

			}

			set_name ( out, "addi" );

			break;

		case 2:
			set_name ( out, "slti" );

			break;

		case 3:

			if ( imm == 1 ) {

				set_name ( out, "seqz" );
				add_reg ( out, rd );
				add_reg ( out, rs1 );

				return true;

			}

			set_name ( out, "sltiu" );

			break;

		case 4:

			if ( imm == -1 ) {

				set_name ( out, "not" );
				add_reg ( out, rd );
				add_reg ( out, rs1 );

				return true;

			}

			set_name ( out, "xori" );

			break;

		case 6:
			set_name ( out, "ori" );

			break;

		case 7:
			set_name ( out, "andi" );

			break;

		default:
			return shift_immediate ( code, out );

	}

	add_reg ( out, rd );
	add_reg ( out, rs1 );
	add_imm ( out, imm );

	return true;

}

bool riscv::shift_immediate ( uint32_t code, instruction& out ) {

	uint32_t funct3 = bits ( code, 12, 3 );
	uint32_t rd = bits ( code, 7, 5 );
	uint32_t rs1 = bits ( code, 15, 5 );
	uint32_t imm = bits ( code, 20, 12 );
	uint32_t top = bits ( code, 26, 6 );
	uint32_t shamt = bits ( code, 20, 6 );
	const char* name = nullptr;
	const char* unary = nullptr;

	if ( funct3 == 1 ) {

		switch ( imm ) {

			case 0x600:
				unary = "clz";

				break;

			case 0x601:
				unary = "ctz";

				break;

			case 0x602:
				unary = "cpop";

				break;

			case 0x604:
				unary = "sext.b";

				break;

			case 0x605:
				unary = "sext.h";

				break;

			default:
				break;

		}

		switch ( top ) {

			case 0x00:
				name = "slli";

				break;

			case 0x0A:
				name = "bseti";

				break;

			case 0x12:
				name = "bclri";

				break;

			case 0x1A:
				name = "binvi";

				break;

			default:
				break;

		}

	} else {

		if ( imm == 0x287 )
			unary = "orc.b";
		else if ( imm == ( out.xlen == 64 ? 0x6B8u : 0x698u ) )
			unary = "rev8";

		switch ( top ) {

			case 0x00:
				name = "srli";

				break;

			case 0x10:
				name = "srai";

				break;

			case 0x18:
				name = "rori";

				break;

			case 0x12:
				name = "bexti";

				break;

			default:
				break;

		}

	}

	if ( unary ) {

		set_name ( out, unary );
		add_reg ( out, rd );
		add_reg ( out, rs1 );

		return true;

	}

	if ( !name || ( out.xlen == 32 && bits ( code, 25, 1 ) ) )
		return false;

	set_name ( out, name );
	add_reg ( out, rd );
	add_reg ( out, rs1 );
	add_imm ( out, shamt );

	return true;

}

bool riscv::immediate_word ( uint32_t code, instruction& out ) {

	uint32_t funct3 = bits ( code, 12, 3 );
	uint32_t rd = bits ( code, 7, 5 );
	uint32_t rs1 = bits ( code, 15, 5 );
	uint32_t imm = bits ( code, 20, 12 );
	uint32_t funct7 = bits ( code, 25, 7 );
	const char* name = nullptr;

	switch ( funct3 ) {

		case 0:
			set_name ( out, imm ? "addiw" : "sext.w" );
			add_reg ( out, rd );
			add_reg ( out, rs1 );

			if ( imm )
				add_imm ( out, sign_extend ( imm, 12 ) );

			return true;

		case 1:

			if ( imm == 0x600 || imm == 0x601 || imm == 0x602 ) {

				static const char* const unary [ 3 ] = { "clzw", "ctzw", "cpopw" };

				set_name ( out, unary [ imm - 0x600 ] );
				add_reg ( out, rd );
				add_reg ( out, rs1 );

				return true;

			}

			if ( bits ( code, 26, 6 ) == 0x02 ) {

				set_name ( out, "slli.uw" );
				add_reg ( out, rd );
				add_reg ( out, rs1 );
				add_imm ( out, bits ( code, 20, 6 ) );

				return true;

			}

			if ( funct7 == 0 )
				name = "slliw";

			break;

		case 5:

			if ( funct7 == 0 )
				name = "srliw";
			else if ( funct7 == 0x20 )
				name = "sraiw";
			else if ( funct7 == 0x30 )
				name = "roriw";

			break;

		default:
			break;

	}

	if ( !name )
		return false;

	set_name ( out, name );
	add_reg ( out, rd );
	add_reg ( out, rs1 );
	add_imm ( out, bits ( code, 20, 5 ) );

	return true;

}

bool riscv::operation ( uint32_t code, instruction& out ) {

	uint32_t funct3 = bits ( code, 12, 3 );
	uint32_t funct7 = bits ( code, 25, 7 );
	uint32_t rd = bits ( code, 7, 5 );
	uint32_t rs1 = bits ( code, 15, 5 );
	uint32_t rs2 = bits ( code, 20, 5 );
	const char* name = nullptr;

	switch ( funct7 ) {

		case 0x00: {

			static const char* const names [ 8 ] = { "add", "sll", "slt", "sltu", "xor", "srl", "or", "and" };

			name = names [ funct3 ];

			if ( funct3 == 2 && !rs2 ) {

				set_name ( out, "sltz" );
				add_reg ( out, rd );
				add_reg ( out, rs1 );

				return true;

			}

			if ( funct3 == 2 && !rs1 ) {

				set_name ( out, "sgtz" );
				add_reg ( out, rd );
				add_reg ( out, rs2 );

				return true;

			}

			if ( funct3 == 3 && !rs1 ) {

				set_name ( out, "snez" );
				add_reg ( out, rd );
				add_reg ( out, rs2 );

				return true;

			}

			break;

		}

		case 0x20: {

			static const char* const names [ 8 ] = { "sub", nullptr, nullptr, nullptr, "xnor", "sra", "orn", "andn" };

			name = names [ funct3 ];

			if ( funct3 == 0 && !rs1 ) {

				set_name ( out, "neg" );
				add_reg ( out, rd );
				add_reg ( out, rs2 );

				return true;

			}

			break;

		}

		case 0x01: {

			static const char* const names [ 8 ] = { "mul", "mulh", "mulhsu", "mulhu", "div", "divu", "rem", "remu" };

			name = names [ funct3 ];

			break;

		}

		case 0x10: {

			static const char* const names [ 8 ] = { nullptr, nullptr, "sh1add", nullptr, "sh2add", nullptr, "sh3add", nullptr };

			name = names [ funct3 ];

			break;

		}

		case 0x05: {

			static const char* const names [ 8 ] = { nullptr, "clmul", "clmulr", "clmulh", "min", "minu", "max", "maxu" };

			name = names [ funct3 ];

			break;

		}

		case 0x07: {

			static const char* const names [ 8 ] = { nullptr, nullptr, nullptr, nullptr, nullptr, "czero.eqz", nullptr, "czero.nez" };

			name = names [ funct3 ];

			break;

		}

		case 0x30:

			if ( funct3 == 1 )
				name = "rol";
			else if ( funct3 == 5 )
				name = "ror";

			break;

		case 0x24:

			if ( funct3 == 1 )
				name = "bclr";
			else if ( funct3 == 5 )
				name = "bext";

			break;

		case 0x14:

			if ( funct3 == 1 )
				name = "bset";

			break;

		case 0x34:

			if ( funct3 == 1 )
				name = "binv";

			break;

		case 0x04:

			if ( funct3 == 4 && !rs2 && out.xlen == 32 ) {

				set_name ( out, "zext.h" );
				add_reg ( out, rd );
				add_reg ( out, rs1 );

				return true;

			}

			break;

		default:
			break;

	}

	if ( !name )
		return false;

	set_name ( out, name );
	add_reg ( out, rd );
	add_reg ( out, rs1 );
	add_reg ( out, rs2 );

	return true;

}

bool riscv::operation_word ( uint32_t code, instruction& out ) {

	uint32_t funct3 = bits ( code, 12, 3 );
	uint32_t funct7 = bits ( code, 25, 7 );
	uint32_t rd = bits ( code, 7, 5 );
	uint32_t rs1 = bits ( code, 15, 5 );
	uint32_t rs2 = bits ( code, 20, 5 );
	const char* name = nullptr;

	switch ( funct7 ) {

		case 0x00: {

			static const char* const names [ 8 ] = { "addw", "sllw", nullptr, nullptr, nullptr, "srlw", nullptr, nullptr };

			name = names [ funct3 ];

			break;

		}

		case 0x20:

			if ( funct3 == 0 && !rs1 ) {

				set_name ( out, "negw" );
				add_reg ( out, rd );
				add_reg ( out, rs2 );

				return true;

			}

			if ( funct3 == 0 )
				name = "subw";
			else if ( funct3 == 5 )
				name = "sraw";

			break;

		case 0x01: {

			static const char* const names [ 8 ] = { "mulw", nullptr, nullptr, nullptr, "divw", "divuw", "remw", "remuw" };

			name = names [ funct3 ];

			break;

		}

		case 0x04:

			if ( funct3 == 0 && !rs2 ) {

				set_name ( out, "zext.w" );
				add_reg ( out, rd );
				add_reg ( out, rs1 );

				return true;

			}

			if ( funct3 == 4 && !rs2 ) {

				set_name ( out, "zext.h" );
				add_reg ( out, rd );
				add_reg ( out, rs1 );

				return true;

			}

			if ( funct3 == 0 )
				name = "add.uw";

			break;

		case 0x10: {

			static const char* const names [ 8 ] = { nullptr, nullptr, "sh1add.uw", nullptr, "sh2add.uw", nullptr, "sh3add.uw", nullptr };

			name = names [ funct3 ];

			break;

		}

		case 0x30:

			if ( funct3 == 1 )
				name = "rolw";
			else if ( funct3 == 5 )
				name = "rorw";

			break;

		default:
			break;

	}

	if ( !name )
		return false;

	set_name ( out, name );
	add_reg ( out, rd );
	add_reg ( out, rs1 );
	add_reg ( out, rs2 );

	return true;

}

bool riscv::misc_memory ( uint32_t code, instruction& out ) {

	uint32_t funct3 = bits ( code, 12, 3 );

	if ( funct3 == 2 && !bits ( code, 7, 5 ) ) {

		const char* name = nullptr;

		switch ( code >> 20 ) {

			case 0:
				name = "cbo.inval";

				break;

			case 1:
				name = "cbo.clean";

				break;

			case 2:
				name = "cbo.flush";

				break;

			case 4:
				name = "cbo.zero";

				break;

			default:
				return false;

		}

		set_name ( out, name );
		add_bare ( out, bits ( code, 15, 5 ) );

		return true;

	}

	if ( bits ( code, 7, 5 ) || bits ( code, 15, 5 ) )
		return false;

	if ( funct3 == 1 ) {

		if ( code >> 20 )
			return false;

		set_name ( out, "fence.i" );

		return true;

	}

	if ( funct3 )
		return false;

	uint32_t mode = bits ( code, 28, 4 );
	uint32_t pred = bits ( code, 24, 4 );
	uint32_t succ = bits ( code, 20, 4 );

	if ( mode == 8 && pred == 3 && succ == 3 ) {

		set_name ( out, "fence.tso" );

		return true;

	}

	if ( mode )
		return false;

	set_name ( out, "fence" );

	if ( pred == 15 && succ == 15 )
		return true;

	add_fence ( out, pred );
	add_fence ( out, succ );

	return true;

}

bool riscv::system ( uint32_t code, instruction& out ) {

	uint32_t funct3 = bits ( code, 12, 3 );

	if ( funct3 == 4 )
		return false;

	if ( funct3 )
		return csr_access ( code, out );

	switch ( code ) {

		case 0x00000073:
			set_name ( out, "ecall" );

			return true;

		case 0x00100073:
			set_name ( out, "ebreak" );
			out.control = flow::STOP;

			return true;

		case 0x10200073:
			set_name ( out, "sret" );
			out.control = flow::RETURN;

			return true;

		case 0x30200073:
			set_name ( out, "mret" );
			out.control = flow::RETURN;

			return true;

		case 0x7B200073:
			set_name ( out, "dret" );
			out.control = flow::RETURN;

			return true;

		case 0x10500073:
			set_name ( out, "wfi" );

			return true;

		default:
			break;

	}

	if ( bits ( code, 7, 5 ) )
		return false;

	uint32_t rs1 = bits ( code, 15, 5 );
	uint32_t rs2 = bits ( code, 20, 5 );

	switch ( bits ( code, 25, 7 ) ) {

		case 0x09:
			set_name ( out, "sfence.vma" );

			break;

		case 0x11:
			set_name ( out, "hfence.vvma" );

			break;

		case 0x31:
			set_name ( out, "hfence.gvma" );

			break;

		default:
			return false;

	}

	if ( rs1 || rs2 )
		add_reg ( out, rs1 );

	if ( rs2 )
		add_reg ( out, rs2 );

	return true;

}

bool riscv::csr_access ( uint32_t code, instruction& out ) {

	static const char* const names [ 8 ] = { nullptr, "csrrw", "csrrs", "csrrc", nullptr, "csrrwi", "csrrsi", "csrrci" };
	uint32_t funct3 = bits ( code, 12, 3 );
	uint32_t rd = bits ( code, 7, 5 );
	uint32_t source = bits ( code, 15, 5 );
	uint32_t csr = bits ( code, 20, 12 );
	bool immediate_form = funct3 >= 5;
	const csr_alias* alias = nullptr;

	if ( code == 0xC0001073 ) {

		set_name ( out, "unimp" );
		out.control = flow::STOP;

		return true;

	}

	for ( int32_t i = 0; i < csr_alias_count; i++ ) {

		if ( csr_aliases [ i ].number == csr && ( csr < 0xC80 || out.xlen == 32 ) )
			alias = &csr_aliases [ i ];

	}

	if ( funct3 == 2 && !source ) {

		if ( alias && alias->read ) {

			set_name ( out, alias->read );
			add_reg ( out, rd );

			return true;

		}

		set_name ( out, "csrr" );
		add_reg ( out, rd );
		add_csr ( out, csr );

		return true;

	}

	const char* write = funct3 == 1 ? ( alias ? alias->write : nullptr ) : ( funct3 == 5 ? ( alias ? alias->write_immediate : nullptr ) : nullptr );

	if ( write ) {

		set_name ( out, write );

		if ( rd )
			add_reg ( out, rd );

		if ( immediate_form )
			add_imm ( out, source );
		else
			add_reg ( out, source );

		return true;

	}

	if ( !rd ) {

		static const char* const short_names [ 8 ] = { nullptr, "csrw", "csrs", "csrc", nullptr, "csrwi", "csrsi", "csrci" };

		set_name ( out, short_names [ funct3 ] );
		add_csr ( out, csr );

		if ( immediate_form )
			add_imm ( out, source );
		else
			add_reg ( out, source );

		return true;

	}

	set_name ( out, names [ funct3 ] );
	add_reg ( out, rd );
	add_csr ( out, csr );

	if ( immediate_form )
		add_imm ( out, source );
	else
		add_reg ( out, source );

	return true;

}

bool riscv::atomic ( uint32_t code, instruction& out ) {

	uint32_t funct3 = bits ( code, 12, 3 );
	uint32_t funct5 = bits ( code, 27, 5 );
	uint32_t rd = bits ( code, 7, 5 );
	uint32_t rs1 = bits ( code, 15, 5 );
	uint32_t rs2 = bits ( code, 20, 5 );
	const char* name = nullptr;

	if ( funct3 != 2 && !( funct3 == 3 && out.xlen == 64 ) )
		return false;

	switch ( funct5 ) {

		case 0x02:
			name = "lr";

			break;

		case 0x03:
			name = "sc";

			break;

		case 0x01:
			name = "amoswap";

			break;

		case 0x00:
			name = "amoadd";

			break;

		case 0x04:
			name = "amoxor";

			break;

		case 0x0C:
			name = "amoand";

			break;

		case 0x08:
			name = "amoor";

			break;

		case 0x10:
			name = "amomin";

			break;

		case 0x14:
			name = "amomax";

			break;

		case 0x18:
			name = "amominu";

			break;

		case 0x1C:
			name = "amomaxu";

			break;

		default:
			return false;

	}

	if ( funct5 == 0x02 && rs2 )
		return false;

	set_name ( out, name );
	append_name ( out, funct3 == 2 ? ".w" : ".d" );

	if ( bits ( code, 26, 1 ) )
		append_name ( out, bits ( code, 25, 1 ) ? ".aqrl" : ".aq" );
	else if ( bits ( code, 25, 1 ) )
		append_name ( out, ".rl" );

	add_reg ( out, rd );

	if ( funct5 != 0x02 )
		add_reg ( out, rs2 );

	add_bare ( out, rs1 );

	return true;

}

bool riscv::float_load ( uint32_t code, instruction& out ) {

	static const char* const names [ 8 ] = { nullptr, "flh", "flw", "fld", nullptr, nullptr, nullptr, nullptr };
	uint32_t funct3 = bits ( code, 12, 3 );

	if ( funct3 == 0 || funct3 >= 5 )
		return vector_memory ( code, out, false );

	if ( !names [ funct3 ] )
		return false;

	set_name ( out, names [ funct3 ] );
	add_freg ( out, bits ( code, 7, 5 ) );
	add_memory ( out, bits ( code, 15, 5 ), sign_extend ( code >> 20, 12 ) );

	return true;

}

bool riscv::float_store ( uint32_t code, instruction& out ) {

	static const char* const names [ 8 ] = { nullptr, "fsh", "fsw", "fsd", nullptr, nullptr, nullptr, nullptr };
	uint32_t funct3 = bits ( code, 12, 3 );

	if ( funct3 == 0 || funct3 >= 5 )
		return vector_memory ( code, out, true );

	if ( !names [ funct3 ] )
		return false;

	set_name ( out, names [ funct3 ] );
	add_freg ( out, bits ( code, 20, 5 ) );
	add_memory ( out, bits ( code, 15, 5 ), sign_extend ( ( bits ( code, 25, 7 ) << 5 ) | bits ( code, 7, 5 ), 12 ) );

	return true;

}

const char* riscv::float_suffix ( uint32_t format ) {

	static const char* const suffixes [ 4 ] = { ".s", ".d", ".h", ".q" };

	return suffixes [ format & 3 ];

}

bool riscv::fused ( uint32_t code, instruction& out ) {

	static const char* const names [ 4 ] = { "fmadd", "fmsub", "fnmsub", "fnmadd" };
	uint32_t format = bits ( code, 25, 2 );
	uint32_t round = bits ( code, 12, 3 );

	if ( format == 3 || round == 5 || round == 6 )
		return false;

	set_name ( out, names [ bits ( code, 2, 2 ) ] );
	append_name ( out, float_suffix ( format ) );
	add_freg ( out, bits ( code, 7, 5 ) );
	add_freg ( out, bits ( code, 15, 5 ) );
	add_freg ( out, bits ( code, 20, 5 ) );
	add_freg ( out, bits ( code, 27, 5 ) );

	if ( round != 7 )
		add_round ( out, round );

	return true;

}

bool riscv::float_operation ( uint32_t code, instruction& out ) {

	uint32_t funct7 = bits ( code, 25, 7 );
	uint32_t format = funct7 & 3;
	uint32_t group = funct7 >> 2;
	uint32_t round = bits ( code, 12, 3 );
	uint32_t rd = bits ( code, 7, 5 );
	uint32_t rs1 = bits ( code, 15, 5 );
	uint32_t rs2 = bits ( code, 20, 5 );

	if ( format == 3 )
		return false;

	switch ( group ) {

		case 0x00:
		case 0x01:
		case 0x02:
		case 0x03: {

			static const char* const names [ 4 ] = { "fadd", "fsub", "fmul", "fdiv" };

			if ( round == 5 || round == 6 )
				return false;

			set_name ( out, names [ group ] );
			append_name ( out, float_suffix ( format ) );
			add_freg ( out, rd );
			add_freg ( out, rs1 );
			add_freg ( out, rs2 );

			if ( round != 7 )
				add_round ( out, round );

			return true;

		}

		case 0x0B:

			if ( rs2 || round == 5 || round == 6 )
				return false;

			set_name ( out, "fsqrt" );
			append_name ( out, float_suffix ( format ) );
			add_freg ( out, rd );
			add_freg ( out, rs1 );

			if ( round != 7 )
				add_round ( out, round );

			return true;

		case 0x04: {

			static const char* const names [ 3 ] = { "fsgnj", "fsgnjn", "fsgnjx" };
			static const char* const aliases [ 3 ] = { "fmv", "fneg", "fabs" };

			if ( round > 2 )
				return false;

			if ( rs1 == rs2 ) {

				set_name ( out, aliases [ round ] );
				append_name ( out, float_suffix ( format ) );
				add_freg ( out, rd );
				add_freg ( out, rs1 );

				return true;

			}

			set_name ( out, names [ round ] );
			append_name ( out, float_suffix ( format ) );
			add_freg ( out, rd );
			add_freg ( out, rs1 );
			add_freg ( out, rs2 );

			return true;

		}

		case 0x05:

			if ( round > 1 )
				return false;

			set_name ( out, round ? "fmax" : "fmin" );
			append_name ( out, float_suffix ( format ) );
			add_freg ( out, rd );
			add_freg ( out, rs1 );
			add_freg ( out, rs2 );

			return true;

		case 0x14: {

			static const char* const names [ 3 ] = { "fle", "flt", "feq" };

			if ( round > 2 )
				return false;

			set_name ( out, names [ round ] );
			append_name ( out, float_suffix ( format ) );
			add_reg ( out, rd );
			add_freg ( out, rs1 );
			add_freg ( out, rs2 );

			return true;

		}

		case 0x1C:

			if ( rs2 || round > 1 )
				return false;

			if ( round ) {

				set_name ( out, "fclass" );
				append_name ( out, float_suffix ( format ) );

			} else {

				static const char* const names [ 3 ] = { "fmv.x.w", "fmv.x.d", "fmv.x.h" };

				if ( format == 1 && out.xlen == 32 )
					return false;

				set_name ( out, names [ format ] );

			}

			add_reg ( out, rd );
			add_freg ( out, rs1 );

			return true;

		case 0x1E: {

			static const char* const names [ 3 ] = { "fmv.w.x", "fmv.d.x", "fmv.h.x" };

			if ( rs2 || round || ( format == 1 && out.xlen == 32 ) )
				return false;

			set_name ( out, names [ format ] );
			add_freg ( out, rd );
			add_reg ( out, rs1 );

			return true;

		}

		default:
			return float_convert ( code, out );

	}

}

bool riscv::float_convert ( uint32_t code, instruction& out ) {

	static const char* const integers [ 4 ] = { ".w", ".wu", ".l", ".lu" };
	uint32_t funct7 = bits ( code, 25, 7 );
	uint32_t format = funct7 & 3;
	uint32_t group = funct7 >> 2;
	uint32_t round = bits ( code, 12, 3 );
	uint32_t rd = bits ( code, 7, 5 );
	uint32_t rs1 = bits ( code, 15, 5 );
	uint32_t rs2 = bits ( code, 20, 5 );
	bool legacy = false;

	if ( round == 5 || round == 6 )
		return false;

	switch ( group ) {

		case 0x08:

			if ( rs2 > 2 || rs2 == format )
				return false;

			set_name ( out, "fcvt" );
			append_name ( out, float_suffix ( format ) );
			append_name ( out, float_suffix ( rs2 ) );
			add_freg ( out, rd );
			add_freg ( out, rs1 );
			legacy = ( format == 1 && ( rs2 == 0 || rs2 == 2 ) ) || ( format == 0 && rs2 == 2 );

			break;

		case 0x18:

			if ( rs2 > 3 || ( rs2 >= 2 && out.xlen == 32 ) )
				return false;

			set_name ( out, "fcvt" );
			append_name ( out, integers [ rs2 ] );
			append_name ( out, float_suffix ( format ) );
			add_reg ( out, rd );
			add_freg ( out, rs1 );

			break;

		case 0x1A:

			if ( rs2 > 3 || ( rs2 >= 2 && out.xlen == 32 ) )
				return false;

			set_name ( out, "fcvt" );
			append_name ( out, float_suffix ( format ) );
			append_name ( out, integers [ rs2 ] );
			add_freg ( out, rd );
			add_reg ( out, rs1 );
			legacy = format == 1 && rs2 <= 1;

			break;

		default:
			return false;

	}

	if ( legacy ? round != 0 : round != 7 )
		add_round ( out, round );

	return true;

}

void riscv::add_vector_mask ( instruction& out, uint32_t code ) {

	if ( !bits ( code, 25, 1 ) )
		add_text ( out, "v0.t" );

}

void riscv::add_vtype ( instruction& out, uint32_t vtype ) {

	operand& item = add ( out, kind::VTYPE );

	item.value = vtype;

}

bool riscv::vector_memory ( uint32_t code, instruction& out, bool store ) {

	static const char* const widths [ 8 ] = { "8", nullptr, nullptr, nullptr, nullptr, "16", "32", "64" };
	static const char* const digits [ 9 ] = { "0", "1", "2", "3", "4", "5", "6", "7", "8" };
	uint32_t funct3 = bits ( code, 12, 3 );
	uint32_t fields = bits ( code, 29, 3 ) + 1;
	uint32_t mode = bits ( code, 26, 2 );
	uint32_t extra = bits ( code, 20, 5 );
	uint32_t rs1 = bits ( code, 15, 5 );
	uint32_t vd = bits ( code, 7, 5 );
	bool masked = !bits ( code, 25, 1 );

	if ( !widths [ funct3 ] || bits ( code, 28, 1 ) )
		return false;

	const char* width = widths [ funct3 ];

	set_name ( out, store ? "vs" : "vl" );

	switch ( mode ) {

		case 0:

			if ( extra == 8 ) {

				if ( masked || ( fields != 1 && fields != 2 && fields != 4 && fields != 8 ) || ( store && funct3 != 0 ) )
					return false;

				append_name ( out, digits [ fields ] );
				append_name ( out, store ? "r.v" : "re" );

				if ( !store ) {

					append_name ( out, width );
					append_name ( out, ".v" );

				}

				add_vreg ( out, vd );
				add_bare ( out, rs1 );

				return true;

			}

			if ( extra == 11 ) {

				if ( masked || fields != 1 || funct3 != 0 )
					return false;

				append_name ( out, "m.v" );
				add_vreg ( out, vd );
				add_bare ( out, rs1 );

				return true;

			}

			if ( extra != 0 && !( extra == 16 && !store ) )
				return false;

			if ( fields > 1 ) {

				append_name ( out, "seg" );
				append_name ( out, digits [ fields ] );

			}

			append_name ( out, "e" );
			append_name ( out, width );
			append_name ( out, extra == 16 ? "ff.v" : ".v" );
			add_vreg ( out, vd );
			add_bare ( out, rs1 );

			break;

		case 2:
			append_name ( out, fields > 1 ? "sseg" : "se" );

			if ( fields > 1 ) {

				append_name ( out, digits [ fields ] );
				append_name ( out, "e" );

			}

			append_name ( out, width );
			append_name ( out, ".v" );
			add_vreg ( out, vd );
			add_bare ( out, rs1 );
			add_reg ( out, extra );

			break;

		default:
			append_name ( out, mode == 1 ? "ux" : "ox" );
			append_name ( out, fields > 1 ? "seg" : "ei" );

			if ( fields > 1 ) {

				append_name ( out, digits [ fields ] );
				append_name ( out, "ei" );

			}

			append_name ( out, width );
			append_name ( out, ".v" );
			add_vreg ( out, vd );
			add_bare ( out, rs1 );
			add_vreg ( out, extra );

			break;

	}

	add_vector_mask ( out, code );

	return true;

}

bool riscv::vector_configure ( uint32_t code, instruction& out ) {

	uint32_t rd = bits ( code, 7, 5 );
	uint32_t rs1 = bits ( code, 15, 5 );

	if ( !bits ( code, 31, 1 ) ) {

		set_name ( out, "vsetvli" );
		add_reg ( out, rd );
		add_reg ( out, rs1 );
		add_vtype ( out, bits ( code, 20, 11 ) );

		return true;

	}

	if ( bits ( code, 30, 1 ) ) {

		set_name ( out, "vsetivli" );
		add_reg ( out, rd );
		add_imm ( out, rs1 );
		add_vtype ( out, bits ( code, 20, 10 ) );

		return true;

	}

	if ( bits ( code, 25, 6 ) )
		return false;

	set_name ( out, "vsetvl" );
	add_reg ( out, rd );
	add_reg ( out, rs1 );
	add_reg ( out, bits ( code, 20, 5 ) );

	return true;

}

bool riscv::vector_arithmetic ( uint32_t code, instruction& out ) {

	uint32_t form = bits ( code, 12, 3 );

	switch ( form ) {

		case 7:
			return vector_configure ( code, out );

		case 0:
		case 3:
		case 4:
			return vector_integer ( code, out, form );

		case 2:
		case 6:
			return vector_mask_integer ( code, out, form );

		default:
			return vector_float ( code, out, form );

	}

}

const riscv::vector_entry* riscv::find_vector ( const vector_entry* table, int32_t count, uint32_t funct6 ) {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( table [ i ].funct6 == funct6 )
			return &table [ i ];

	}

	return nullptr;

}

void riscv::add_vector_source ( instruction& out, uint32_t code, uint32_t form, bool unsigned_immediate ) {

	uint32_t field = bits ( code, 15, 5 );

	switch ( form ) {

		case 0:
		case 1:
		case 2:
			add_vreg ( out, field );

			break;

		case 3:
			add_imm ( out, unsigned_immediate ? static_cast < int64_t > ( field ) : sign_extend ( field, 5 ) );

			break;

		case 5:
			add_freg ( out, field );

			break;

		default:
			add_reg ( out, field );

			break;

	}

}

bool riscv::vector_alias ( uint32_t code, instruction& out, uint32_t form, const vector_entry* entry ) {

	uint32_t funct6 = entry->funct6;
	uint32_t vd = bits ( code, 7, 5 );
	uint32_t vs2 = bits ( code, 20, 5 );
	uint32_t field = bits ( code, 15, 5 );
	bool vm = bits ( code, 25, 1 ) != 0;
	const char* name = nullptr;

	if ( form == 3 && funct6 == 0x0B && field == 31 )
		name = "vnot.v";
	else if ( form == 4 && funct6 == 0x03 && !field )
		name = "vneg.v";
	else if ( form == 4 && funct6 == 0x2C && !field )
		name = "vncvt.x.x.w";
	else if ( form == 6 && funct6 == 0x31 && !field )
		name = "vwcvt.x.x.v";
	else if ( form == 6 && funct6 == 0x30 && !field )
		name = "vwcvtu.x.x.v";
	else if ( form == 1 && funct6 == 0x09 && field == vs2 )
		name = "vfneg.v";
	else if ( form == 1 && funct6 == 0x0A && field == vs2 )
		name = "vfabs.v";

	if ( name ) {

		set_name ( out, name );
		add_vreg ( out, vd );
		add_vreg ( out, vs2 );
		add_vector_mask ( out, code );

		return true;

	}

	if ( form != 2 || !vm || field != vs2 )
		return false;

	if ( funct6 == 0x19 || funct6 == 0x1D ) {

		set_name ( out, funct6 == 0x19 ? "vmmv.m" : "vmnot.m" );
		add_vreg ( out, vd );
		add_vreg ( out, vs2 );

		return true;

	}

	if ( ( funct6 == 0x1B || funct6 == 0x1F ) && vd == vs2 ) {

		set_name ( out, funct6 == 0x1B ? "vmclr.m" : "vmset.m" );
		add_vreg ( out, vd );

		return true;

	}

	return false;

}

bool riscv::vector_table ( uint32_t code, instruction& out, uint32_t form, const vector_entry* entry, bool floating ) {

	if ( !entry )
		return false;

	uint32_t want = form <= 2 ? VV : ( form == 3 ? ( VI | VU ) : VX );
	bool vm = bits ( code, 25, 1 ) != 0;
	uint32_t vd = bits ( code, 7, 5 );
	uint32_t vs2 = bits ( code, 20, 5 );
	const char* letter = form <= 2 ? "v" : ( form == 3 ? "i" : ( floating ? "f" : "x" ) );

	if ( !( entry->forms & want ) )
		return false;

	if ( vector_alias ( code, out, form, entry ) )
		return true;

	set_name ( out, entry->name );

	switch ( entry->style ) {

		case vector_style::CARRY_IN:

			if ( vm )
				return false;

			append_name ( out, ".v" );
			append_name ( out, letter );
			append_name ( out, "m" );
			add_vreg ( out, vd );
			add_vreg ( out, vs2 );
			add_vector_source ( out, code, form, false );
			add_text ( out, "v0" );

			return true;

		case vector_style::CARRY_OUT:
			append_name ( out, ".v" );
			append_name ( out, letter );

			if ( !vm )
				append_name ( out, "m" );

			add_vreg ( out, vd );
			add_vreg ( out, vs2 );
			add_vector_source ( out, code, form, false );

			if ( !vm )
				add_text ( out, "v0" );

			return true;

		case vector_style::REDUCTION:
			append_name ( out, ".vs" );

			break;

		case vector_style::WIDE:
		case vector_style::NARROW:
			append_name ( out, ".w" );
			append_name ( out, letter );

			break;

		case vector_style::LOGICAL:

			if ( !vm )
				return false;

			append_name ( out, ".mm" );

			break;

		default:
			append_name ( out, ".v" );
			append_name ( out, letter );

			break;

	}

	add_vreg ( out, vd );

	if ( entry->style == vector_style::ACCUMULATE ) {

		add_vector_source ( out, code, form, false );
		add_vreg ( out, vs2 );

	} else {

		add_vreg ( out, vs2 );
		add_vector_source ( out, code, form, ( entry->forms & VU ) != 0 );

	}

	if ( entry->style != vector_style::LOGICAL )
		add_vector_mask ( out, code );

	return true;

}

bool riscv::vector_integer ( uint32_t code, instruction& out, uint32_t form ) {

	uint32_t funct6 = bits ( code, 26, 6 );
	bool vm = bits ( code, 25, 1 ) != 0;
	uint32_t vd = bits ( code, 7, 5 );
	uint32_t vs2 = bits ( code, 20, 5 );
	const char* letter = form == 0 ? "v" : ( form == 3 ? "i" : "x" );

	if ( funct6 == 0x17 ) {

		if ( !vm ) {

			set_name ( out, "vmerge.v" );
			append_name ( out, letter );
			append_name ( out, "m" );
			add_vreg ( out, vd );
			add_vreg ( out, vs2 );
			add_vector_source ( out, code, form, false );
			add_text ( out, "v0" );

			return true;

		}

		if ( vs2 )
			return false;

		set_name ( out, "vmv.v." );
		append_name ( out, letter );
		add_vreg ( out, vd );
		add_vector_source ( out, code, form, false );

		return true;

	}

	if ( funct6 == 0x0E && form == 0 ) {

		set_name ( out, "vrgatherei16.vv" );
		add_vreg ( out, vd );
		add_vreg ( out, vs2 );
		add_vector_source ( out, code, form, false );
		add_vector_mask ( out, code );

		return true;

	}

	if ( funct6 == 0x27 && form == 3 ) {

		static const char* const names [ 8 ] = { "vmv1r.v", "vmv2r.v", nullptr, "vmv4r.v", nullptr, nullptr, nullptr, "vmv8r.v" };
		uint32_t field = bits ( code, 15, 5 );

		if ( !vm || field > 7 || !names [ field ] )
			return false;

		set_name ( out, names [ field ] );
		add_vreg ( out, vd );
		add_vreg ( out, vs2 );

		return true;

	}

	return vector_table ( code, out, form, find_vector ( integer_vectors, integer_vector_count, funct6 ), false );

}

bool riscv::vector_mask_integer ( uint32_t code, instruction& out, uint32_t form ) {

	uint32_t funct6 = bits ( code, 26, 6 );
	bool vm = bits ( code, 25, 1 ) != 0;
	uint32_t vd = bits ( code, 7, 5 );
	uint32_t vs2 = bits ( code, 20, 5 );
	uint32_t field = bits ( code, 15, 5 );

	if ( funct6 == 0x10 ) {

		if ( form == 6 ) {

			if ( vs2 || !vm )
				return false;

			set_name ( out, "vmv.s.x" );
			add_vreg ( out, vd );
			add_reg ( out, field );

			return true;

		}

		if ( field == 0 ) {

			if ( !vm )
				return false;

			set_name ( out, "vmv.x.s" );
			add_reg ( out, vd );
			add_vreg ( out, vs2 );

			return true;

		}

		if ( field != 0x10 && field != 0x11 )
			return false;

		set_name ( out, field == 0x10 ? "vcpop.m" : "vfirst.m" );
		add_reg ( out, vd );
		add_vreg ( out, vs2 );
		add_vector_mask ( out, code );

		return true;

	}

	if ( funct6 == 0x12 && form == 2 ) {

		static const char* const names [ 8 ] = { nullptr, nullptr, "vzext.vf8", "vsext.vf8", "vzext.vf4", "vsext.vf4", "vzext.vf2", "vsext.vf2" };

		if ( field > 7 || !names [ field ] )
			return false;

		set_name ( out, names [ field ] );
		add_vreg ( out, vd );
		add_vreg ( out, vs2 );
		add_vector_mask ( out, code );

		return true;

	}

	if ( funct6 == 0x14 && form == 2 ) {

		const char* name = nullptr;

		switch ( field ) {

			case 1:
				name = "vmsbf.m";

				break;

			case 2:
				name = "vmsof.m";

				break;

			case 3:
				name = "vmsif.m";

				break;

			case 16:
				name = "viota.m";

				break;

			case 17:

				if ( vs2 )
					return false;

				set_name ( out, "vid.v" );
				add_vreg ( out, vd );
				add_vector_mask ( out, code );

				return true;

			default:
				return false;

		}

		set_name ( out, name );
		add_vreg ( out, vd );
		add_vreg ( out, vs2 );
		add_vector_mask ( out, code );

		return true;

	}

	if ( funct6 == 0x17 && form == 2 ) {

		if ( !vm )
			return false;

		set_name ( out, "vcompress.vm" );
		add_vreg ( out, vd );
		add_vreg ( out, vs2 );
		add_vreg ( out, field );

		return true;

	}

	return vector_table ( code, out, form, find_vector ( mask_vectors, mask_vector_count, funct6 ), false );

}

bool riscv::vector_float ( uint32_t code, instruction& out, uint32_t form ) {

	static const char* const conversions [ 24 ] = {
		"vfcvt.xu.f.v", "vfcvt.x.f.v", "vfcvt.f.xu.v", "vfcvt.f.x.v", nullptr, nullptr, "vfcvt.rtz.xu.f.v", "vfcvt.rtz.x.f.v",
		"vfwcvt.xu.f.v", "vfwcvt.x.f.v", "vfwcvt.f.xu.v", "vfwcvt.f.x.v", "vfwcvt.f.f.v", nullptr, "vfwcvt.rtz.xu.f.v", "vfwcvt.rtz.x.f.v",
		"vfncvt.xu.f.w", "vfncvt.x.f.w", "vfncvt.f.xu.w", "vfncvt.f.x.w", "vfncvt.f.f.w", "vfncvt.rod.f.f.w", "vfncvt.rtz.xu.f.w", "vfncvt.rtz.x.f.w",
	};
	uint32_t funct6 = bits ( code, 26, 6 );
	bool vm = bits ( code, 25, 1 ) != 0;
	uint32_t vd = bits ( code, 7, 5 );
	uint32_t vs2 = bits ( code, 20, 5 );
	uint32_t field = bits ( code, 15, 5 );

	if ( funct6 == 0x10 ) {

		if ( !vm )
			return false;

		if ( form == 5 ) {

			if ( vs2 )
				return false;

			set_name ( out, "vfmv.s.f" );
			add_vreg ( out, vd );
			add_freg ( out, field );

			return true;

		}

		if ( field )
			return false;

		set_name ( out, "vfmv.f.s" );
		add_freg ( out, vd );
		add_vreg ( out, vs2 );

		return true;

	}

	if ( funct6 == 0x12 && form == 1 ) {

		if ( field >= 24 || !conversions [ field ] )
			return false;

		set_name ( out, conversions [ field ] );
		add_vreg ( out, vd );
		add_vreg ( out, vs2 );
		add_vector_mask ( out, code );

		return true;

	}

	if ( funct6 == 0x13 && form == 1 ) {

		const char* name = field == 0 ? "vfsqrt.v" : ( field == 4 ? "vfrsqrt7.v" : ( field == 5 ? "vfrec7.v" : ( field == 16 ? "vfclass.v" : nullptr ) ) );

		if ( !name )
			return false;

		set_name ( out, name );
		add_vreg ( out, vd );
		add_vreg ( out, vs2 );
		add_vector_mask ( out, code );

		return true;

	}

	if ( funct6 == 0x17 && form == 5 ) {

		if ( !vm ) {

			set_name ( out, "vfmerge.vfm" );
			add_vreg ( out, vd );
			add_vreg ( out, vs2 );
			add_freg ( out, field );
			add_text ( out, "v0" );

			return true;

		}

		if ( vs2 )
			return false;

		set_name ( out, "vfmv.v.f" );
		add_vreg ( out, vd );
		add_freg ( out, field );

		return true;

	}

	return vector_table ( code, out, form, find_vector ( float_vectors, float_vector_count, funct6 ), true );

}
